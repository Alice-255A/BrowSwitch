#include "StateStore.h"
#include "LanguageResolver.h"
#include "ThemeResolver.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QUuid>

namespace {

QString sanitizeProfileDirStem(const QString &raw)
{
    QString s = raw.trimmed();
    static const QRegularExpression badChars(QStringLiteral(R"([\\/:*?"<>|\x00-\x1F\s]+)"));
    s.replace(badChars, QStringLiteral("_"));
    while (s.startsWith(QLatin1Char('_')) || s.startsWith(QLatin1Char('.'))) {
        s.remove(0, 1);
    }
    while (s.endsWith(QLatin1Char('_')) || s.endsWith(QLatin1Char('.'))) {
        s.chop(1);
    }
    if (s.size() > 32) {
        s = s.left(32);
        while (s.endsWith(QLatin1Char('_')) || s.endsWith(QLatin1Char('.'))) {
            s.chop(1);
        }
    }
    static const QRegularExpression reservedRe(
        QStringLiteral(R"(^(?:CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])$)"),
        QRegularExpression::CaseInsensitiveOption);
    if (s.isEmpty() || reservedRe.match(s).hasMatch()) {
        s = QStringLiteral("profile");
    }
    return s;
}

QByteArray stripUtf8Bom(QByteArray data)
{
    if (data.size() >= 3
        && static_cast<unsigned char>(data[0]) == 0xEF
        && static_cast<unsigned char>(data[1]) == 0xBB
        && static_cast<unsigned char>(data[2]) == 0xBF) {
        data.remove(0, 3);
    }
    return data;
}

bool writeJsonAtomically(const QString &filePath, const QJsonObject &root, QString *outError)
{
    const QFileInfo fi(filePath);
    QDir dir = fi.absoluteDir();
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        if (outError) {
            *outError = QCoreApplication::translate("Core", "Unable to create config directory: %1").arg(dir.absolutePath());
        }
        return false;
    }

    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);
    const QString tmpPath = filePath + QStringLiteral(".tmp");

    QFile file(tmpPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (outError) {
            *outError = QCoreApplication::translate("Core", "Unable to write file %1: %2").arg(filePath, file.errorString());
        }
        return false;
    }

    if (file.write(payload) != payload.size() || !file.flush()) {
        const QString err = file.errorString();
        file.close();
        QFile::remove(tmpPath);
        if (outError) {
            *outError = QCoreApplication::translate("Core", "Failed writing file %1: %2").arg(filePath, err);
        }
        return false;
    }
    file.close();

    if (QFile::exists(filePath) && !QFile::remove(filePath)) {
        QFile::remove(tmpPath);
        if (outError) {
            *outError = QCoreApplication::translate("Core", "Unable to replace target file: %1").arg(filePath);
        }
        return false;
    }

    if (!QFile::rename(tmpPath, filePath)) {
        QFile::remove(tmpPath);
        if (outError) {
            *outError = QCoreApplication::translate("Core", "Unable to rename temporary file to: %1").arg(filePath);
        }
        return false;
    }

    return true;
}

} // namespace

StateStore::StateStore(const QString &dataDir)
    : m_dataDir(QDir::toNativeSeparators(QDir::cleanPath(dataDir)))
{
}

QString StateStore::resolveDataDir(const QString &appDir, const QString &cliOverride)
{
    if (!cliOverride.trimmed().isEmpty()) {
        return QDir::toNativeSeparators(QDir::cleanPath(QFileInfo(cliOverride.trimmed()).absoluteFilePath()));
    }

    const QString cleanAppDir = QDir::cleanPath(appDir);
    if (QFileInfo::exists(cleanAppDir + QStringLiteral("/browswitch.state.json"))
        || QFileInfo::exists(cleanAppDir + QStringLiteral("/browswitch.config.json"))
        || QFileInfo::exists(cleanAppDir + QStringLiteral("/chrome-default.state.json"))
        || QFileInfo::exists(cleanAppDir + QStringLiteral("/browser-switcher.config.json"))) {
        return QDir::toNativeSeparators(cleanAppDir);
    }

    QDir probe(cleanAppDir);
    for (int depth = 0; depth < 4; ++depth) {
        if (!probe.cdUp()) {
            break;
        }
        const QString candidate = probe.absolutePath();
        if (QFileInfo::exists(candidate + QStringLiteral("/browswitch.state.json"))
            || QFileInfo::exists(candidate + QStringLiteral("/chrome-default.state.json"))
            || QFileInfo::exists(candidate + QStringLiteral("/Set-DefaultChrome.ps1"))) {
            return QDir::toNativeSeparators(QDir::cleanPath(candidate));
        }
    }

    return QDir::toNativeSeparators(cleanAppDir);
}

