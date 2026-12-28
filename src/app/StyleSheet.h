#pragma once

#include <QColor>
#include <QPalette>
#include <QString>

inline QPalette buildAppPalette(bool dark)
{
    QPalette pal;
    if (dark) {
        pal.setColor(QPalette::Window, QColor(QStringLiteral("#0B1120")));
        pal.setColor(QPalette::WindowText, QColor(QStringLiteral("#F1F5F9")));
        pal.setColor(QPalette::Base, QColor(QStringLiteral("#1E293B")));
        pal.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#151F32")));
        pal.setColor(QPalette::ToolTipBase, QColor(QStringLiteral("#1E293B")));
        pal.setColor(QPalette::ToolTipText, QColor(QStringLiteral("#F1F5F9")));
        pal.setColor(QPalette::Text, QColor(QStringLiteral("#F1F5F9")));
        pal.setColor(QPalette::PlaceholderText, QColor(QStringLiteral("#64748B")));
        pal.setColor(QPalette::Button, QColor(QStringLiteral("#1E293B")));
        pal.setColor(QPalette::ButtonText, QColor(QStringLiteral("#E2E8F0")));
        pal.setColor(QPalette::BrightText, QColor(QStringLiteral("#FFFFFF")));
        pal.setColor(QPalette::Highlight, QColor(QStringLiteral("#3B82F6")));
        pal.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#FFFFFF")));
        pal.setColor(QPalette::Link, QColor(QStringLiteral("#60A5FA")));
        pal.setColor(QPalette::Mid, QColor(QStringLiteral("#334155")));
        pal.setColor(QPalette::Dark, QColor(QStringLiteral("#0F172A")));
        pal.setColor(QPalette::Light, QColor(QStringLiteral("#334155")));
        pal.setColor(QPalette::Disabled, QPalette::WindowText, QColor(QStringLiteral("#64748B")));
        pal.setColor(QPalette::Disabled, QPalette::Text, QColor(QStringLiteral("#64748B")));
        pal.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(QStringLiteral("#64748B")));
    } else {
        pal.setColor(QPalette::Window, QColor(QStringLiteral("#F4F6F9")));
        pal.setColor(QPalette::WindowText, QColor(QStringLiteral("#0F172A")));
        pal.setColor(QPalette::Base, QColor(QStringLiteral("#F8FAFC")));
        pal.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#F1F5F9")));
        pal.setColor(QPalette::ToolTipBase, QColor(QStringLiteral("#FFFFFF")));
        pal.setColor(QPalette::ToolTipText, QColor(QStringLiteral("#0F172A")));
        pal.setColor(QPalette::Text, QColor(QStringLiteral("#0F172A")));
        pal.setColor(QPalette::PlaceholderText, QColor(QStringLiteral("#94A3B8")));
        pal.setColor(QPalette::Button, QColor(QStringLiteral("#FFFFFF")));
        pal.setColor(QPalette::ButtonText, QColor(QStringLiteral("#1E293B")));
        pal.setColor(QPalette::BrightText, QColor(QStringLiteral("#FFFFFF")));
        pal.setColor(QPalette::Highlight, QColor(QStringLiteral("#2563EB")));
        pal.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#FFFFFF")));
        pal.setColor(QPalette::Link, QColor(QStringLiteral("#2563EB")));
        pal.setColor(QPalette::Mid, QColor(QStringLiteral("#CBD5E1")));
        pal.setColor(QPalette::Dark, QColor(QStringLiteral("#94A3B8")));
        pal.setColor(QPalette::Light, QColor(QStringLiteral("#FFFFFF")));
        pal.setColor(QPalette::Disabled, QPalette::WindowText, QColor(QStringLiteral("#94A3B8")));
        pal.setColor(QPalette::Disabled, QPalette::Text, QColor(QStringLiteral("#94A3B8")));
        pal.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(QStringLiteral("#94A3B8")));
    }
    return pal;
}

inline QString appStyleSheet(bool dark = false)
{
    QString qss = QStringLiteral(R"(
QMainWindow, QDialog, QWidget#centralRoot {
    background-color: @@WINDOW_BG@@;
    color: @@TEXT_PRIMARY@@;
}

QMessageBox QLabel {
    color: @@TEXT_PRIMARY@@;
    background: transparent;
}

QFrame#statusCard, QFrame#toolbarCard, QFrame#groupCard, QFrame#listCard, QFrame#detailCard {
    background-color: @@CARD_BG@@;
    border: 1px solid @@BORDER_SUBTLE@@;
    border-radius: 10px;
}

