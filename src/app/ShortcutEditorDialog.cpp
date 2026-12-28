#include "ShortcutEditorDialog.h"
#include "BrowserDiscovery.h"
#include "CommandBuilder.h"
#include "IconHelper.h"
#include "StateStore.h"

#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QListView>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QUuid>
#include <QVBoxLayout>

namespace {

QString replaceOrInsertDataDirArg(const QString &rawArgs, const QString &dataDir, BrowserFamily family)
{
    QString args = rawArgs.trimmed();
    const QString nativeDir = dataDir.trimmed().isEmpty()
        ? QString()
        : QDir::toNativeSeparators(QDir::cleanPath(dataDir.trimmed()));

    static const QRegularExpression chromiumRe(
        QStringLiteral(R"re((?:^|\s)--user-data-dir=(?:"[^"]*"|\S+))re"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression ffRe(
        QStringLiteral(R"re((?:^|\s)-profile\s+(?:"[^"]*"|\S+))re"),
        QRegularExpression::CaseInsensitiveOption);

    args.remove(chromiumRe);
    args.remove(ffRe);
    args = args.trimmed();

    if (!nativeDir.isEmpty()) {
        const QString flag = (family == BrowserFamily::Firefox)
            ? QStringLiteral("-profile \"%1\"").arg(nativeDir)
            : QStringLiteral("--user-data-dir=\"%1\"").arg(nativeDir);
        args = args.isEmpty() ? flag : (flag + QLatin1Char(' ') + args);
    }
    return args.trimmed();
}

} // namespace