void StateStore::normalizeConfig(AppConfig *config)
{
    if (!config) {
        return;
    }
    config->schemaVersion = 2;
    config->language = LanguageResolver::sanitizeConfigLanguage(config->language);
    config->theme = ThemeResolver::sanitizeConfigTheme(config->theme);

    QSet<QString> validGroupIds;
    QList<ShortcutGroup> cleanedGroups;
    bool hasDefault = false;

    for (ShortcutGroup g : config->groups) {
        g.id = g.id.trimmed();
        g.name = g.name.trimmed();
        g.note = g.note.trimmed();
        if (g.id.isEmpty() || validGroupIds.contains(g.id)) {
            continue;
        }
        if (g.name.isEmpty()) {
            g.name = (g.id == defaultGroupId()) ? QCoreApplication::translate("Core", "Default Group") : g.id;
        }
        if (g.id == defaultGroupId()) {
            hasDefault = true;
        }
        validGroupIds.insert(g.id);
        cleanedGroups.append(g);
    }

    if (!hasDefault) {
        ShortcutGroup def;
        def.id = defaultGroupId();
        def.name = QCoreApplication::translate("Core", "Default Group");
        def.note.clear();
        cleanedGroups.prepend(def);
        validGroupIds.insert(def.id);
    }
    config->groups = cleanedGroups;

    QSet<QString> seenItemIds;
    QList<CatalogItem> cleanedItems;
    for (CatalogItem item : config->shortcuts) {
        item.id = item.id.trimmed();
        item.groupId = item.groupId.trimmed();
        item.customName = item.customName.trimmed();
        item.note = item.note.trimmed();
        item.lnkFileName = QFileInfo(item.lnkFileName.trimmed()).fileName();

        if (item.lnkFileName.isEmpty()) {
            continue;
        }
        if (item.id.isEmpty() || seenItemIds.contains(item.id)) {
            item.id = QStringLiteral("sc_") + QUuid::createUuid().toString(QUuid::Id128).left(12);
        }
        if (!validGroupIds.contains(item.groupId)) {
            item.groupId = defaultGroupId();
        }
        if (item.customName.isEmpty()) {
            item.customName = QFileInfo(item.lnkFileName).completeBaseName();
        }
        seenItemIds.insert(item.id);
        cleanedItems.append(item);
    }
    config->shortcuts = cleanedItems;

    if (config->lastSelectedGroupId != allGroupsFilterId()
        && !validGroupIds.contains(config->lastSelectedGroupId)) {
        config->lastSelectedGroupId = allGroupsFilterId();
    }

    if (config->testUrl.trimmed().isEmpty()) {
        config->testUrl = QStringLiteral("https://example.com");
    }
}

QString StateStore::buildProfileDirPath(const QString &profilesBaseDir,
                                        const QString &displayName,
                                        const QString &token)
{
    const QString cleanBase = profilesBaseDir.trimmed();
    if (cleanBase.isEmpty()) {
        return {};
    }

    QString suffix = token.trimmed().toLower();
    static const QRegularExpression nonAlnumRe(QStringLiteral(R"([^a-z0-9])"));
    suffix.remove(nonAlnumRe);
    if (suffix.isEmpty()) {
        suffix = QUuid::createUuid().toString(QUuid::Id128).left(8);
    } else if (suffix.size() > 16) {
        suffix = suffix.left(16);
    }

    const QString folderName = QStringLiteral("%1_%2").arg(sanitizeProfileDirStem(displayName), suffix);
    return QDir::toNativeSeparators(QDir::cleanPath(QDir(cleanBase).filePath(folderName)));
}

