#pragma once

#include "BrowserModels.h"

#include <QDialog>
#include <QList>

class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

class ShortcutEditorDialog : public QDialog {
    Q_OBJECT
public:
    ShortcutEditorDialog(const QList<ShortcutGroup> &groups,
                         const QString &defaultGroup,
                         const QString &profilesBaseDir,
                         const ShortcutEntry *editEntry = nullptr,
                         QWidget *parent = nullptr);

    QString customName() const;
    QString selectedGroupId() const;
    QString note() const;
    ShortcutWriteSpec writeSpec() const;

private slots:
    void onNameEdited(const QString &text);
    void onInstalledBrowserChosen(int index);
    void onToggleAdvanced(bool expanded);
    void onBrowseExe();
    void onBrowseDataDir();
    void onUseInternalDataDir();
    void onBrowseIcon();
    void onResetIcon();
    void onExeEdited(const QString &text);
    void onDataDirEdited(const QString &text);
    void onArgumentsEdited(const QString &text);
    void refreshPreviewAndValidation();

private:
    void setAdvancedExpanded(bool expanded, bool adjustDialogHeight);
    void syncQuickSelectToExe(const QString &exePath);
    void applyDataDirToArguments(const QString &dataDir);
    void updateDataDirHint();
    void updateAdvancedSummary();
    void updateIconPreview();

    bool m_isEdit = false;
    QString m_profilesBaseDir;
    QString m_autoProfileToken;
    bool m_usingAutoInternalDir = false;
    QList<InstalledBrowser> m_installedBrowsers;
    BrowserFamily m_lastExeFamily = BrowserFamily::Generic;
    bool m_syncingArgs = false;
    bool m_syncingDataDir = false;
    bool m_syncingQuickSelect = false;
    int m_iconIndex = 0;

    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_groupCombo = nullptr;
    QPlainTextEdit *m_noteEdit = nullptr;
    QComboBox *m_installedCombo = nullptr;

    QPushButton *m_advancedToggleBtn = nullptr;
    QLabel *m_advancedTitleLabel = nullptr;
    QLabel *m_advancedSummaryLabel = nullptr;
    QLabel *m_advancedChevronLabel = nullptr;
    QFrame *m_advancedPanel = nullptr;

    QLineEdit *m_exeEdit = nullptr;
    QLineEdit *m_dataDirEdit = nullptr;
    QLabel *m_dataDirHintLabel = nullptr;
    QLineEdit *m_argsEdit = nullptr;

    QLabel *m_iconPreview = nullptr;
    QLineEdit *m_iconPathEdit = nullptr;

    QPlainTextEdit *m_commandPreview = nullptr;
    QLabel *m_validationLabel = nullptr;
    QPushButton *m_okBtn = nullptr;
};