ShortcutEditorDialog::ShortcutEditorDialog(const QList<ShortcutGroup> &groups,
                                           const QString &defaultGroup,
                                           const QString &profilesBaseDir,
                                           const ShortcutEntry *editEntry,
                                           QWidget *parent)
    : QDialog(parent)
    , m_isEdit(editEntry != nullptr)
    , m_profilesBaseDir(profilesBaseDir.trimmed().isEmpty()
                            ? QString()
                            : QDir::toNativeSeparators(QDir::cleanPath(profilesBaseDir.trimmed())))
    , m_autoProfileToken(QUuid::createUuid().toString(QUuid::Id128).left(8))
{
    setWindowTitle(m_isEdit ? tr("Edit Browser Shortcut") : tr("New Browser Shortcut"));
    setModal(true);
    setMinimumWidth(620);

    m_installedBrowsers = BrowserDiscovery::discoverInstalledBrowsers();
    bool matchedSystemDefault = false;
    const int defaultBrowserIdx = BrowserDiscovery::findDefaultBrowserIndex(
        m_installedBrowsers, nullptr, &matchedSystemDefault);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    auto makeLabel = [](const QString &text, QWidget *owner) {
        auto *lbl = new QLabel(text, owner);
        lbl->setObjectName(QStringLiteral("fieldLabel"));
        return lbl;
    };

    auto *form = new QFormLayout();
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(10);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    // 1. Custom display name
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(tr("e.g., Work Chrome, Personal Profile, Edge Work"));
    m_nameEdit->setMaxLength(80);
    form->addRow(makeLabel(tr("Display Name *"), this), m_nameEdit);

    // 2. Group selector
    m_groupCombo = new QComboBox(this);
    m_groupCombo->setView(new QListView(m_groupCombo));
    for (const ShortcutGroup &g : groups) {
        m_groupCombo->addItem(g.name, g.id);
    }
    const QString initialGroupId = m_isEdit ? editEntry->groupId : defaultGroup;
    const int grpIdx = m_groupCombo->findData(initialGroupId);
    if (grpIdx >= 0) {
        m_groupCombo->setCurrentIndex(grpIdx);
    }
    form->addRow(makeLabel(tr("Group"), this), m_groupCombo);

    // 3. Note
    m_noteEdit = new QPlainTextEdit(this);
    m_noteEdit->setPlaceholderText(tr("Optional: note account details, purpose, or reminders..."));
    m_noteEdit->setMaximumHeight(64);
    form->addRow(makeLabel(tr("Note"), this), m_noteEdit);

    auto *sep = new QFrame(this);
    sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet(QStringLiteral("color: #E2E8F0;"));
    form->addRow(sep);

    // 4. Quick pick installed browser (defaults to system default browser, or first installed browser)
    m_installedCombo = new QComboBox(this);
    m_installedCombo->setView(new QListView(m_installedCombo));
    for (int i = 0; i < m_installedBrowsers.size(); ++i) {
        const InstalledBrowser &b = m_installedBrowsers[i];
        ShortcutEntry dummy;
        dummy.targetExe = b.exePath;
        const QIcon ic = IconHelper::iconForShortcut(dummy);
        QString label = QStringLiteral("%1 (%2)").arg(b.name, QFileInfo(b.exePath).fileName());
        if (matchedSystemDefault && i == defaultBrowserIdx) {
            label += QLatin1Char(' ') + tr("[Default]");
        }
        m_installedCombo->addItem(ic, label, b.exePath);
    }
    if (m_installedBrowsers.isEmpty()) {
        m_installedCombo->setPlaceholderText(tr("No installed desktop browsers detected"));
        m_installedCombo->setCurrentIndex(-1);
        m_installedCombo->setEnabled(false);
    } else {
        m_installedCombo->setPlaceholderText(tr("Custom executable (configured in Advanced Settings)"));
    }
    connect(m_installedCombo, QOverload<int>::of(&QComboBox::activated),
            this, &ShortcutEditorDialog::onInstalledBrowserChosen);
    form->addRow(makeLabel(tr("Quick Select"), this), m_installedCombo);

    root->addLayout(form);

    // 5. Collapsible Advanced Settings section
    m_advancedToggleBtn = new QPushButton(this);
    m_advancedToggleBtn->setObjectName(QStringLiteral("advancedToggle"));
    m_advancedToggleBtn->setCheckable(true);
    m_advancedToggleBtn->setCursor(Qt::PointingHandCursor);
    m_advancedToggleBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_advancedToggleBtn->setMinimumHeight(38);

    auto *advHeaderLayout = new QHBoxLayout(m_advancedToggleBtn);
    advHeaderLayout->setContentsMargins(12, 6, 12, 6);
    advHeaderLayout->setSpacing(8);

    m_advancedTitleLabel = new QLabel(tr("Advanced Settings"), m_advancedToggleBtn);
    m_advancedTitleLabel->setObjectName(QStringLiteral("advancedToggleTitle"));
    m_advancedTitleLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

    m_advancedSummaryLabel = new QLabel(m_advancedToggleBtn);
    m_advancedSummaryLabel->setObjectName(QStringLiteral("advancedToggleSummary"));
    m_advancedSummaryLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

    m_advancedChevronLabel = new QLabel(m_advancedToggleBtn);
    m_advancedChevronLabel->setFixedSize(12, 12);
    m_advancedChevronLabel->setAlignment(Qt::AlignCenter);
    m_advancedChevronLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

    advHeaderLayout->addWidget(m_advancedTitleLabel, 0, Qt::AlignVCenter);
    advHeaderLayout->addWidget(m_advancedSummaryLabel, 0, Qt::AlignVCenter);
    advHeaderLayout->addStretch(1);
    advHeaderLayout->addWidget(m_advancedChevronLabel, 0, Qt::AlignVCenter);
    root->addWidget(m_advancedToggleBtn);

    m_advancedPanel = new QFrame(this);
    m_advancedPanel->setObjectName(QStringLiteral("advancedPanel"));
    auto *advPanelLayout = new QVBoxLayout(m_advancedPanel);
    advPanelLayout->setContentsMargins(14, 12, 14, 12);
    advPanelLayout->setSpacing(0);

    auto *advForm = new QFormLayout();
    advForm->setHorizontalSpacing(12);
    advForm->setVerticalSpacing(10);
    advForm->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    advForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    // 5a. Target exe (forced LTR for Windows file paths)
    auto *exeRow = new QHBoxLayout();
    exeRow->setSpacing(8);
    m_exeEdit = new QLineEdit(m_advancedPanel);
    m_exeEdit->setLayoutDirection(Qt::LeftToRight);
    m_exeEdit->setPlaceholderText(QStringLiteral(R"(C:\Program Files\Google\Chrome\Application\chrome.exe)"));
    auto *browseExeBtn = new QPushButton(tr("Browse..."), m_advancedPanel);
    connect(browseExeBtn, &QPushButton::clicked, this, &ShortcutEditorDialog::onBrowseExe);
    exeRow->addWidget(m_exeEdit, 1);
    exeRow->addWidget(browseExeBtn);
    advForm->addRow(makeLabel(tr("Target Executable *"), m_advancedPanel), exeRow);

    // 5b. Profile data dir (defaults to built-in app folder, supports external folder selection)
    auto *dataDirCol = new QVBoxLayout();
    dataDirCol->setSpacing(4);
    auto *dataDirRow = new QHBoxLayout();
    dataDirRow->setSpacing(8);
    m_dataDirEdit = new QLineEdit(m_advancedPanel);
    m_dataDirEdit->setLayoutDirection(Qt::LeftToRight);
    m_dataDirEdit->setPlaceholderText(tr("Optional: separate profile data dir, e.g. D:\\ChromeProfile4"));
    auto *browseDataBtn = new QPushButton(tr("Select Folder..."), m_advancedPanel);
    auto *internalDataBtn = new QPushButton(tr("Use Built-in"), m_advancedPanel);
    internalDataBtn->setEnabled(!m_profilesBaseDir.isEmpty());
    connect(browseDataBtn, &QPushButton::clicked, this, &ShortcutEditorDialog::onBrowseDataDir);
    connect(internalDataBtn, &QPushButton::clicked, this, &ShortcutEditorDialog::onUseInternalDataDir);
    dataDirRow->addWidget(m_dataDirEdit, 1);
    dataDirRow->addWidget(browseDataBtn);
    dataDirRow->addWidget(internalDataBtn);
    m_dataDirHintLabel = new QLabel(m_advancedPanel);
    m_dataDirHintLabel->setObjectName(QStringLiteral("mutedHint"));
    m_dataDirHintLabel->setWordWrap(true);
    dataDirCol->addLayout(dataDirRow);
    dataDirCol->addWidget(m_dataDirHintLabel);
    advForm->addRow(makeLabel(tr("Profile Data Dir"), m_advancedPanel), dataDirCol);

    // 5c. Full launch arguments (forced LTR)
    m_argsEdit = new QLineEdit(m_advancedPanel);
    m_argsEdit->setLayoutDirection(Qt::LeftToRight);
    m_argsEdit->setPlaceholderText(tr("Optional: launch flags (auto-synced with Data Dir above)"));
    advForm->addRow(makeLabel(tr("Launch Arguments"), m_advancedPanel), m_argsEdit);

    // 5d. Custom icon
    auto *iconRow = new QHBoxLayout();
    iconRow->setSpacing(8);
    m_iconPreview = new QLabel(m_advancedPanel);
    m_iconPreview->setFixedSize(32, 32);
    m_iconPreview->setAlignment(Qt::AlignCenter);
    m_iconPathEdit = new QLineEdit(m_advancedPanel);
    m_iconPathEdit->setLayoutDirection(Qt::LeftToRight);
    m_iconPathEdit->setPlaceholderText(tr("Default: use target browser icon"));
    auto *browseIconBtn = new QPushButton(tr("Choose Icon..."), m_advancedPanel);
    auto *resetIconBtn = new QPushButton(tr("Reset"), m_advancedPanel);
    connect(browseIconBtn, &QPushButton::clicked, this, &ShortcutEditorDialog::onBrowseIcon);
    connect(resetIconBtn, &QPushButton::clicked, this, &ShortcutEditorDialog::onResetIcon);
    iconRow->addWidget(m_iconPreview);
    iconRow->addWidget(m_iconPathEdit, 1);
    iconRow->addWidget(browseIconBtn);
    iconRow->addWidget(resetIconBtn);
    advForm->addRow(makeLabel(tr("Shortcut Icon"), m_advancedPanel), iconRow);

    advPanelLayout->addLayout(advForm);
    root->addWidget(m_advancedPanel);

    // Command preview (forced LTR)
    auto *previewTitle = new QLabel(tr("Live Command Preview (written to HKCU registry)"), this);
    previewTitle->setObjectName(QStringLiteral("sectionTitle"));
    root->addWidget(previewTitle);

    m_commandPreview = new QPlainTextEdit(this);
    m_commandPreview->setObjectName(QStringLiteral("commandPreview"));
    m_commandPreview->setLayoutDirection(Qt::LeftToRight);
    m_commandPreview->setReadOnly(true);
    m_commandPreview->setMaximumHeight(74);
    root->addWidget(m_commandPreview);

    m_validationLabel = new QLabel(this);
    m_validationLabel->setWordWrap(true);
    root->addWidget(m_validationLabel);

    root->addStretch();

    auto *btnRow = new QHBoxLayout();
    btnRow->addStretch();
    auto *cancelBtn = new QPushButton(tr("Cancel"), this);
    m_okBtn = new QPushButton(m_isEdit ? tr("Save Changes") : tr("Create Shortcut"), this);
    m_okBtn->setObjectName(QStringLiteral("primaryButton"));
    m_okBtn->setDefault(true);

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_okBtn, &QPushButton::clicked, this, &QDialog::accept);
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(m_okBtn);
    root->addLayout(btnRow);

    if (m_isEdit) {
        m_usingAutoInternalDir = false;
        m_nameEdit->setText(editEntry->customName.isEmpty() ? editEntry->displayName : editEntry->customName);
        m_noteEdit->setPlainText(editEntry->note);
        m_exeEdit->setText(editEntry->targetExe);
        m_argsEdit->setText(editEntry->arguments);
        m_dataDirEdit->setText(editEntry->userDataDir);
        m_iconIndex = editEntry->iconIndex;
        if (!editEntry->iconLocation.isEmpty()
            && editEntry->iconLocation.compare(editEntry->targetExe, Qt::CaseInsensitive) != 0) {
            m_iconPathEdit->setText(editEntry->iconLocation);
        }
        m_lastExeFamily = CommandBuilder::detectBrowserFamily(m_exeEdit->text().trimmed());
        syncQuickSelectToExe(m_exeEdit->text());
    } else {
        if (defaultBrowserIdx >= 0 && defaultBrowserIdx < m_installedBrowsers.size()) {
            m_installedCombo->setCurrentIndex(defaultBrowserIdx);
            m_exeEdit->setText(m_installedBrowsers[defaultBrowserIdx].exePath);
            m_lastExeFamily = CommandBuilder::detectBrowserFamily(m_exeEdit->text().trimmed());
        }
        if (!m_profilesBaseDir.isEmpty()) {
            m_usingAutoInternalDir = true;
            const QString defaultInternalDir = StateStore::buildProfileDirPath(
                m_profilesBaseDir, QString(), m_autoProfileToken);
            m_dataDirEdit->setText(defaultInternalDir);
            applyDataDirToArguments(defaultInternalDir);
        }
    }

    connect(m_advancedToggleBtn, &QPushButton::toggled, this, &ShortcutEditorDialog::onToggleAdvanced);
    connect(m_nameEdit, &QLineEdit::textChanged, this, &ShortcutEditorDialog::onNameEdited);
    connect(m_exeEdit, &QLineEdit::textChanged, this, &ShortcutEditorDialog::onExeEdited);
    connect(m_dataDirEdit, &QLineEdit::textChanged, this, &ShortcutEditorDialog::onDataDirEdited);
    connect(m_argsEdit, &QLineEdit::textChanged, this, &ShortcutEditorDialog::onArgumentsEdited);
    connect(m_iconPathEdit, &QLineEdit::textChanged, this, [this]() {
        updateIconPreview();
        updateAdvancedSummary();
    });

    const bool startExpanded = (!m_isEdit && m_installedBrowsers.isEmpty())
        || (m_isEdit && !editEntry->valid);
    m_advancedToggleBtn->blockSignals(true);
    m_advancedToggleBtn->setChecked(startExpanded);
    m_advancedToggleBtn->blockSignals(false);
    setAdvancedExpanded(startExpanded, false);

    updateDataDirHint();
    updateAdvancedSummary();
    updateIconPreview();
    refreshPreviewAndValidation();

    ensurePolished();
    if (layout()) {
        layout()->activate();
    }
    const int minH = minimumSizeHint().height();
    setMinimumHeight(minH);
    resize(680, qMax(sizeHint().height(), minH));
    m_nameEdit->setFocus();
}