QFrame#warningBanner {
    background-color: @@WARN_BANNER_BG@@;
    border: 1px solid @@WARN_BANNER_BORDER@@;
    border-radius: 8px;
}

QFrame#groupNoteBanner {
    background-color: @@SUBTLE_SURFACE@@;
    border: 1px solid @@BORDER_SUBTLE@@;
    border-radius: 7px;
}

QFrame#detailNoteBox {
    background-color: @@SUBTLE_SURFACE@@;
    border: 1px solid @@BORDER_SUBTLE@@;
    border-radius: 7px;
}

QFrame#dialogSeparator {
    background-color: @@BORDER_SUBTLE@@;
    border: none;
    min-height: 1px;
    max-height: 1px;
}

QPushButton#advancedToggle {
    background-color: @@CARD_BG@@;
    border: 1px solid @@BORDER_SUBTLE@@;
    border-radius: 8px;
    padding: 0px;
    text-align: left;
    outline: none;
}

QPushButton#advancedToggle:hover {
    background-color: @@SUBTLE_SURFACE@@;
    border-color: @@BORDER_INPUT@@;
}

QPushButton#advancedToggle:checked {
    background-color: @@ACCENT_SOFT_BG@@;
    border-color: @@ACCENT_SOFT_BORDER@@;
}

QLabel#advancedToggleTitle {
    font-size: 13px;
    font-weight: 600;
    color: @@TEXT_SECTION@@;
    background: transparent;
}

QLabel#advancedToggleTitle[active="true"] {
    color: @@ACCENT_SOFT_TEXT@@;
}

QFrame#advancedPanel {
    background-color: @@CARD_BG@@;
    border: 1px solid @@BORDER_SUBTLE@@;
    border-radius: 8px;
}

QLabel#warningText {
    color: @@WARN_BANNER_TEXT@@;
    font-size: 12px;
}

QLabel#statusTitle {
    font-size: 16px;
    font-weight: 700;
    color: @@TEXT_PRIMARY@@;
}

QLabel#statusSub {
    font-size: 12px;
    color: @@TEXT_SECONDARY@@;
}

QLabel#sectionTitle {
    font-size: 13px;
    font-weight: 700;
    color: @@TEXT_SECTION@@;
}

QLabel#mutedHint {
    font-size: 12px;
    color: @@TEXT_MUTED@@;
}

QLabel#fieldLabel {
    font-size: 12px;
    font-weight: 600;
    color: @@TEXT_SECONDARY@@;
}

QLabel#fieldValue {
    font-size: 12px;
    color: @@TEXT_PRIMARY@@;
}

QLabel#validationLabel {
    font-size: 12px;
    color: @@TEXT_SECONDARY@@;
}

QLabel#validationLabel[state="ok"] {
    color: @@VALID_OK_TEXT@@;
}

QLabel#validationLabel[state="warn"] {
    color: @@VALID_WARN_TEXT@@;
}

QLabel#validationLabel[state="error"] {
    color: @@VALID_ERR_TEXT@@;
}

QLabel#statusBadgeActive {
    background-color: @@BADGE_ACTIVE_BG@@;
    color: @@BADGE_ACTIVE_TEXT@@;
    border-radius: 11px;
    padding: 3px 11px;
    min-height: 16px;
    font-size: 12px;
    font-weight: 700;
}

QLabel#statusBadgeDefault {
    background-color: @@BADGE_DEFAULT_BG@@;
    color: @@BADGE_DEFAULT_TEXT@@;
    border-radius: 11px;
    padding: 3px 11px;
    min-height: 16px;
    font-size: 12px;
    font-weight: 700;
}

QLabel#statusBadgeWarn {
    background-color: @@BADGE_WARN_BG@@;
    color: @@BADGE_WARN_TEXT@@;
    border-radius: 11px;
    padding: 3px 11px;
    min-height: 16px;
    font-size: 12px;
    font-weight: 700;
}

QLineEdit, QComboBox {
    background-color: @@INPUT_BG@@;
    border: 1px solid @@BORDER_INPUT@@;
    border-radius: 6px;
    padding: 6px 10px;
    color: @@TEXT_PRIMARY@@;
    selection-background-color: @@ACCENT@@;
    selection-color: #FFFFFF;
}

QComboBox {
    min-height: 20px;
}

QComboBox:hover {
    background-color: @@INPUT_FOCUS_BG@@;
    border-color: @@BORDER_HOVER@@;
}