bool StateStore::isPathWithinProfilesDir(const QString &path, const QString &profilesBaseDir)
{
    const QString trimmedPath = path.trimmed();
    const QString trimmedBase = profilesBaseDir.trimmed();
    if (trimmedPath.isEmpty() || trimmedBase.isEmpty()) {
        return false;
    }

    const QFileInfo pathFi(trimmedPath);
    const QFileInfo baseFi(trimmedBase);
    if (!pathFi.isAbsolute() || !baseFi.isAbsolute()) {
        return false;
    }

    QString normBase = QDir::fromNativeSeparators(QDir::cleanPath(baseFi.absoluteFilePath())).toLower();
    QString normPath = QDir::fromNativeSeparators(QDir::cleanPath(pathFi.absoluteFilePath())).toLower();
    while (normBase.endsWith(QLatin1Char('/'))) {
        normBase.chop(1);
    }
    while (normPath.endsWith(QLatin1Char('/'))) {
        normPath.chop(1);
    }
    if (normBase.isEmpty() || normPath.size() <= normBase.size()) {
        return false;
    }
    return normPath.startsWith(normBase + QLatin1Char('/'));
}

QString StateStore::shortcutsDirPath() const
{
    return QDir::toNativeSeparators(QDir(m_dataDir).filePath(QStringLiteral("shortcuts")));
}

QString StateStore::profilesDirPath() const
{
    return QDir::toNativeSeparators(QDir(m_dataDir).filePath(QStringLiteral("profiles")));
}

QString StateStore::stateFilePath() const
{
    return QDir::toNativeSeparators(QDir(m_dataDir).filePath(QStringLiteral("browswitch.state.json")));
}

QString StateStore::configFilePath() const
{
    return QDir::toNativeSeparators(QDir(m_dataDir).filePath(QStringLiteral("browswitch.config.json")));
}

QString StateStore::legacyStateFilePath() const
{
    return QDir::toNativeSeparators(QDir(m_dataDir).filePath(QStringLiteral("chrome-default.state.json")));
}

QString StateStore::legacyConfigFilePath() const
{
    return QDir::toNativeSeparators(QDir(m_dataDir).filePath(QStringLiteral("browser-switcher.config.json")));
}

bool StateStore::ensureShortcutsDir(QString *outError) const
{
    QDir dir(shortcutsDirPath());
    if (dir.exists()) {
        return true;
    }
    if (!dir.mkpath(QStringLiteral("."))) {
        if (outError) {
            *outError = QCoreApplication::translate("Core", "Unable to create built-in shortcuts directory: %1").arg(shortcutsDirPath());
        }
        return false;
    }
    return true;
}

bool StateStore::ensureProfilesDir(QString *outError) const
{
    QDir dir(profilesDirPath());
    if (dir.exists()) {
        return true;
    }
    if (!dir.mkpath(QStringLiteral("."))) {
        if (outError) {
            *outError = QCoreApplication::translate("Core", "Unable to create built-in profile data directory: %1").arg(profilesDirPath());
        }
        return false;
    }
    return true;
}

bool StateStore::isInternalProfilePath(const QString &path) const
{
    return isPathWithinProfilesDir(path, profilesDirPath());
}

QString StateStore::peekLanguagePreference() const
{
    QString path = configFilePath();
    if (!QFileInfo::exists(path)) {
        const QString legacy = legacyConfigFilePath();
        if (QFileInfo::exists(legacy)) {
            path = legacy;
        }
    }
    QFile file(path);
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
        return LanguageResolver::autoLanguageCode();
    }
    const QByteArray raw = stripUtf8Bom(file.readAll());
    file.close();
    if (raw.trimmed().isEmpty()) {
        return LanguageResolver::autoLanguageCode();
    }
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return LanguageResolver::autoLanguageCode();
    }
    return LanguageResolver::sanitizeConfigLanguage(doc.object().value(QStringLiteral("Language")).toString());
}

