#include "BrowserDiscovery.h"
#include "CommandBuilder.h"
#include "RegistryBackend.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <algorithm>
#include <vector>

#include <windows.h>

namespace {

QString expandEnv(const QString &input)
{
    if (input.isEmpty() || !input.contains(QLatin1Char('%'))) {
        return input;
    }
    const std::wstring src = input.toStdWString();
    const DWORD needed = ExpandEnvironmentStringsW(src.c_str(), nullptr, 0);
    if (needed == 0) {
        return input;
    }
    std::wstring dst(needed, L'\0');
    if (ExpandEnvironmentStringsW(src.c_str(), dst.data(), needed) == 0) {
        return input;
    }
    return QString::fromWCharArray(dst.c_str());
}

QString readRegString(HKEY root, const QString &subKey, const QString &valueName = QString())
{
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(root, subKey.toStdWString().c_str(), 0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS) {
        return {};
    }

    DWORD type = 0;
    DWORD cbData = 0;
    const std::wstring wName = valueName.toStdWString();
    if (RegQueryValueExW(hKey, wName.c_str(), nullptr, &type, nullptr, &cbData) != ERROR_SUCCESS
        || (type != REG_SZ && type != REG_EXPAND_SZ) || cbData == 0) {
        RegCloseKey(hKey);
        return {};
    }

    std::vector<wchar_t> buf((cbData / sizeof(wchar_t)) + 2, L'\0');
    DWORD actual = cbData;
    QString value;
    if (RegQueryValueExW(hKey, wName.c_str(), nullptr, &type,
                         reinterpret_cast<LPBYTE>(buf.data()), &actual) == ERROR_SUCCESS) {
        value = QString::fromWCharArray(buf.data()).trimmed();
    }
    RegCloseKey(hKey);
    return value;
}

void appendUniqueProgId(QStringList *list, const QString &progId)
{
    const QString trimmed = progId.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    for (const QString &existing : *list) {
        if (existing.compare(trimmed, Qt::CaseInsensitive) == 0) {
            return;
        }
    }
    list->append(trimmed);
}

void scanRoot(HKEY root, QList<InstalledBrowser> *outList, QHash<QString, int> *seenExeIndex)
{
    const QString basePath = QStringLiteral(R"(SOFTWARE\Clients\StartMenuInternet)");
    HKEY hBase = nullptr;
    if (RegOpenKeyExW(root, basePath.toStdWString().c_str(), 0, KEY_ENUMERATE_SUB_KEYS, &hBase) != ERROR_SUCCESS) {
        return;
    }

    DWORD idx = 0;
    wchar_t nameBuf[256] = {};
    while (true) {
        DWORD nameLen = 256;
        const LONG res = RegEnumKeyExW(hBase, idx++, nameBuf, &nameLen, nullptr, nullptr, nullptr, nullptr);
        if (res == ERROR_NO_MORE_ITEMS) {
            break;
        }
        if (res != ERROR_SUCCESS) {
            continue;
        }

        const QString subName = QString::fromWCharArray(nameBuf, static_cast<int>(nameLen));
        const QString fullSub = basePath + QLatin1Char('\\') + subName;
        const QString cmdRaw = readRegString(root, fullSub + QStringLiteral(R"(\shell\open\command)"));
        const QString exePath = BrowserDiscovery::extractExeFromCommand(cmdRaw);

        QString normalizedExe;
        if (!CommandBuilder::validateExecutablePath(exePath, &normalizedExe, nullptr)) {
            continue;
        }
        const QFileInfo fi(normalizedExe);
        if (!fi.exists() || !fi.isFile()) {
            continue;
        }
        if (fi.fileName().compare(QStringLiteral("iexplore.exe"), Qt::CaseInsensitive) == 0) {
            continue;
        }

        const QString urlAssocKey = fullSub + QStringLiteral(R"(\Capabilities\URLAssociations)");
        const QString httpProgId = readRegString(root, urlAssocKey, QStringLiteral("http"));
        const QString httpsProgId = readRegString(root, urlAssocKey, QStringLiteral("https"));

        const QString key = normalizedExe.toLower();
        if (seenExeIndex->contains(key)) {
            InstalledBrowser &existing = (*outList)[seenExeIndex->value(key)];
            appendUniqueProgId(&existing.urlProgIds, httpsProgId);
            appendUniqueProgId(&existing.urlProgIds, httpProgId);
            continue;
        }

        QString displayName = readRegString(root, fullSub);
        if (displayName.isEmpty()) {
            displayName = readRegString(root, fullSub + QStringLiteral(R"(\Capabilities)"), QStringLiteral("ApplicationName"));
        }
        if (displayName.isEmpty()) {
            displayName = fi.completeBaseName();
        }

        InstalledBrowser b;
        b.name = displayName;
        b.exePath = normalizedExe;
        b.family = CommandBuilder::detectBrowserFamily(normalizedExe);
        appendUniqueProgId(&b.urlProgIds, httpsProgId);
        appendUniqueProgId(&b.urlProgIds, httpProgId);

        seenExeIndex->insert(key, outList->size());
        outList->append(b);
    }

    RegCloseKey(hBase);
}

} // namespace