QLineEdit:focus, QComboBox:focus, QComboBox:on, QPlainTextEdit:focus {
    border-color: @@ACCENT@@;
    background-color: @@INPUT_FOCUS_BG@@;
}

QComboBox::drop-down {
    subcontrol-origin: padding;
    width: 26px;
    border: none;
    background: transparent;
}

QComboBox::down-arrow {
    image: url(@@ICON_CHEVRON_DOWN@@);
    width: 12px;
    height: 12px;
}

QComboBox::down-arrow:on {
    image: url(@@ICON_CHEVRON_DOWN_ACTIVE@@);
}

QComboBox QAbstractItemView {
    background-color: @@POPUP_BG@@;
    border: 1px solid @@BORDER_INPUT@@;
    border-radius: 4px;
    padding: 4px;
    outline: none;
    color: @@TEXT_PRIMARY@@;
    selection-background-color: @@ACCENT_SOFT_BG@@;
    selection-color: @@ACCENT_SOFT_TEXT@@;
}

QComboBox QAbstractItemView::item {
    min-height: 28px;
    padding: 4px 10px;
    border-radius: 5px;
}

QComboBox QAbstractItemView::item:hover {
    background-color: @@HOVER_BG@@;
    color: @@TEXT_PRIMARY@@;
}

QComboBox QAbstractItemView::item:selected {
    background-color: @@ACCENT_SOFT_BG@@;
    color: @@ACCENT_SOFT_TEXT@@;
}

QLabel#detailTitleEditable {
    font-size: 16px;
    font-weight: 700;
    color: @@TEXT_PRIMARY@@;
    padding: 2px 5px;
    border: 1.5px solid transparent;
    border-radius: 6px;
}

QLabel#detailTitleEditable:hover {
    background-color: @@HOVER_BG@@;
}

QLineEdit#inlineRenameEdit {
    background-color: @@INPUT_FOCUS_BG@@;
    border: 1.5px solid @@ACCENT@@;
    border-radius: 5px;
    padding: 1px 5px;
    color: @@TEXT_PRIMARY@@;
}

QLineEdit#detailNameEdit {
    background-color: @@INPUT_FOCUS_BG@@;
    border: 1.5px solid @@ACCENT@@;
    border-radius: 6px;
    padding: 2px 5px;
    font-size: 16px;
    font-weight: 700;
    color: @@TEXT_PRIMARY@@;
}

QPlainTextEdit {
    background-color: @@INPUT_BG@@;
    border: 1px solid @@BORDER_INPUT@@;
    border-radius: 6px;
    padding: 6px 8px;
    color: @@TEXT_PRIMARY@@;
    selection-background-color: @@ACCENT@@;
    selection-color: #FFFFFF;
}

QPlainTextEdit#commandPreview {
    background-color: @@INPUT_BG@@;
    border: 1px solid @@BORDER_INPUT@@;
    border-radius: 6px;
    padding: 8px;
    color: @@TEXT_PRIMARY@@;
    font-family: "Cascadia Mono", "Consolas", "Courier New", monospace;
    font-size: 12px;
}

QListWidget#shortcutList, QListWidget#groupList {
    background-color: transparent;
    border: none;
    outline: none;
}

QListWidget#shortcutList::item, QListWidget#groupList::item {
    border: none;
    background: transparent;
}

QPushButton {
    background-color: @@BUTTON_BG@@;
    border: 1px solid @@BORDER_INPUT@@;
    border-radius: 6px;
    padding: 6px 13px;
    color: @@TEXT_SECTION@@;
    font-weight: 500;
}

QPushButton:hover {
    background-color: @@HOVER_BG@@;
    border-color: @@BORDER_HOVER@@;
}

QPushButton:pressed {
    background-color: @@PRESSED_BG@@;
}

QPushButton:disabled {
    background-color: @@DISABLED_BG@@;
    color: @@DISABLED_TEXT@@;
    border-color: @@BORDER_SUBTLE@@;
}

QPushButton#primaryButton {
    background-color: @@ACCENT@@;
    border: 1px solid @@ACCENT@@;
    color: #FFFFFF;
    font-weight: 700;
    padding: 8px 16px;
    font-size: 13px;
}

QPushButton#primaryButton:hover {
    background-color: @@ACCENT_HOVER@@;
    border-color: @@ACCENT_HOVER@@;
}

QPushButton#primaryButton:pressed {
    background-color: @@ACCENT_PRESSED@@;
}