QString StateStore::peekThemePreference() const
{
    QString path = configFilePath();
    if (!QFileInfo::exists(path)) {
        const QString legacy = legacyConfigFilePath();
        if (QFileInfo::exists(legacy)) {
            path = legacy;
        }
    }
    QFile file(path);
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
        return ThemeResolver::autoThemeCode();
    }
    const QByteArray raw = stripUtf8Bom(file.readAll());
    file.close();
    if (raw.trimmed().isEmpty()) {
        return ThemeResolver::autoThemeCode();
    }
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return ThemeResolver::autoThemeCode();
    }
    return ThemeResolver::sanitizeConfigTheme(doc.object().value(QStringLiteral("Theme")).toString());
}

bool StateStore::loadState(OverrideState *outState, QString *outError) const
{
    if (!outState) {
        return false;
    }
    *outState = OverrideState{};

    QString path = stateFilePath();
    if (!QFileInfo::exists(path)) {
        const QString legacy = legacyStateFilePath();
        if (QFileInfo::exists(legacy)) {
            path = legacy;
        }
    }
    QFile file(path);
    if (!file.exists()) {
        return true;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        if (outError) {
            *outError = QCoreApplication::translate("Core", "Unable to read state file %1: %2").arg(path, file.errorString());
        }
        return false;
    }

    const QByteArray raw = stripUtf8Bom(file.readAll());
    file.close();

    if (raw.trimmed().isEmpty()) {
        return true;
    }

    QJsonParseError parseErr{};
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseErr);
    if (parseErr.error != QJsonParseError::NoError || !doc.isObject()) {
        if (outError) {
            *outError = QCoreApplication::translate("Core", "State file is corrupted %1: %2").arg(path, parseErr.errorString());
        }
        return false;
    }

    const QJsonObject root = doc.object();
    outState->present = true;
    outState->appliedAt = root.value(QStringLiteral("AppliedAt")).toString();
    outState->shortcutPath = root.value(QStringLiteral("ShortcutPath")).toString();
    outState->shortcutName = root.value(QStringLiteral("ShortcutName")).toString();

    const QJsonValue overridesVal = root.value(QStringLiteral("Overrides"));
    QJsonArray overridesArr;
    if (overridesVal.isArray()) {
        overridesArr = overridesVal.toArray();
    } else if (overridesVal.isObject()) {
        overridesArr.append(overridesVal.toObject());
    }

    for (const QJsonValue &itemVal : overridesArr) {
        if (!itemVal.isObject()) {
            continue;
        }
        const QJsonObject obj = itemVal.toObject();
        OverrideEntry entry;
        entry.progId = obj.value(QStringLiteral("ProgId")).toString();
        entry.relativeKey = obj.value(QStringLiteral("RelativeKey")).toString();
        entry.commandKeyExisted = obj.value(QStringLiteral("CommandKeyExisted")).toBool(false);
        entry.previousValueExists = obj.value(QStringLiteral("PreviousValueExists")).toBool(false);
        if (entry.previousValueExists) {
            entry.previousValue = obj.value(QStringLiteral("PreviousValue")).toString();
            entry.previousValueKind = obj.value(QStringLiteral("PreviousValueKind")).toString();
        }
        entry.generatedCommand = obj.value(QStringLiteral("GeneratedCommand")).toString();

        const QJsonValue createdVal = obj.value(QStringLiteral("CreatedKeys"));
        if (createdVal.isArray()) {
            for (const QJsonValue &k : createdVal.toArray()) {
                const QString ks = k.toString();
                if (!ks.isEmpty()) {
                    entry.createdKeys.append(ks);
                }
            }
        } else if (createdVal.isString() && !createdVal.toString().isEmpty()) {
            entry.createdKeys.append(createdVal.toString());
        }

        if (!entry.progId.isEmpty() && !entry.relativeKey.isEmpty()) {
            outState->overrides.append(entry);
        }
    }

    return true;
}

