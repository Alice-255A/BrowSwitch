#pragma once

#include "ThemeResolver.h"

#include <QAbstractNativeEventFilter>
#include <QObject>
#include <QString>

class QWidget;

class ThemeManager : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT
public:
    explicit ThemeManager(QObject *parent = nullptr);
    ~ThemeManager() override;

    EffectiveTheme applyPreference(const QString &configTheme,
                                   const QString &cliOverride = QString());
    void refreshFromSystem();

    EffectiveTheme effectiveTheme() const { return m_effectiveTheme; }
    bool isDark() const { return m_effectiveTheme == EffectiveTheme::Dark; }
    QString activePreference() const;

    static bool isDarkThemeActive();
    static void applyNativeTitleBar(QWidget *window, bool dark);

signals:
    void effectiveThemeChanged(EffectiveTheme theme);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;

private:
    SystemThemeProbe probeSystemTheme() const;
    void applyEffectiveTheme(EffectiveTheme theme, bool force);

    QString m_configPreference = QStringLiteral("auto");
    QString m_cliOverride;
    EffectiveTheme m_effectiveTheme = EffectiveTheme::Light;
    bool m_initialized = false;
    bool m_refreshScheduled = false;
};