QPushButton#primaryButton:disabled {
    background-color: @@ACCENT_DISABLED_BG@@;
    border-color: @@ACCENT_DISABLED_BG@@;
    color: @@ACCENT_DISABLED_TEXT@@;
}

QPushButton#accentOutlineButton {
    background-color: @@ACCENT_SOFT_BG@@;
    border: 1px solid @@ACCENT_SOFT_BORDER@@;
    color: @@ACCENT_SOFT_TEXT@@;
    font-weight: 600;
}

QPushButton#accentOutlineButton:hover {
    background-color: @@ACCENT_SOFT_HOVER_BG@@;
    border-color: @@ACCENT_SOFT_HOVER_BORDER@@;
}

QPushButton#compactButton {
    padding: 4px 10px;
    font-size: 12px;
}

QPushButton#dangerButton {
    background-color: @@DANGER_BG@@;
    border: 1px solid @@DANGER_BORDER@@;
    color: @@DANGER_TEXT@@;
    font-weight: 600;
}

QPushButton#dangerButton:hover {
    background-color: @@DANGER_HOVER_BG@@;
    border-color: @@DANGER_HOVER_BORDER@@;
}

QPushButton#dangerButton:disabled {
    background-color: @@DISABLED_BG@@;
    border-color: @@BORDER_SUBTLE@@;
    color: @@DISABLED_TEXT@@;
}

QPushButton#warningButton {
    background-color: #F59E0B;
    border: 1px solid #D97706;
    color: #FFFFFF;
    font-weight: 600;
    padding: 4px 12px;
}

QPushButton#warningButton:hover {
    background-color: #D97706;
}

QPushButton#linkButton {
    background: transparent;
    border: none;
    color: @@LINK_TEXT@@;
    padding: 2px 6px;
    font-weight: 500;
}

QPushButton#linkButton:hover {
    color: @@LINK_HOVER_TEXT@@;
    text-decoration: underline;
}

QStatusBar {
    background-color: @@CARD_BG@@;
    border-top: 1px solid @@BORDER_SUBTLE@@;
    color: @@TEXT_SECONDARY@@;
    font-size: 12px;
    min-height: 38px;
}

QStatusBar::item {
    border: none;
}

QFrame#footerDivider {
    background-color: @@BORDER_SUBTLE@@;
    min-width: 1px;
    max-width: 1px;
    min-height: 14px;
    max-height: 14px;
}

QPushButton#themeButton {
    background-color: @@FOOTER_BTN_BG@@;
    border: 1px solid @@BORDER_SUBTLE@@;
    border-radius: 6px;
    padding: 0px;
    min-width: 26px;
    max-width: 26px;
    min-height: 26px;
    max-height: 26px;
    outline: none;
}

QPushButton#themeButton:hover {
    background-color: @@HOVER_BG@@;
    border-color: @@BORDER_INPUT@@;
}

QPushButton#themeButton:pressed,
QPushButton#themeButton:checked {
    background-color: @@ACCENT_SOFT_BG@@;
    border-color: @@ACCENT_SOFT_BORDER@@;
}

QPushButton#langButton {
    background-color: @@FOOTER_BTN_BG@@;
    border: 1px solid @@BORDER_SUBTLE@@;
    border-radius: 6px;
    padding: 0px;
    min-height: 26px;
    max-height: 26px;
    outline: none;
}

QPushButton#langButton:hover {
    background-color: @@HOVER_BG@@;
    border-color: @@BORDER_INPUT@@;
}

QPushButton#langButton:pressed,
QPushButton#langButton:checked {
    background-color: @@ACCENT_SOFT_BG@@;
    border-color: @@ACCENT_SOFT_BORDER@@;
}

QLabel#langButtonText {
    color: @@LANG_BTN_TEXT@@;
    font-size: 12px;
    font-weight: 500;
    background: transparent;
}

QLabel#langButtonText[active="true"] {
    color: @@ACCENT_SOFT_TEXT@@;
    font-weight: 600;
}

QMenu {
    background-color: @@POPUP_BG@@;
    border: 1px solid @@BORDER_INPUT@@;
    padding: 5px;
    color: @@TEXT_PRIMARY@@;
}

QMenu::item {
    padding: 6px 14px;
    border-radius: 5px;
    margin: 1px 0px;
    font-size: 12px;
}

QMenu::item:selected {
    background-color: @@ACCENT_SOFT_BG@@;
    color: @@ACCENT_SOFT_TEXT@@;
}