bool StateStore::saveState(const OverrideState &state, QString *outError) const
{
    QJsonArray overridesArr;
    for (const OverrideEntry &entry : state.overrides) {
        QJsonObject obj;
        obj.insert(QStringLiteral("ProgId"), entry.progId);
        obj.insert(QStringLiteral("RelativeKey"), entry.relativeKey);
        obj.insert(QStringLiteral("CommandKeyExisted"), entry.commandKeyExisted);
        obj.insert(QStringLiteral("PreviousValueExists"), entry.previousValueExists);
        if (entry.previousValueExists) {
            obj.insert(QStringLiteral("PreviousValue"), entry.previousValue);
            obj.insert(QStringLiteral("PreviousValueKind"), entry.previousValueKind);
        } else {
            obj.insert(QStringLiteral("PreviousValue"), QJsonValue::Null);
            obj.insert(QStringLiteral("PreviousValueKind"), QString());
        }

        QJsonArray createdArr;
        for (const QString &k : entry.createdKeys) {
            createdArr.append(k);
        }
        obj.insert(QStringLiteral("CreatedKeys"), createdArr);
        obj.insert(QStringLiteral("GeneratedCommand"), entry.generatedCommand);
        overridesArr.append(obj);
    }

    QJsonObject root;
    root.insert(QStringLiteral("AppliedAt"), state.appliedAt);
    if (!state.shortcutPath.isEmpty()) {
        root.insert(QStringLiteral("ShortcutPath"), state.shortcutPath);
    }
    if (!state.shortcutName.isEmpty()) {
        root.insert(QStringLiteral("ShortcutName"), state.shortcutName);
    }
    root.insert(QStringLiteral("Overrides"), overridesArr);

    if (!writeJsonAtomically(stateFilePath(), root, outError)) {
        return false;
    }
    const QString legacyPath = legacyStateFilePath();
    if (QFile::exists(legacyPath)) {
        QFile::remove(legacyPath);
    }
    return true;
}

bool StateStore::removeState(QString *outError) const
{
    const QStringList paths = { stateFilePath(), legacyStateFilePath() };
    for (const QString &path : paths) {
        if (!QFile::exists(path)) {
            continue;
        }
        if (!QFile::remove(path)) {
            if (outError) {
                *outError = QCoreApplication::translate("Core", "Unable to delete state file: %1").arg(path);
            }
            return false;
        }
    }
    return true;
}

