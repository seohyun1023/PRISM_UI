#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QString>
#include <QPalette>
#include <QApplication>
#include <QSettings>

enum class ThemeMode {
    Dark,
    Light
};

class ThemeManager {
public:
    static ThemeManager& instance();
    
    void setTheme(ThemeMode mode);
    ThemeMode currentTheme() const;
    
    // 스타일시트 메서드들
    QString getMainWindowStyle() const;
    QString getMenuBarStyle() const;
    QString getNavListStyle() const;
    QString getButtonStyle(const QString& type = "default") const;
    QString getTableStyle() const;
    QString getInputStyle() const;
    QString getGroupBoxStyle() const;
    QString getLabelStyle() const;
    QString getComboBoxStyle() const;
    QString getSpinBoxStyle() const;
    QString getTextEditStyle() const;
    QString getDialogStyle() const;
    QString getSidebarStyle() const;
    
    QPalette getPalette() const;
    
    // 설정 저장/로드
    void saveSettings();
    void loadSettings();

private:
    ThemeManager();
    ThemeMode m_currentTheme = ThemeMode::Dark;
    
    void initializeDarkTheme();
    void initializeLightTheme();
    
    // 다크 테마 스타일
    QString m_darkMainWindowStyle;
    QString m_darkMenuBarStyle;
    QString m_darkNavListStyle;
    QString m_darkButtonDefaultStyle;
    QString m_darkButtonPrimaryStyle;
    QString m_darkButtonDangerStyle;
    QString m_darkTableStyle;
    QString m_darkInputStyle;
    QString m_darkGroupBoxStyle;
    QString m_darkLabelStyle;
    QString m_darkComboBoxStyle;
    QString m_darkSpinBoxStyle;
    QString m_darkTextEditStyle;
    QString m_darkDialogStyle;
    QString m_darkSidebarStyle;
    
    // 라이트 테마 스타일
    QString m_lightMainWindowStyle;
    QString m_lightMenuBarStyle;
    QString m_lightNavListStyle;
    QString m_lightButtonDefaultStyle;
    QString m_lightButtonPrimaryStyle;
    QString m_lightButtonDangerStyle;
    QString m_lightTableStyle;
    QString m_lightInputStyle;
    QString m_lightGroupBoxStyle;
    QString m_lightLabelStyle;
    QString m_lightComboBoxStyle;
    QString m_lightSpinBoxStyle;
    QString m_lightTextEditStyle;
    QString m_lightDialogStyle;
    QString m_lightSidebarStyle;
    
    // 팔레트
    QPalette m_darkPalette;
    QPalette m_lightPalette;
};

#endif // THEMEMANAGER_H
