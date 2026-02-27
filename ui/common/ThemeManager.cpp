#include "ThemeManager.h"
#include <QColor>

ThemeManager& ThemeManager::instance()
{
    static ThemeManager instance;
    return instance;
}

ThemeManager::ThemeManager()
{
    initializeDarkTheme();
    initializeLightTheme();
    loadSettings();
}

void ThemeManager::initializeDarkTheme()
{
    // 다크 테마 팔레트
    m_darkPalette.setColor(QPalette::Window, QColor(30, 30, 30));
    m_darkPalette.setColor(QPalette::WindowText, QColor(204, 204, 204));
    m_darkPalette.setColor(QPalette::Base, QColor(37, 37, 37));
    m_darkPalette.setColor(QPalette::AlternateBase, QColor(45, 45, 45));
    m_darkPalette.setColor(QPalette::ToolTipBase, QColor(50, 50, 50));
    m_darkPalette.setColor(QPalette::ToolTipText, QColor(204, 204, 204));
    m_darkPalette.setColor(QPalette::Text, QColor(204, 204, 204));
    m_darkPalette.setColor(QPalette::Button, QColor(55, 55, 55));
    m_darkPalette.setColor(QPalette::ButtonText, QColor(204, 204, 204));
    m_darkPalette.setColor(QPalette::BrightText, Qt::red);
    m_darkPalette.setColor(QPalette::Link, QColor(33, 150, 243));
    m_darkPalette.setColor(QPalette::Highlight, QColor(21, 101, 192));
    m_darkPalette.setColor(QPalette::HighlightedText, Qt::white);
    m_darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(100, 100, 100));
    m_darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(100, 100, 100));
    
    // 다크 테마 스타일시트
    m_darkMainWindowStyle = 
        "QMainWindow { background-color: #1e1e1e; }"
        "QLabel { color: #ccc; }"
        "QWidget { font-family: 'Segoe UI', 'Malgun Gothic', sans-serif; }";
    
    m_darkMenuBarStyle = 
        "QMenuBar { background-color: #252525; color: #ccc; border-bottom: 1px solid #444; padding: 2px; }"
        "QMenuBar::item { background-color: transparent; padding: 4px 8px; }"
        "QMenuBar::item:selected { background-color: #1565C0; color: white; }"
        "QMenuBar::item:pressed { background-color: #0d47a1; }"
        "QMenu { background-color: #2d2d2d; color: #ccc; border: 1px solid #555; }"
        "QMenu::item { padding: 6px 30px 6px 20px; }"
        "QMenu::item:selected { background-color: #1565C0; color: white; }"
        "QMenu::separator { height: 1px; background-color: #444; margin: 4px 0px; }";
    
    m_darkNavListStyle = 
        "QListWidget { background: #252525; border: none; border-right: 1px solid #444; }"
        "QListWidget::item { padding: 8px 6px; color: #ccc; border-bottom: 1px solid #333; font-size: 11px; }"
        "QListWidget::item:selected { background: #1565C0; color: white; }"
        "QListWidget::item:hover { background: #333; }"
        "QListWidget::item:disabled { color: #555; }";
    
    m_darkButtonDefaultStyle = 
        "QPushButton { background: #444; color: #ccc; padding: 4px 12px; border-radius: 3px; }"
        "QPushButton:hover { background: #555; }"
        "QPushButton:pressed { background: #333; }"
        "QPushButton:disabled { background: #2a2a2a; color: #666; }";
    
    m_darkButtonPrimaryStyle = 
        "QPushButton { background: #1976D2; color: white; padding: 8px 16px; border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background: #2196F3; }"
        "QPushButton:pressed { background: #1565C0; }"
        "QPushButton:disabled { background: #2a2a2a; color: #666; }";
    
    m_darkButtonDangerStyle = 
        "QPushButton { background: #C62828; color: white; padding: 4px 12px; border-radius: 3px; font-weight: bold; }"
        "QPushButton:hover { background: #E53935; }"
        "QPushButton:pressed { background: #B71C1C; }"
        "QPushButton:disabled { background: #2a2a2a; color: #666; }";
    
    m_darkTableStyle = 
        "QTableWidget { background: #252525; color: #ccc; gridline-color: #333; border: 1px solid #444; font-size: 9pt; }"
        "QTableWidget::item { padding: 2px 4px; }"
        "QHeaderView::section { background: #333; color: #aaa; border: 1px solid #444; padding: 2px 4px; font-size: 9pt; font-weight: bold; }";
    
    m_darkInputStyle = 
        "QLineEdit { background: #333; color: #eee; border: 1px solid #555; padding: 3px; border-radius: 3px; }"
        "QLineEdit:focus { border: 1px solid #1565C0; }";
    
    m_darkGroupBoxStyle = 
        "QGroupBox { border: 1px solid #444; border-radius: 6px; margin-top: 8px; padding-top: 8px; color: #ccc; font-weight: bold; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; }";
    
    m_darkLabelStyle = "color: #ccc;";
    
    m_darkComboBoxStyle = 
        "QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }"
        "QComboBox:hover { border: 1px solid #777; }"
        "QComboBox::drop-down { border: none; }"
        "QComboBox QAbstractItemView { background: #2a2a2a; color: #eee; selection-background-color: #1565C0; }";
    
    m_darkSpinBoxStyle = 
        "QSpinBox, QDoubleSpinBox { background: #333; color: #ccc; border: 1px solid #555; padding: 4px; border-radius: 3px; }"
        "QSpinBox:focus, QDoubleSpinBox:focus { border: 1px solid #1565C0; }";
    
    m_darkTextEditStyle = 
        "QTextEdit { background: #1a1a1a; color: #aaa; border: 1px solid #444; font-family: monospace; font-size: 11px; }";
    
    m_darkDialogStyle = 
        "QDialog { background: #1e1e1e; }"
        "QLabel { color: #ccc; }"
        "QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }"
        "QComboBox:hover { border: 1px solid #777; }"
        "QComboBox QAbstractItemView { background: #2a2a2a; color: #eee; selection-background-color: #1565C0; }"
        "QDoubleSpinBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }"
        "QPushButton { padding: 8px 16px; border-radius: 4px; font-weight: bold; }";
    
    m_darkSidebarStyle = "background-color: #1e1e1e; border-left: 1px solid #444;";
}