QString ShortcutEditorDialog::customName() const
{
    return m_nameEdit->text().trimmed();
}

QString ShortcutEditorDialog::selectedGroupId() const
{
    const QString gid = m_groupCombo->currentData().toString();
    return gid.isEmpty() ? defaultGroupId() : gid;
}

QString ShortcutEditorDialog::note() const
{
    return m_noteEdit->toPlainText().trimmed();
}

ShortcutWriteSpec ShortcutEditorDialog::writeSpec() const
{
    ShortcutWriteSpec spec;
    spec.targetExe = m_exeEdit->text().trimmed();
    spec.arguments = m_argsEdit->text().trimmed();
    spec.description = note();
    const QString customIcon = m_iconPathEdit->text().trimmed();
    if (!customIcon.isEmpty()) {
        spec.iconLocation = customIcon;
        spec.iconIndex = m_iconIndex;
    } else {
        spec.iconLocation = spec.targetExe;
        spec.iconIndex = 0;
    }
    return spec;
}

void ShortcutEditorDialog::onNameEdited(const QString &text)
{
    if (m_usingAutoInternalDir && !m_profilesBaseDir.isEmpty()) {
        const QString updatedDir = StateStore::buildProfileDirPath(
            m_profilesBaseDir, text, m_autoProfileToken);
        if (m_dataDirEdit->text() != updatedDir) {
            m_syncingDataDir = true;
            m_dataDirEdit->setText(updatedDir);
            m_syncingDataDir = false;
            applyDataDirToArguments(updatedDir);
            updateDataDirHint();
            updateAdvancedSummary();
        }
    }
    refreshPreviewAndValidation();
}

