#pragma once

#include <QString>

enum class EffectiveTheme {
    Light,
    Dark
};

enum class SystemThemeProbe {
    Unknown,
    Light,
    Dark
};

class ThemeResolver {
public:
    static QString autoThemeCode();
    static QString lightThemeCode();
    static QString darkThemeCode();

    static QString sanitizeConfigTheme(const QString &raw);
    static SystemThemeProbe detectSystemTheme();
    static EffectiveTheme resolveEffectiveTheme(const QString &configTheme,
                                                SystemThemeProbe systemProbe,
                                                const QString &cliOverride = QString());
    static QString toggledThemePreference(EffectiveTheme currentEffective);
};