void ThemeManager::initializeLightTheme()
{
    // 라이트 테마 팔레트
    m_lightPalette.setColor(QPalette::Window, QColor(255, 255, 255));
    m_lightPalette.setColor(QPalette::WindowText, QColor(33, 33, 33));
    m_lightPalette.setColor(QPalette::Base, QColor(255, 255, 255));
    m_lightPalette.setColor(QPalette::AlternateBase, QColor(245, 245, 245));
    m_lightPalette.setColor(QPalette::ToolTipBase, QColor(255, 255, 255));
    m_lightPalette.setColor(QPalette::ToolTipText, QColor(33, 33, 33));
    m_lightPalette.setColor(QPalette::Text, QColor(33, 33, 33));
    m_lightPalette.setColor(QPalette::Button, QColor(240, 240, 240));
    m_lightPalette.setColor(QPalette::ButtonText, QColor(33, 33, 33));
    m_lightPalette.setColor(QPalette::BrightText, Qt::red);
    m_lightPalette.setColor(QPalette::Link, QColor(33, 150, 243));
    m_lightPalette.setColor(QPalette::Highlight, QColor(21, 101, 192));
    m_lightPalette.setColor(QPalette::HighlightedText, Qt::white);
    m_lightPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(150, 150, 150));
    m_lightPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(150, 150, 150));
    
    // 라이트 테마 스타일시트
    m_lightMainWindowStyle = 
        "QMainWindow { background-color: #ffffff; }"
        "QLabel { color: #212121; }"
        "QWidget { font-family: 'Segoe UI', 'Malgun Gothic', sans-serif; }";
    
    m_lightMenuBarStyle = 
        "QMenuBar { background-color: #f5f5f5; color: #212121; border-bottom: 1px solid #e0e0e0; padding: 2px; }"
        "QMenuBar::item { background-color: transparent; padding: 4px 8px; }"
        "QMenuBar::item:selected { background-color: #1565C0; color: white; }"
        "QMenuBar::item:pressed { background-color: #0d47a1; }"
        "QMenu { background-color: #ffffff; color: #212121; border: 1px solid #e0e0e0; }"
        "QMenu::item { padding: 6px 30px 6px 20px; }"
        "QMenu::item:selected { background-color: #1565C0; color: white; }"
        "QMenu::separator { height: 1px; background-color: #e0e0e0; margin: 4px 0px; }";
    
    m_lightNavListStyle = 
        "QListWidget { background: #fafafa; border: none; border-right: 1px solid #e0e0e0; }"
        "QListWidget::item { padding: 8px 6px; color: #212121; border-bottom: 1px solid #e0e0e0; font-size: 11px; }"
        "QListWidget::item:selected { background: #1565C0; color: white; }"
        "QListWidget::item:hover { background: #e0e0e0; }"
        "QListWidget::item:disabled { color: #bdbdbd; }";
    
    m_lightButtonDefaultStyle = 
        "QPushButton { background: #e0e0e0; color: #212121; padding: 4px 12px; border-radius: 3px; }"
        "QPushButton:hover { background: #d0d0d0; }"
        "QPushButton:pressed { background: #bdbdbd; }"
        "QPushButton:disabled { background: #f5f5f5; color: #bdbdbd; }";
    
    m_lightButtonPrimaryStyle = 
        "QPushButton { background: #1976D2; color: white; padding: 8px 16px; border-radius: 4px; font-weight: bold; }"
        "QPushButton:hover { background: #2196F3; }"
        "QPushButton:pressed { background: #1565C0; }"
        "QPushButton:disabled { background: #e0e0e0; color: #bdbdbd; }";
    
    m_lightButtonDangerStyle = 
        "QPushButton { background: #C62828; color: white; padding: 4px 12px; border-radius: 3px; font-weight: bold; }"
        "QPushButton:hover { background: #E53935; }"
        "QPushButton:pressed { background: #B71C1C; }"
        "QPushButton:disabled { background: #e0e0e0; color: #bdbdbd; }";
    
    m_lightTableStyle = 
        "QTableWidget { background: #ffffff; color: #212121; gridline-color: #e0e0e0; border: 1px solid #e0e0e0; font-size: 9pt; }"
        "QTableWidget::item { padding: 2px 4px; }"
        "QHeaderView::section { background: #f5f5f5; color: #212121; border: 1px solid #e0e0e0; padding: 2px 4px; font-size: 9pt; font-weight: bold; }";
    
    m_lightInputStyle = 
        "QLineEdit { background: #ffffff; color: #212121; border: 1px solid #e0e0e0; padding: 3px; border-radius: 3px; }"
        "QLineEdit:focus { border: 1px solid #1565C0; }";
    
    m_lightGroupBoxStyle = 
        "QGroupBox { border: 1px solid #e0e0e0; border-radius: 6px; margin-top: 8px; padding-top: 8px; color: #212121; font-weight: bold; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; }";
    
    m_lightLabelStyle = "color: #212121;";
    
    m_lightComboBoxStyle = 
        "QComboBox { background: #ffffff; color: #212121; border: 1px solid #e0e0e0; padding: 4px; border-radius: 3px; }"
        "QComboBox:hover { border: 1px solid #1565C0; }"
        "QComboBox::drop-down { border: none; }"
        "QComboBox QAbstractItemView { background: #ffffff; color: #212121; selection-background-color: #1565C0; }";
    
    m_lightSpinBoxStyle = 
        "QSpinBox, QDoubleSpinBox { background: #ffffff; color: #212121; border: 1px solid #e0e0e0; padding: 4px; border-radius: 3px; }"
        "QSpinBox:focus, QDoubleSpinBox:focus { border: 1px solid #1565C0; }";
    
    m_lightTextEditStyle = 
        "QTextEdit { background: #ffffff; color: #212121; border: 1px solid #e0e0e0; font-family: monospace; font-size: 11px; }";
    
    m_lightDialogStyle = 
        "QDialog { background: #ffffff; }"
        "QLabel { color: #212121; }"
        "QComboBox { background: #ffffff; color: #212121; border: 1px solid #e0e0e0; padding: 4px; border-radius: 3px; }"
        "QComboBox:hover { border: 1px solid #1565C0; }"
        "QComboBox QAbstractItemView { background: #ffffff; color: #212121; selection-background-color: #1565C0; }"
        "QDoubleSpinBox { background: #ffffff; color: #212121; border: 1px solid #e0e0e0; padding: 4px; border-radius: 3px; }"
        "QPushButton { padding: 8px 16px; border-radius: 4px; font-weight: bold; }";
    
    m_lightSidebarStyle = "background-color: #fafafa; border-left: 1px solid #e0e0e0;";
}

