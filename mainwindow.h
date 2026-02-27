#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QListWidget>
#include <QSplitter>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QString>
#include <QMessageBox>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QDialog>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>

#include "engine/EngineClient.h"
#include "core/AxisConfig.h"
#include "core/MotionData.h"
#include "core/ErrorInfo.h"
#include "core/SystemStateManager.h"
#include "ui/common/StatusBar.h"
#include "ui/common/SafetyControl.h"
#include "ui/common/LogErrorPanel.h"
#include "ui/common/AxisStatusPanel.h"
#include "ui/common/ThemeManager.h"
#include "ui/pages/AxisConfigPage.h"
#include "ui/pages/RangeLimitPage.h"
#include "ui/pages/InitializationPage.h"
#include "ui/pages/RecordingHubPage.h"
#include "ui/pages/MotionBuilderPage.h"
#include "ui/pages/OperationSettingsPage.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onPageSelected(int index);
    void onConnectionStateChanged(ConnectionState state);
    void onSystemStateChanged(SystemState state);
    void onMotorStateUpdated(int axisNumber, const MotorState &state);
    void onErrorReceived(const ErrorInfo &error);
    void onInitProgressUpdated(int axisNumber, int step, double progress);
    void onInitCompleted(int axisNumber);
    void onInitFailed(int axisNumber, const QString &reason);
    void onEmergencyStop();
    void onStopAll();
    void onDisableAllMotors();
    void onHome();
    void onPageAccessChanged();
    void onConfigurationChanged();
    void onRangeConfigured(int axisNumber);
    void onInitializationComplete();
    
    // Menu actions
    void onJog();
    void onJogCW();
    void onJogCCW();
    void onJogStop();
    void onLogView();
    void onLogClear();
    void onLogExport();
    void onLogSettings();
    void onSettingsGeneral();
    void onSettingsAxis();
    void onSettingsNetwork();
    void onSettingsAppearance();
    
    // File menu actions
    void onFileOpen();
    void onFileSave();
    void onFileSaveAs();

private:
    void setupUi();
    void setupConnections();
    void updateNavigation();
    void setupMenuBar();
    void saveProject(const QString &filePath);
    void loadProject(const QString &filePath);
    void autoLoadProject();
    void applyTheme(ThemeMode mode);
    void applyThemeToAllWidgets();

    // 엔진 & 데이터
    EngineClient *m_engine;
    AxisConfigModel m_axisModel;
    SessionManager m_sessionMgr;
    ErrorManager m_errorMgr;
    SystemStateManager *m_stateMgr;

    // UI 구조
    QWidget *m_centralWidget;
    StatusBarWidget *m_statusBar;
    SafetyControlWidget *m_safetyControl;
    LogErrorPanel *m_logPanel;
    QListWidget *m_navList;
    QStackedWidget *m_pageStack;
    AxisStatusPanel *m_axisStatusPanel;

    // 페이지들
    AxisConfigPage *m_axisConfigPage;
    RangeLimitPage *m_rangeLimitPage;
    InitializationPage *m_initPage;
    RecordingHubPage *m_recordingPage;
    MotionBuilderPage *m_motionBuilderPage;
    OperationSettingsPage *m_operationPage;
    
    // Menu bar
    QMenuBar *m_menuBar;
    QMenu *m_fileMenu;
    QMenu *m_jogMenu;
    QMenu *m_logMenu;
    QMenu *m_settingsMenu;
    
    // File management
    QString m_currentProjectPath;
    
    // Jog dialog
    QDialog *m_jogDialog;
    QComboBox *m_jogAxisCombo;
    QDoubleSpinBox *m_jogSpeedSpinBox;
    QPushButton *m_jogCWBtn;
    QPushButton *m_jogCCWBtn;
    int m_currentJogAxis;
};

#endif // MAINWINDOW_H