void ShortcutEditorDialog::onInstalledBrowserChosen(int index)
{
    if (index < 0 || index >= m_installedBrowsers.size()) {
        return;
    }
    const QString exe = m_installedBrowsers[index].exePath;
    if (exe.isEmpty()) {
        return;
    }
    m_syncingQuickSelect = true;
    m_exeEdit->setText(exe);
    m_syncingQuickSelect = false;
}

void ShortcutEditorDialog::onToggleAdvanced(bool expanded)
{
    setAdvancedExpanded(expanded, true);
}

void ShortcutEditorDialog::setAdvancedExpanded(bool expanded, bool adjustDialogHeight)
{
    static const QIcon downIcon(QStringLiteral(":/icons/chevron_down.svg"));
    static const QIcon upActiveIcon(QStringLiteral(":/icons/chevron_up_active.svg"));

    m_advancedChevronLabel->setPixmap((expanded ? upActiveIcon : downIcon).pixmap(12, 12));
    m_advancedTitleLabel->setProperty("active", expanded);
    m_advancedTitleLabel->style()->unpolish(m_advancedTitleLabel);
    m_advancedTitleLabel->style()->polish(m_advancedTitleLabel);
    m_advancedSummaryLabel->setVisible(!expanded);
    m_advancedPanel->setVisible(expanded);

    if (adjustDialogHeight) {
        setMinimumHeight(0);
        if (layout()) {
            layout()->invalidate();
            layout()->activate();
        }
        const int minH = minimumSizeHint().height();
        const int targetH = qMax(sizeHint().height(), minH);
        setMinimumHeight(minH);
        resize(width(), targetH);
    }
}