bool StateStore::loadConfig(AppConfig *outConfig, QString *outError) const
{
    if (!outConfig) {
        return false;
    }
    *outConfig = AppConfig{};

    QString path = configFilePath();
    if (!QFileInfo::exists(path)) {
        const QString legacy = legacyConfigFilePath();
        if (QFileInfo::exists(legacy)) {
            path = legacy;
        }
    }
    QFile file(path);
    if (!file.exists()) {
        normalizeConfig(outConfig);
        return true;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        normalizeConfig(outConfig);
        if (outError) {
            *outError = QCoreApplication::translate("Core", "Unable to read config file %1: %2").arg(path, file.errorString());
        }
        return false;
    }

    const QByteArray raw = stripUtf8Bom(file.readAll());
    file.close();
    if (raw.trimmed().isEmpty()) {
        normalizeConfig(outConfig);
        return true;
    }

    QJsonParseError parseErr{};
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseErr);
    if (parseErr.error != QJsonParseError::NoError || !doc.isObject()) {
        normalizeConfig(outConfig);
        if (outError) {
            *outError = QCoreApplication::translate("Core", "Config file format is invalid %1: %2").arg(path, parseErr.errorString());
        }
        return false;
    }

    const QJsonObject root = doc.object();
    outConfig->language = LanguageResolver::sanitizeConfigLanguage(
        root.value(QStringLiteral("Language")).toString());
    outConfig->theme = ThemeResolver::sanitizeConfigTheme(
        root.value(QStringLiteral("Theme")).toString());
    outConfig->minimizeToTrayOnClose = root.value(QStringLiteral("MinimizeToTrayOnClose")).toBool(false);

    const QString testUrl = root.value(QStringLiteral("TestUrl")).toString().trimmed();
    if (!testUrl.isEmpty()) {
        outConfig->testUrl = testUrl;
    }

    const QString lastGroup = root.value(QStringLiteral("LastSelectedGroupId")).toString().trimmed();
    if (!lastGroup.isEmpty()) {
        outConfig->lastSelectedGroupId = lastGroup;
    }

    outConfig->lastAppliedShortcutId = root.value(QStringLiteral("LastAppliedShortcutId")).toString().trimmed();

    const QJsonArray groupsArr = root.value(QStringLiteral("Groups")).toArray();
    for (const QJsonValue &gv : groupsArr) {
        if (!gv.isObject()) {
            continue;
        }
        const QJsonObject obj = gv.toObject();
        ShortcutGroup g;
        g.id = obj.value(QStringLiteral("Id")).toString();
        g.name = obj.value(QStringLiteral("Name")).toString();
        g.note = obj.value(QStringLiteral("Note")).toString();
        outConfig->groups.append(g);
    }

    const QJsonArray shortcutsArr = root.value(QStringLiteral("Shortcuts")).toArray();
    for (const QJsonValue &sv : shortcutsArr) {
        if (!sv.isObject()) {
            continue;
        }
        const QJsonObject obj = sv.toObject();
        CatalogItem item;
        item.id = obj.value(QStringLiteral("Id")).toString();
        item.groupId = obj.value(QStringLiteral("GroupId")).toString();
        item.customName = obj.value(QStringLiteral("CustomName")).toString();
        item.note = obj.value(QStringLiteral("Note")).toString();
        item.lnkFileName = obj.value(QStringLiteral("LnkFileName")).toString();
        outConfig->shortcuts.append(item);
    }

    normalizeConfig(outConfig);
    return true;
}

bool StateStore::saveConfig(const AppConfig &config, QString *outError) const
{
    AppConfig copy = config;
    normalizeConfig(&copy);

    QJsonArray groupsArr;
    for (const ShortcutGroup &g : copy.groups) {
        QJsonObject obj;
        obj.insert(QStringLiteral("Id"), g.id);
        obj.insert(QStringLiteral("Name"), g.name);
        obj.insert(QStringLiteral("Note"), g.note);
        groupsArr.append(obj);
    }

    QJsonArray shortcutsArr;
    for (const CatalogItem &item : copy.shortcuts) {
        QJsonObject obj;
        obj.insert(QStringLiteral("Id"), item.id);
        obj.insert(QStringLiteral("GroupId"), item.groupId);
        obj.insert(QStringLiteral("CustomName"), item.customName);
        obj.insert(QStringLiteral("Note"), item.note);
        obj.insert(QStringLiteral("LnkFileName"), item.lnkFileName);
        shortcutsArr.append(obj);
    }

    QJsonObject root;
    root.insert(QStringLiteral("SchemaVersion"), 2);
    root.insert(QStringLiteral("Language"), copy.language);
    root.insert(QStringLiteral("Theme"), copy.theme);
    root.insert(QStringLiteral("MinimizeToTrayOnClose"), copy.minimizeToTrayOnClose);
    root.insert(QStringLiteral("TestUrl"), copy.testUrl);
    root.insert(QStringLiteral("LastSelectedGroupId"), copy.lastSelectedGroupId);
    root.insert(QStringLiteral("LastAppliedShortcutId"), copy.lastAppliedShortcutId);
    root.insert(QStringLiteral("Groups"), groupsArr);
    root.insert(QStringLiteral("Shortcuts"), shortcutsArr);

    return writeJsonAtomically(configFilePath(), root, outError);
}
