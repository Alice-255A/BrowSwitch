#pragma once

#include "BrowserModels.h"

#include <QList>
#include <QString>

class IRegistryBackend;

class BrowserDiscovery {
public:
    static QList<InstalledBrowser> discoverInstalledBrowsers();
    static QString extractExeFromCommand(const QString &rawCommand);
    static int findDefaultBrowserIndex(const QList<InstalledBrowser> &browsers,
                                       const IRegistryBackend *registry = nullptr,
                                       bool *outMatchedSystemDefault = nullptr);
};
