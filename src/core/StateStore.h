#pragma once

#include "BrowserModels.h"

#include <QString>

class StateStore {
public:
    explicit StateStore(const QString &dataDir);

    static QString resolveDataDir(const QString &appDir, const QString &cliOverride = QString());
    static void normalizeConfig(AppConfig *config);
    static QString buildProfileDirPath(const QString &profilesBaseDir,
                                       const QString &displayName = QString(),
                                       const QString &token = QString());
    static bool isPathWithinProfilesDir(const QString &path, const QString &profilesBaseDir);

    QString dataDir() const { return m_dataDir; }
    QString shortcutsDirPath() const;
    QString profilesDirPath() const;
    QString stateFilePath() const;
    QString configFilePath() const;
    QString legacyStateFilePath() const;
    QString legacyConfigFilePath() const;

    bool ensureShortcutsDir(QString *outError = nullptr) const;
    bool ensureProfilesDir(QString *outError = nullptr) const;
    bool isInternalProfilePath(const QString &path) const;
    QString peekLanguagePreference() const;
    QString peekThemePreference() const;

    bool loadState(OverrideState *outState, QString *outError = nullptr) const;
    bool saveState(const OverrideState &state, QString *outError = nullptr) const;
    bool removeState(QString *outError = nullptr) const;

    bool loadConfig(AppConfig *outConfig, QString *outError = nullptr) const;
    bool saveConfig(const AppConfig &config, QString *outError = nullptr) const;

private:
    QString m_dataDir;
};