QString BrowserDiscovery::extractExeFromCommand(const QString &rawCommand)
{
    QString text = rawCommand.trimmed();
    if (text.isEmpty()) {
        return {};
    }
    if (text.startsWith(QLatin1Char('"'))) {
        const int end = text.indexOf(QLatin1Char('"'), 1);
        if (end > 1) {
            return expandEnv(text.mid(1, end - 1).trimmed());
        }
        return {};
    }
    const int exePos = text.indexOf(QStringLiteral(".exe"), 0, Qt::CaseInsensitive);
    if (exePos > 0) {
        return expandEnv(text.left(exePos + 4).trimmed());
    }
    return expandEnv(text.section(QLatin1Char(' '), 0, 0).trimmed());
}

QList<InstalledBrowser> BrowserDiscovery::discoverInstalledBrowsers()
{
    QList<InstalledBrowser> list;
    QHash<QString, int> seen;

    scanRoot(HKEY_LOCAL_MACHINE, &list, &seen);
    scanRoot(HKEY_CURRENT_USER, &list, &seen);

    std::sort(list.begin(), list.end(), [](const InstalledBrowser &a, const InstalledBrowser &b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });

    return list;
}

int BrowserDiscovery::findDefaultBrowserIndex(const QList<InstalledBrowser> &browsers,
                                              const IRegistryBackend *registry,
                                              bool *outMatchedSystemDefault)
{
    if (outMatchedSystemDefault) {
        *outMatchedSystemDefault = false;
    }
    if (browsers.isEmpty()) {
        return -1;
    }

    WinRegistryBackend winBackend;
    const IRegistryBackend *reg = registry ? registry : &winBackend;

    auto findIndexByCommand = [&browsers](const QString &rawCmd) -> int {
        const QString exe = extractExeFromCommand(rawCmd);
        QString normalizedExe;
        if (!CommandBuilder::validateExecutablePath(exe, &normalizedExe, nullptr)) {
            return -1;
        }
        for (int i = 0; i < browsers.size(); ++i) {
            QString candidateExe;
            if (CommandBuilder::validateExecutablePath(browsers[i].exePath, &candidateExe, nullptr)
                && candidateExe.compare(normalizedExe, Qt::CaseInsensitive) == 0) {
                return i;
            }
        }
        return -1;
    };

    const QStringList protos = { QStringLiteral("https"), QStringLiteral("http") };
    for (const QString &proto : protos) {
        QString progId;
        if (!reg->readDefaultUrlProgId(proto, &progId, nullptr, nullptr) || progId.trimmed().isEmpty()) {
            continue;
        }
        progId = progId.trimmed();

        // 1. Prefer ProgId match via StartMenuInternet Capabilities\URLAssociations
        //    so active HKCU overrides do not mask the underlying Windows system default browser.
        for (int i = 0; i < browsers.size(); ++i) {
            for (const QString &registeredProgId : browsers[i].urlProgIds) {
                if (registeredProgId.compare(progId, Qt::CaseInsensitive) == 0) {
                    if (outMatchedSystemDefault) {
                        *outMatchedSystemDefault = true;
                    }
                    return i;
                }
            }
        }

        // 2. Fallback to HKLM command for the ProgId (also unaffected by HKCU redirection)
        int matchedIdx = findIndexByCommand(reg->readHklmCommand(progId));
        if (matchedIdx >= 0) {
            if (outMatchedSystemDefault) {
                *outMatchedSystemDefault = true;
            }
            return matchedIdx;
        }

        // 3. Fallback to effective command (handles per-user browser installs without HKLM or Capabilities)
        matchedIdx = findIndexByCommand(reg->readEffectiveCommand(progId));
        if (matchedIdx >= 0) {
            if (outMatchedSystemDefault) {
                *outMatchedSystemDefault = true;
            }
            return matchedIdx;
        }
    }

    // Could not obtain or match system default browser -> fall back to first browser in list
    return 0;
}