void ShortcutEditorDialog::syncQuickSelectToExe(const QString &exePath)
{
    if (m_installedBrowsers.isEmpty()) {
        return;
    }

    QString normalizedExe;
    int matchedIdx = -1;
    if (CommandBuilder::validateExecutablePath(exePath, &normalizedExe, nullptr)) {
        for (int i = 0; i < m_installedBrowsers.size(); ++i) {
            if (m_installedBrowsers[i].exePath.compare(normalizedExe, Qt::CaseInsensitive) == 0) {
                matchedIdx = i;
                break;
            }
        }
    }

    m_installedCombo->blockSignals(true);
    m_installedCombo->setCurrentIndex(matchedIdx);
    m_installedCombo->blockSignals(false);
}

void ShortcutEditorDialog::applyDataDirToArguments(const QString &dataDir)
{
    if (m_syncingArgs) {
        return;
    }
    m_syncingArgs = true;
    const BrowserFamily fam = CommandBuilder::detectBrowserFamily(m_exeEdit->text().trimmed());
    const QString updated = replaceOrInsertDataDirArg(m_argsEdit->text(), dataDir, fam);
    m_argsEdit->setText(updated);
    m_syncingArgs = false;
}

void ShortcutEditorDialog::onBrowseExe()
{
    const QString cur = m_exeEdit->text().trimmed();
    const QString startDir = QFileInfo::exists(cur) ? QFileInfo(cur).absolutePath() : QStringLiteral("C:/Program Files");
    const QString file = QFileDialog::getOpenFileName(this,
                                                      tr("Select Browser Executable"),
                                                      startDir,
                                                      tr("Executables (*.exe)"));
    if (file.isEmpty()) {
        return;
    }
    m_exeEdit->setText(QDir::toNativeSeparators(QDir::cleanPath(file)));
}

