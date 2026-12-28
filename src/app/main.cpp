#include "BrowserSwitchService.h"
#include "IconHelper.h"
#include "LocalizationManager.h"
#include "MainWindow.h"
#include "RegistryBackend.h"
#include "StateStore.h"
#include "ThemeManager.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QPixmap>
#include <QScreen>
#include <QStyleFactory>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("BrowSwitch"));
    app.setApplicationVersion(QStringLiteral("1.1.0"));
    app.setWindowIcon(IconHelper::appBadgeIcon());

    if (QStyleFactory::keys().contains(QStringLiteral("Fusion"), Qt::CaseInsensitive)) {
        app.setStyle(QStringLiteral("Fusion"));
    }

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("BrowSwitch - Switch the default Windows browser using built-in browser shortcuts"));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption dataDirOpt(
        QStringLiteral("data-dir"),
        QStringLiteral("Directory for configuration, state, built-in shortcuts, and profiles."),
        QStringLiteral("directory"));
    const QCommandLineOption langOpt(
        QStringLiteral("lang"),
        QStringLiteral("Override UI language (auto, en, zh_CN, zh_TW, ar, fr, ru, es)."),
        QStringLiteral("code"));
    const QCommandLineOption themeOpt(
        QStringLiteral("theme"),
        QStringLiteral("Override UI theme (auto, light, dark)."),
        QStringLiteral("mode"));
    const QCommandLineOption smokeOpt(
        QStringLiteral("smoke"),
        QStringLiteral("Smoke mode: initialize UI and exit automatically."));
    const QCommandLineOption screenshotOpt(
        QStringLiteral("screenshot"),
        QStringLiteral("Save main window screenshot to PNG file and exit."),
        QStringLiteral("file"));
    const QCommandLineOption openLangOpt(
        QStringLiteral("open-lang-menu"),
        QStringLiteral("Open the language selector menu before taking screenshot."));

    parser.addOption(dataDirOpt);
    parser.addOption(langOpt);
    parser.addOption(themeOpt);
    parser.addOption(smokeOpt);
    parser.addOption(screenshotOpt);
    parser.addOption(openLangOpt);
    parser.process(app);

    const QString screenshotPath = parser.value(screenshotOpt).trimmed();
    const bool openLangMenu = parser.isSet(openLangOpt);
    const bool smokeMode = parser.isSet(smokeOpt) || !screenshotPath.isEmpty();
    const QString cliLang = parser.value(langOpt).trimmed();
    const QString cliTheme = parser.value(themeOpt).trimmed();

    const QString dataDir = StateStore::resolveDataDir(
        QCoreApplication::applicationDirPath(),
        parser.value(dataDirOpt));

    WinRegistryBackend registry;
    StateStore store(dataDir);

    // Apply language & theme BEFORE creating MainWindow so first-run defaults and initial paint are consistent
    LocalizationManager locManager;
    locManager.applyPreference(store.peekLanguagePreference(), cliLang);

    ThemeManager themeManager;
    themeManager.applyPreference(store.peekThemePreference(), cliTheme);

    BrowserSwitchService service(&registry, &store);
    MainWindow window(&service, &store, &locManager, cliLang, &themeManager, cliTheme, !smokeMode);
    window.show();

    if (smokeMode) {
        if (openLangMenu && !screenshotPath.isEmpty()) {
            QTimer::singleShot(300, &app, [&window]() {
                window.openLanguageMenuForPreview();
            });
            QTimer::singleShot(650, &app, [&window, &app, screenshotPath]() {
                if (QScreen *scr = window.screen()) {
                    const QRect fg = window.frameGeometry();
                    const QRect cg = window.geometry();
                    Q_UNUSED(fg);
                    scr->grabWindow(0, cg.x(), cg.y(), cg.width(), cg.height()).save(screenshotPath);
                } else {
                    window.grab().save(screenshotPath);
                }
                window.closeLanguageMenuForPreview();
                app.quit();
            });
        } else {
            QTimer::singleShot(350, &app, [&window, &app, screenshotPath]() {
                if (!screenshotPath.isEmpty()) {
                    window.grab().save(screenshotPath);
                }
                app.quit();
            });
        }
    }

    return app.exec();
}