QMenu::item:disabled {
    color: @@DISABLED_TEXT@@;
    background: transparent;
}

QMenu::separator {
    height: 1px;
    background: @@BORDER_SUBTLE@@;
    margin: 4px 8px;
}

QMenu#langMenu, QMenu#themeMenu {
    background-color: @@POPUP_BG@@;
    border: 1px solid @@BORDER_INPUT@@;
    border-radius: 10px;
    padding: 6px;
    color: @@TEXT_PRIMARY@@;
}

QMenu#langMenu::item, QMenu#themeMenu::item {
    padding: 6px 14px;
    border-radius: 6px;
    margin: 1px 0px;
    font-size: 12px;
}

QMenu#langMenu::item:selected, QMenu#themeMenu::item:selected {
    background-color: @@ACCENT_SOFT_BG@@;
    color: @@ACCENT_SOFT_TEXT@@;
}

QMenu#langMenu::icon, QMenu#themeMenu::icon {
    padding-left: 4px;
    padding-right: 4px;
}

QMenu#langMenu::separator, QMenu#themeMenu::separator {
    height: 1px;
    background: @@BORDER_SUBTLE@@;
    margin: 5px 6px;
}

QCheckBox {
    color: @@TEXT_SECONDARY@@;
    spacing: 7px;
    font-size: 12px;
}

QCheckBox::indicator {
    width: 15px;
    height: 15px;
    border-radius: 4px;
    border: 1.5px solid @@BORDER_INPUT@@;
    background-color: @@CHECKBOX_BG@@;
}

QCheckBox::indicator:hover {
    border-color: @@BORDER_HOVER@@;
    background-color: @@SUBTLE_SURFACE@@;
}

QCheckBox::indicator:checked {
    background-color: @@ACCENT@@;
    border-color: @@ACCENT@@;
    image: url(:/icons/check_white.svg);
}

QCheckBox::indicator:checked:hover {
    background-color: @@ACCENT_HOVER@@;
    border-color: @@ACCENT_HOVER@@;
}

QSplitter::handle {
    background-color: transparent;
    width: 8px;
}

QToolTip {
    background-color: @@POPUP_BG@@;
    color: @@TEXT_PRIMARY@@;
    border: 1px solid @@BORDER_INPUT@@;
    border-radius: 6px;
    padding: 5px 8px;
    font-size: 12px;
}

QScrollBar:vertical {
    background: transparent;
    width: 8px;
    margin: 2px 1px;
}

QScrollBar::handle:vertical {
    background: @@SCROLL_HANDLE@@;
    border-radius: 3px;
    min-height: 28px;
}

QScrollBar::handle:vertical:hover {
    background: @@SCROLL_HANDLE_HOVER@@;
}

QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: none;
    border: none;
    height: 0px;
}

QScrollBar:horizontal {
    background: transparent;
    height: 8px;
    margin: 1px 2px;
}

QScrollBar::handle:horizontal {
    background: @@SCROLL_HANDLE@@;
    border-radius: 3px;
    min-width: 28px;
}

QScrollBar::handle:horizontal:hover {
    background: @@SCROLL_HANDLE_HOVER@@;
}

QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: none;
    border: none;
    width: 0px;
}
)");

    auto rep = [&qss](const char *token, const char *lightVal, const char *darkVal, bool isDark) {
        qss.replace(QLatin1String(token), QLatin1String(isDark ? darkVal : lightVal));
    };

    rep("@@WINDOW_BG@@", "#F4F6F9", "#0B1120", dark);
    rep("@@CARD_BG@@", "#FFFFFF", "#151F32", dark);
    rep("@@SUBTLE_SURFACE@@", "#F8FAFC", "#1B263B", dark);
    rep("@@POPUP_BG@@", "#FFFFFF", "#1E293B", dark);
    rep("@@INPUT_BG@@", "#F8FAFC", "#1B263B", dark);
    rep("@@INPUT_FOCUS_BG@@", "#FFFFFF", "#0F172A", dark);
    rep("@@BUTTON_BG@@", "#FFFFFF", "#1E293B", dark);
    rep("@@FOOTER_BTN_BG@@", "#F8FAFC", "#1B263B", dark);
    rep("@@CHECKBOX_BG@@", "#FFFFFF", "#1B263B", dark);
    rep("@@HOVER_BG@@", "#F1F5F9", "#273549", dark);
    rep("@@PRESSED_BG@@", "#E2E8F0", "#334155", dark);
    rep("@@DISABLED_BG@@", "#F8FAFC", "#141D2E", dark);
    rep("@@DISABLED_TEXT@@", "#94A3B8", "#64748B", dark);

    rep("@@BORDER_SUBTLE@@", "#E2E8F0", "#263348", dark);
    rep("@@BORDER_INPUT@@", "#CBD5E1", "#334155", dark);
    rep("@@BORDER_HOVER@@", "#94A3B8", "#475569", dark);

    rep("@@TEXT_PRIMARY@@", "#0F172A", "#F1F5F9", dark);
    rep("@@TEXT_SECTION@@", "#1E293B", "#E2E8F0", dark);
    rep("@@TEXT_SECONDARY@@", "#475569", "#94A3B8", dark);
    rep("@@TEXT_MUTED@@", "#64748B", "#94A3B8", dark);
    rep("@@LANG_BTN_TEXT@@", "#334155", "#E2E8F0", dark);

    rep("@@ACCENT@@", "#2563EB", "#3B82F6", dark);
    rep("@@ACCENT_HOVER@@", "#1D4ED8", "#2563EB", dark);
    rep("@@ACCENT_PRESSED@@", "#1E40AF", "#1D4ED8", dark);
    rep("@@ACCENT_DISABLED_BG@@", "#93C5FD", "#1E3A5F", dark);
    rep("@@ACCENT_DISABLED_TEXT@@", "#EFF6FF", "#64748B", dark);

    rep("@@ACCENT_SOFT_BG@@", "#EFF6FF", "#172544", dark);
    rep("@@ACCENT_SOFT_BORDER@@", "#93C5FD", "#3B82F6", dark);
    rep("@@ACCENT_SOFT_TEXT@@", "#1D4ED8", "#93C5FD", dark);
    rep("@@ACCENT_SOFT_HOVER_BG@@", "#DBEAFE", "#1E335C", dark);
    rep("@@ACCENT_SOFT_HOVER_BORDER@@", "#60A5FA", "#60A5FA", dark);

    rep("@@BADGE_ACTIVE_BG@@", "#DCFCE7", "#133A27", dark);
    rep("@@BADGE_ACTIVE_TEXT@@", "#15803D", "#4ADE80", dark);
    rep("@@BADGE_DEFAULT_BG@@", "#F1F5F9", "#1E293B", dark);
    rep("@@BADGE_DEFAULT_TEXT@@", "#475569", "#94A3B8", dark);
    rep("@@BADGE_WARN_BG@@", "#FEF3C7", "#3B280C", dark);
    rep("@@BADGE_WARN_TEXT@@", "#B45309", "#FBBF24", dark);

    rep("@@WARN_BANNER_BG@@", "#FFFBEB", "#2E200B", dark);
    rep("@@WARN_BANNER_BORDER@@", "#F59E0B", "#B45309", dark);
    rep("@@WARN_BANNER_TEXT@@", "#92400E", "#FCD34D", dark);

    rep("@@DANGER_BG@@", "#FFFFFF", "#1E293B", dark);
    rep("@@DANGER_BORDER@@", "#FCA5A5", "#7F1D1D", dark);
    rep("@@DANGER_TEXT@@", "#B91C1C", "#FCA5A5", dark);
    rep("@@DANGER_HOVER_BG@@", "#FEF2F2", "#3B1519", dark);
    rep("@@DANGER_HOVER_BORDER@@", "#EF4444", "#EF4444", dark);

    rep("@@LINK_TEXT@@", "#2563EB", "#60A5FA", dark);
    rep("@@LINK_HOVER_TEXT@@", "#1D4ED8", "#93C5FD", dark);

    rep("@@VALID_OK_TEXT@@", "#15803D", "#4ADE80", dark);
    rep("@@VALID_WARN_TEXT@@", "#B45309", "#FBBF24", dark);
    rep("@@VALID_ERR_TEXT@@", "#B91C1C", "#F87171", dark);

    rep("@@SCROLL_HANDLE@@", "#CBD5E1", "#334155", dark);
    rep("@@SCROLL_HANDLE_HOVER@@", "#94A3B8", "#475569", dark);

    rep("@@ICON_CHEVRON_DOWN@@", ":/icons/chevron_down.svg", ":/icons/chevron_down_dark.svg", dark);
    rep("@@ICON_CHEVRON_DOWN_ACTIVE@@", ":/icons/chevron_down_active.svg", ":/icons/chevron_down_active_dark.svg", dark);

    return qss;
}
