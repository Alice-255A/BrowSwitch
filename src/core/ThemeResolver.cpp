#include "ThemeResolver.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

EffectiveTheme resolveFromSanitizedPreference(const QString &sanitizedPref,
                                              SystemThemeProbe systemProbe)
{
    if (sanitizedPref == ThemeResolver::darkThemeCode()) {
        return EffectiveTheme::Dark;
    }
    if (sanitizedPref == ThemeResolver::lightThemeCode()) {
        return EffectiveTheme::Light;
    }
    // Follow system; explicitly fall back to Light Mode when detection fails (Unknown)
    return (systemProbe == SystemThemeProbe::Dark)
        ? EffectiveTheme::Dark
        : EffectiveTheme::Light;
}

} // namespace

QString ThemeResolver::autoThemeCode()
{
    return QStringLiteral("auto");
}

QString ThemeResolver::lightThemeCode()
{
    return QStringLiteral("light");
}

QString ThemeResolver::darkThemeCode()
{
    return QStringLiteral("dark");
}

QString ThemeResolver::sanitizeConfigTheme(const QString &raw)
{
    const QString lowered = raw.trimmed().toLower();
    if (lowered == lightThemeCode()) {
        return lightThemeCode();
    }
    if (lowered == darkThemeCode()) {
        return darkThemeCode();
    }
    return autoThemeCode();
}

SystemThemeProbe ThemeResolver::detectSystemTheme()
{
#ifdef Q_OS_WIN
    DWORD appsUseLightTheme = 1;
    DWORD dataSize = sizeof(appsUseLightTheme);
    const LONG status = RegGetValueW(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme",
        RRF_RT_REG_DWORD,
        nullptr,
        &appsUseLightTheme,
        &dataSize);
    if (status != ERROR_SUCCESS || dataSize != sizeof(DWORD)) {
        return SystemThemeProbe::Unknown;
    }
    return (appsUseLightTheme == 0) ? SystemThemeProbe::Dark : SystemThemeProbe::Light;
#else
    return SystemThemeProbe::Unknown;
#endif
}

EffectiveTheme ThemeResolver::resolveEffectiveTheme(const QString &configTheme,
                                                    SystemThemeProbe systemProbe,
                                                    const QString &cliOverride)
{
    const QString cli = cliOverride.trimmed();
    if (!cli.isEmpty()) {
        return resolveFromSanitizedPreference(sanitizeConfigTheme(cli), systemProbe);
    }
    return resolveFromSanitizedPreference(sanitizeConfigTheme(configTheme), systemProbe);
}

QString ThemeResolver::toggledThemePreference(EffectiveTheme currentEffective)
{
    return (currentEffective == EffectiveTheme::Dark)
        ? lightThemeCode()
        : darkThemeCode();
}