void ShortcutEditorDialog::onBrowseDataDir()
{
    const QString cur = m_dataDirEdit->text().trimmed();
    QString startDir = QDir::homePath();
    if (!cur.isEmpty() && QFileInfo::exists(cur)) {
        startDir = cur;
    } else if (!m_usingAutoInternalDir && !cur.isEmpty() && QFileInfo(cur).absoluteDir().exists()) {
        startDir = QFileInfo(cur).absolutePath();
    }

    const QString dir = QFileDialog::getExistingDirectory(this,
                                                          tr("Select or Create Browser Profile Data Folder"),
                                                          startDir,
                                                          QFileDialog::ShowDirsOnly);
    if (dir.isEmpty()) {
        return;
    }
    m_usingAutoInternalDir = false;
    m_dataDirEdit->setText(QDir::toNativeSeparators(QDir::cleanPath(dir)));
}

void ShortcutEditorDialog::onUseInternalDataDir()
{
    if (m_profilesBaseDir.isEmpty()) {
        return;
    }
    const QString internalDir = StateStore::buildProfileDirPath(
        m_profilesBaseDir, m_nameEdit->text(), m_autoProfileToken);
    m_usingAutoInternalDir = !m_isEdit;
    m_syncingDataDir = true;
    m_dataDirEdit->setText(internalDir);
    m_syncingDataDir = false;
    applyDataDirToArguments(internalDir);
    updateDataDirHint();
    updateAdvancedSummary();
    refreshPreviewAndValidation();
}

void ShortcutEditorDialog::onBrowseIcon()
{
    const QString cur = m_iconPathEdit->text().trimmed();
    const QString startDir = QFileInfo::exists(cur) ? QFileInfo(cur).absolutePath() : QDir::homePath();
    const QString file = QFileDialog::getOpenFileName(this,
                                                      tr("Select Shortcut Icon"),
                                                      startDir,
                                                      tr("Icons & Binaries (*.ico *.exe *.dll)"));
    if (file.isEmpty()) {
        return;
    }
    m_iconIndex = 0;
    m_iconPathEdit->setText(QDir::toNativeSeparators(QDir::cleanPath(file)));
}

void ShortcutEditorDialog::onResetIcon()
{
    m_iconIndex = 0;
    m_iconPathEdit->clear();
    updateIconPreview();
    updateAdvancedSummary();
}

void ShortcutEditorDialog::onExeEdited(const QString &text)
{
    if (!m_syncingQuickSelect) {
        syncQuickSelectToExe(text);
    }

    const BrowserFamily newFamily = CommandBuilder::detectBrowserFamily(text.trimmed());
    if (newFamily != m_lastExeFamily) {
        m_lastExeFamily = newFamily;
        if (!m_dataDirEdit->text().trimmed().isEmpty()) {
            applyDataDirToArguments(m_dataDirEdit->text());
        }
    }

    updateIconPreview();
    updateAdvancedSummary();
    refreshPreviewAndValidation();
}

void ShortcutEditorDialog::onDataDirEdited(const QString &text)
{
    if (m_syncingDataDir || m_syncingArgs) {
        return;
    }
    m_usingAutoInternalDir = false;
    applyDataDirToArguments(text);
    updateDataDirHint();
    updateAdvancedSummary();
    refreshPreviewAndValidation();
}

void ShortcutEditorDialog::onArgumentsEdited(const QString &text)
{
    if (!m_syncingArgs) {
        m_syncingArgs = true;
        const BrowserFamily fam = CommandBuilder::detectBrowserFamily(m_exeEdit->text().trimmed());
        QString hint;
        QString extractedDir;
        CommandBuilder::extractProfileHints(text, fam, &hint, &extractedDir);
        if (m_dataDirEdit->text().trimmed() != extractedDir) {
            m_usingAutoInternalDir = false;
            m_syncingDataDir = true;
            m_dataDirEdit->setText(extractedDir);
            m_syncingDataDir = false;
            updateDataDirHint();
            updateAdvancedSummary();
        }
        m_syncingArgs = false;
    }
    refreshPreviewAndValidation();
}