void ThemeManager::setTheme(ThemeMode mode)
{
    m_currentTheme = mode;
    saveSettings();
    QApplication::setPalette(getPalette());
}

ThemeMode ThemeManager::currentTheme() const
{
    return m_currentTheme;
}

QString ThemeManager::getMainWindowStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkMainWindowStyle : m_lightMainWindowStyle;
}

QString ThemeManager::getMenuBarStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkMenuBarStyle : m_lightMenuBarStyle;
}

QString ThemeManager::getNavListStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkNavListStyle : m_lightNavListStyle;
}

QString ThemeManager::getButtonStyle(const QString& type) const
{
    if (m_currentTheme == ThemeMode::Dark) {
        if (type == "primary") return m_darkButtonPrimaryStyle;
        if (type == "danger") return m_darkButtonDangerStyle;
        return m_darkButtonDefaultStyle;
    } else {
        if (type == "primary") return m_lightButtonPrimaryStyle;
        if (type == "danger") return m_lightButtonDangerStyle;
        return m_lightButtonDefaultStyle;
    }
}

QString ThemeManager::getTableStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkTableStyle : m_lightTableStyle;
}

QString ThemeManager::getInputStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkInputStyle : m_lightInputStyle;
}

QString ThemeManager::getGroupBoxStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkGroupBoxStyle : m_lightGroupBoxStyle;
}

QString ThemeManager::getLabelStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkLabelStyle : m_lightLabelStyle;
}

QString ThemeManager::getComboBoxStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkComboBoxStyle : m_lightComboBoxStyle;
}

QString ThemeManager::getSpinBoxStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkSpinBoxStyle : m_lightSpinBoxStyle;
}

QString ThemeManager::getTextEditStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkTextEditStyle : m_lightTextEditStyle;
}

QString ThemeManager::getDialogStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkDialogStyle : m_lightDialogStyle;
}

QString ThemeManager::getSidebarStyle() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkSidebarStyle : m_lightSidebarStyle;
}

QPalette ThemeManager::getPalette() const
{
    return m_currentTheme == ThemeMode::Dark ? m_darkPalette : m_lightPalette;
}

void ThemeManager::saveSettings()
{
    QSettings settings;
    settings.setValue("theme/mode", m_currentTheme == ThemeMode::Dark ? "dark" : "light");
}

void ThemeManager::loadSettings()
{
    QSettings settings;
    QString themeMode = settings.value("theme/mode", "dark").toString();
    m_currentTheme = (themeMode == "light") ? ThemeMode::Light : ThemeMode::Dark;
}
