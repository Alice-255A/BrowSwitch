#include "ThemeManager.h"
#include "StyleSheet.h"

#include <QApplication>
#include <QEvent>
#include <QGuiApplication>
#include <QStyleHints>
#include <QTimer>
#include <QWidget>

#ifdef Q_OS_WIN
#include <cwchar>
#include <windows.h>
#include <dwmapi.h>
#endif

namespace {

constexpr const char kDarkThemeAppProperty[] = "browswitchDarkTheme";

} // namespace

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
{
    if (qApp) {
        qApp->installEventFilter(this);
        qApp->installNativeEventFilter(this);
        if (QStyleHints *hints = QGuiApplication::styleHints()) {
            connect(hints, &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme) {
                refreshFromSystem();
            });
        }
    }
}

ThemeManager::~ThemeManager()
{
    if (qApp) {
        qApp->removeNativeEventFilter(this);
        qApp->removeEventFilter(this);
    }
}

EffectiveTheme ThemeManager::applyPreference(const QString &configTheme,
                                             const QString &cliOverride)
{
    m_configPreference = ThemeResolver::sanitizeConfigTheme(configTheme);
    m_cliOverride = cliOverride.trimmed();

    const SystemThemeProbe sysProbe = probeSystemTheme();
    const EffectiveTheme resolved = ThemeResolver::resolveEffectiveTheme(
        m_configPreference, sysProbe, m_cliOverride);

    applyEffectiveTheme(resolved, !m_initialized);
    return m_effectiveTheme;
}

void ThemeManager::refreshFromSystem()
{
    if (!m_initialized) {
        return;
    }
    if (activePreference() != ThemeResolver::autoThemeCode()) {
        return;
    }

    const SystemThemeProbe sysProbe = probeSystemTheme();
    const EffectiveTheme resolved = ThemeResolver::resolveEffectiveTheme(
        m_configPreference, sysProbe, m_cliOverride);
    applyEffectiveTheme(resolved, false);
}

QString ThemeManager::activePreference() const
{
    if (!m_cliOverride.isEmpty()) {
        return ThemeResolver::sanitizeConfigTheme(m_cliOverride);
    }
    return m_configPreference;
}

bool ThemeManager::isDarkThemeActive()
{
    return qApp && qApp->property(kDarkThemeAppProperty).toBool();
}

void ThemeManager::applyNativeTitleBar(QWidget *window, bool dark)
{
#ifdef Q_OS_WIN
    if (!window || !window->isWindow()) {
        return;
    }
    const Qt::WindowFlags flags = window->windowFlags();
    if (flags.testFlag(Qt::Popup)
        || flags.testFlag(Qt::ToolTip)
        || flags.testFlag(Qt::FramelessWindowHint)) {
        return;
    }
    if (!qApp || QGuiApplication::platformName().compare(QStringLiteral("windows"), Qt::CaseInsensitive) != 0) {
        return;
    }
    if (!window->testAttribute(Qt::WA_WState_Created)) {
        return;
    }

    HWND hwnd = reinterpret_cast<HWND>(window->winId());
    if (!hwnd || !IsWindow(hwnd)) {
        return;
    }

    const BOOL useDark = dark ? TRUE : FALSE;
    constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
    constexpr DWORD kDwmwaUseImmersiveDarkModeLegacy = 19;
    if (FAILED(DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkMode, &useDark, sizeof(useDark)))) {
        DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkModeLegacy, &useDark, sizeof(useDark));
    }

    SetWindowPos(hwnd,
                 nullptr,
                 0,
                 0,
                 0,
                 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
#else
    Q_UNUSED(window);
    Q_UNUSED(dark);
#endif
}

bool ThemeManager::eventFilter(QObject *watched, QEvent *event)
{
    const QEvent::Type type = event->type();
    if (type == QEvent::Show || type == QEvent::WinIdChange) {
        if (auto *w = qobject_cast<QWidget *>(watched); w && w->isWindow()) {
            applyNativeTitleBar(w, isDark());
        }
    }
    return QObject::eventFilter(watched, event);
}

bool ThemeManager::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result)
{
    Q_UNUSED(result);
#ifdef Q_OS_WIN
    if (eventType == QByteArrayLiteral("windows_generic_MSG") && message) {
        const auto *msg = static_cast<const MSG *>(message);
        if (msg->message == WM_SETTINGCHANGE && msg->lParam != 0) {
            const auto *param = reinterpret_cast<const wchar_t *>(msg->lParam);
            if (_wcsicmp(param, L"ImmersiveColorSet") == 0 && !m_refreshScheduled) {
                m_refreshScheduled = true;
                QTimer::singleShot(0, this, [this]() {
                    m_refreshScheduled = false;
                    refreshFromSystem();
                });
            }
        }
    }
#else
    Q_UNUSED(eventType);
    Q_UNUSED(message);
#endif
    return false;
}

SystemThemeProbe ThemeManager::probeSystemTheme() const
{
    const SystemThemeProbe regProbe = ThemeResolver::detectSystemTheme();
    if (regProbe != SystemThemeProbe::Unknown) {
        return regProbe;
    }

    if (qApp) {
        if (const QStyleHints *hints = QGuiApplication::styleHints()) {
            const Qt::ColorScheme cs = hints->colorScheme();
            if (cs == Qt::ColorScheme::Dark) {
                return SystemThemeProbe::Dark;
            }
            if (cs == Qt::ColorScheme::Light) {
                return SystemThemeProbe::Light;
            }
        }
    }

    return SystemThemeProbe::Unknown;
}

void ThemeManager::applyEffectiveTheme(EffectiveTheme theme, bool force)
{
    const bool changed = (!m_initialized || m_effectiveTheme != theme);
    if (!force && !changed) {
        return;
    }

    m_effectiveTheme = theme;
    m_initialized = true;
    const bool dark = (theme == EffectiveTheme::Dark);

    if (qApp) {
        qApp->setProperty(kDarkThemeAppProperty, dark);
        qApp->setPalette(buildAppPalette(dark));
        qApp->setStyleSheet(appStyleSheet(dark));

        const QWidgetList topLevels = QApplication::topLevelWidgets();
        for (QWidget *w : topLevels) {
            applyNativeTitleBar(w, dark);
        }
    }

    if (changed) {
        emit effectiveThemeChanged(m_effectiveTheme);
    }
}