void ShortcutEditorDialog::updateDataDirHint()
{
    const QString dir = m_dataDirEdit->text().trimmed();
    if (dir.isEmpty()) {
        m_dataDirHintLabel->setText(tr("Empty: uses browser's default profile (no separate data folder)"));
    } else if (StateStore::isPathWithinProfilesDir(dir, m_profilesBaseDir)) {
        if (QDir(dir).exists()) {
            m_dataDirHintLabel->setText(tr("Built-in profile folder (already exists)"));
        } else {
            m_dataDirHintLabel->setText(tr("Built-in profile folder (created automatically on save)"));
        }
    } else {
        m_dataDirHintLabel->setText(tr("External profile folder"));
    }
}

void ShortcutEditorDialog::updateAdvancedSummary()
{
    QStringList parts;
    const QString dir = m_dataDirEdit->text().trimmed();
    if (dir.isEmpty()) {
        parts << tr("Default profile");
    } else if (StateStore::isPathWithinProfilesDir(dir, m_profilesBaseDir)) {
        parts << tr("Built-in dir");
    } else {
        parts << tr("External dir");
    }

    if (!m_iconPathEdit->text().trimmed().isEmpty()) {
        parts << tr("Custom icon");
    }

    m_advancedSummaryLabel->setText(parts.join(QStringLiteral(" · ")));
}

void ShortcutEditorDialog::updateIconPreview()
{
    ShortcutEntry dummy;
    dummy.targetExe = m_exeEdit->text().trimmed();
    dummy.iconLocation = m_iconPathEdit->text().trimmed();
    dummy.iconIndex = m_iconIndex;
    const QIcon ic = IconHelper::iconForShortcut(dummy);
    m_iconPreview->setPixmap(ic.pixmap(28, 28));
}

void ShortcutEditorDialog::refreshPreviewAndValidation()
{
    const QString name = m_nameEdit->text().trimmed();
    const QString exe = m_exeEdit->text().trimmed();
    const QString dataDir = m_dataDirEdit->text().trimmed();
    const QString args = m_argsEdit->text().trimmed();

    QString normalizedExe;
    QString err;
    bool exeArgsOk = true;

    if (dataDir.contains(QLatin1Char('"'))) {
        exeArgsOk = false;
        err = tr("Profile data directory path cannot contain quotes.");
    } else if (!CommandBuilder::validateExecutablePath(exe, &normalizedExe, &err)) {
        exeArgsOk = false;
    } else {
        const QFileInfo fi(normalizedExe);
        if (!fi.exists() || !fi.isFile()) {
            exeArgsOk = false;
            err = tr("Target executable does not exist: %1").arg(normalizedExe);
        }
    }

    QString cmd;
    if (exeArgsOk) {
        const BrowserFamily fam = CommandBuilder::detectBrowserFamily(normalizedExe);
        if (!CommandBuilder::buildCommand(normalizedExe, args, fam, &cmd, &err)) {
            exeArgsOk = false;
        }
    }

    if (exeArgsOk) {
        m_commandPreview->setPlainText(cmd);
        if (name.isEmpty()) {
            m_validationLabel->setStyleSheet(QStringLiteral("color: #B45309; font-size: 12px;"));
            m_validationLabel->setText(tr("Please enter a display name."));
            m_okBtn->setEnabled(false);
        } else {
            const BrowserFamily fam = CommandBuilder::detectBrowserFamily(normalizedExe);
            m_validationLabel->setStyleSheet(QStringLiteral("color: #15803D; font-size: 12px;"));
            m_validationLabel->setText(
                tr("Valid configuration (detected: %1). Saving will create a real .lnk file in the built-in library.")
                    .arg(browserFamilyDisplayName(fam)));
            m_okBtn->setEnabled(true);
        }
    } else {
        m_commandPreview->clear();
        m_validationLabel->setStyleSheet(QStringLiteral("color: #B91C1C; font-size: 12px;"));
        m_validationLabel->setText(err);
        m_okBtn->setEnabled(false);
    }
}
