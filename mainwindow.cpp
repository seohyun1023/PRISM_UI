#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTimer>
#include <QDateTime>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QCoreApplication>
#include <QKeySequence>
#include <QGroupBox>
#include <QRadioButton>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_engine(new EngineClient(this))
    , m_stateMgr(new SystemStateManager(this))
    , m_centralWidget(nullptr)
    , m_statusBar(nullptr)
    , m_safetyControl(nullptr)
    , m_logPanel(nullptr)
    , m_navList(nullptr)
    , m_pageStack(nullptr)
    , m_axisStatusPanel(nullptr)
    , m_axisConfigPage(nullptr)
    , m_rangeLimitPage(nullptr)
    , m_initPage(nullptr)
    , m_recordingPage(nullptr)
    , m_motionBuilderPage(nullptr)
    , m_operationPage(nullptr)
    , m_menuBar(nullptr)
    , m_fileMenu(nullptr)
    , m_jogMenu(nullptr)
    , m_logMenu(nullptr)
    , m_settingsMenu(nullptr)
    , m_currentProjectPath("")
    , m_jogDialog(nullptr)
    , m_jogAxisCombo(nullptr)
    , m_jogSpeedSpinBox(nullptr)
    , m_jogCWBtn(nullptr)
    , m_jogCCWBtn(nullptr)
    , m_currentJogAxis(-1)
{
    try {
        // 메뉴바 설정 (UI 설정 전에)
        setupMenuBar();
        
        // UI 설정
        setupUi();
        
        // 연결 설정 (UI가 모두 생성된 후)
        setupConnections();

        // 초기 데이터 모델 설정
        if (m_axisConfigPage) m_axisConfigPage->setAxisModel(&m_axisModel);
        if (m_rangeLimitPage) m_rangeLimitPage->setAxisModel(&m_axisModel);
        if (m_initPage) m_initPage->setAxisModel(&m_axisModel);
        if (m_engine) m_engine->setAxisConfigModel(&m_axisModel);
        if (m_recordingPage) {
            m_recordingPage->setAxisModel(&m_axisModel);
            m_recordingPage->setSessionManager(&m_sessionMgr);
            // 슬레이브 축 체크를 위해 링크 위젯 설정
            if (m_axisConfigPage && m_axisConfigPage->linkWidget()) {
                m_recordingPage->setLinkWidget(m_axisConfigPage->linkWidget());
            }
        }
        if (m_motionBuilderPage) {
            m_motionBuilderPage->setAxisModel(&m_axisModel);
            m_motionBuilderPage->setSessionManager(&m_sessionMgr);
        }
        if (m_operationPage) {
            m_operationPage->setAxisModel(&m_axisModel);
            m_operationPage->setSessionManager(&m_sessionMgr);
        }
        if (m_axisStatusPanel) m_axisStatusPanel->setAxisModel(&m_axisModel);

        // 개발 모드 활성화 (전체 구성 확인용)
        if (m_stateMgr) {
            m_stateMgr->setDevelopmentMode(true);
        }

        // updateNavigation은 UI가 완전히 생성된 후에 호출
        if (m_navList && m_stateMgr) {
            updateNavigation();
        }

        // 자동 불러오기 (프로그램 시작 시)
        autoLoadProject();

        // 엔진 연결 시도 (지연 실행으로 안정성 향상)
        if (m_engine) {
            QTimer::singleShot(100, this, [this]() {
                if (m_engine) {
                    m_engine->connectToEngine();
                }
            });
        }

        setWindowTitle("PRISM MCS - Motor Control System");
        setMinimumSize(900, 500);
        resize(1400, 900);
    } catch (...) {
        QMessageBox::critical(nullptr, "초기화 오류", 
            "프로그램 초기화 중 오류가 발생했습니다.");
    }
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUi()
{
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);

    auto *mainLayout = new QVBoxLayout(m_centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 중간 영역: 네비게이션 + 페이지 + 안전 제어
    auto *midLayout = new QHBoxLayout();
    midLayout->setContentsMargins(0, 0, 0, 0);
    midLayout->setSpacing(0);

    // 왼쪽 사이드바 컨테이너 (네비게이션 + 축 상태)
    auto *leftSidebar = new QWidget(this);
    leftSidebar->setFixedWidth(180);
    auto *leftSidebarLayout = new QVBoxLayout(leftSidebar);
    leftSidebarLayout->setContentsMargins(0, 0, 0, 0);
    leftSidebarLayout->setSpacing(0);

    // 네비게이션 사이드바
    m_navList = new QListWidget(this);
    m_navList->addItem("1. 축 정보 입력");
    m_navList->addItem("2. 레인지 설정");
    m_navList->addItem("3. 초기화");
    m_navList->addItem("4. 녹화 허브");
    m_navList->addItem("5. 모션 생성기");
    m_navList->addItem("6. 운용 설정");
    if (m_navList) {
        connect(m_navList, &QListWidget::currentRowChanged, this, &MainWindow::onPageSelected);
    }

    // 축 상태 표기 패널
    m_axisStatusPanel = new AxisStatusPanel(this);
    m_axisStatusPanel->setAxisModel(&m_axisModel);
    m_axisStatusPanel->setMinimumHeight(200);
    m_axisStatusPanel->setMaximumHeight(400);

    leftSidebarLayout->addWidget(m_navList, 1);
    leftSidebarLayout->addWidget(m_axisStatusPanel, 0);

    // 페이지 스택
    m_pageStack = new QStackedWidget(this);

    // 페이지 생성 (안전하게)
    try {
        m_axisConfigPage = new AxisConfigPage(m_engine, this);
    } catch (...) {
        m_axisConfigPage = nullptr;
    }
    
    try {
        m_rangeLimitPage = new RangeLimitPage(m_engine, this);
    } catch (...) {
        m_rangeLimitPage = nullptr;
    }
    
    try {
        m_initPage = new InitializationPage(m_engine, this);
    } catch (...) {
        m_initPage = nullptr;
    }
    
    try {
        m_recordingPage = new RecordingHubPage(m_engine, this);
    } catch (...) {
        m_recordingPage = nullptr;
    }
    
    try {
        m_motionBuilderPage = new MotionBuilderPage(m_engine, this);
    } catch (...) {
        m_motionBuilderPage = nullptr;
    }
    
    try {
        m_operationPage = new OperationSettingsPage(m_engine, this);
    } catch (...) {
        m_operationPage = nullptr;
    }

    if (m_axisConfigPage) m_pageStack->addWidget(m_axisConfigPage);       // 0
    if (m_rangeLimitPage) m_pageStack->addWidget(m_rangeLimitPage);        // 1
    if (m_initPage) m_pageStack->addWidget(m_initPage);              // 2
    if (m_recordingPage) m_pageStack->addWidget(m_recordingPage);         // 3
    if (m_motionBuilderPage) m_pageStack->addWidget(m_motionBuilderPage);     // 4
    if (m_operationPage) m_pageStack->addWidget(m_operationPage);         // 5

    // 오른쪽 사이드바 컨테이너 (안전 제어만)
    auto *rightSidebar = new QWidget(this);
    rightSidebar->setFixedWidth(180);
    auto *rightSidebarLayout = new QVBoxLayout(rightSidebar);
    rightSidebarLayout->setContentsMargins(0, 0, 0, 0);
    rightSidebarLayout->setSpacing(0);

    // 안전 제어 패널
    m_safetyControl = new SafetyControlWidget(this);
    rightSidebarLayout->addWidget(m_safetyControl);

    midLayout->addWidget(leftSidebar);
    midLayout->addWidget(m_pageStack, 1);
    midLayout->addWidget(rightSidebar);
    mainLayout->addLayout(midLayout, 1);

    // 하단 로그/에러 패널
    m_logPanel = new LogErrorPanel(this);
    mainLayout->addWidget(m_logPanel);

    // 상태표시줄 (로그 아래)
    m_statusBar = new StatusBarWidget(this);
    mainLayout->addWidget(m_statusBar);

    // 테마 적용
    applyTheme(ThemeManager::instance().currentTheme());

    if (m_navList && m_navList->count() > 0) {
        m_navList->setCurrentRow(0);
    }
}

void MainWindow::setupConnections()
{
    // 엔진 이벤트
    if (m_engine) {
        connect(m_engine, &EngineClient::connectionStateChanged, this, &MainWindow::onConnectionStateChanged);
        connect(m_engine, &EngineClient::systemStateChanged, this, &MainWindow::onSystemStateChanged);
        connect(m_engine, &EngineClient::motorStateUpdated, this, &MainWindow::onMotorStateUpdated);
        connect(m_engine, &EngineClient::errorReceived, this, &MainWindow::onErrorReceived);
        connect(m_engine, &EngineClient::initProgressUpdated, this, &MainWindow::onInitProgressUpdated);
        connect(m_engine, &EngineClient::initCompleted, this, &MainWindow::onInitCompleted);
        connect(m_engine, &EngineClient::initFailed, this, &MainWindow::onInitFailed);
    }

    // 안전 제어
    if (m_safetyControl) {
        connect(m_safetyControl, &SafetyControlWidget::emergencyStopClicked, this, &MainWindow::onEmergencyStop);
        connect(m_safetyControl, &SafetyControlWidget::stopClicked, this, &MainWindow::onStopAll);
        connect(m_safetyControl, &SafetyControlWidget::disableAllMotorsClicked, this, &MainWindow::onDisableAllMotors);
        connect(m_safetyControl, &SafetyControlWidget::homeClicked, this, &MainWindow::onHome);
    }

    // 상태 관리
    if (m_stateMgr) {
        connect(m_stateMgr, &SystemStateManager::pageAccessChanged, this, &MainWindow::onPageAccessChanged);
        connect(m_stateMgr, &SystemStateManager::estopStateChanged, this, [this](bool active) {
            if (m_statusBar) m_statusBar->setEStopActive(active);
            if (m_safetyControl) m_safetyControl->setLocked(active);
        });
    }

    // 페이지 이벤트
    if (m_axisConfigPage) {
        connect(m_axisConfigPage, &AxisConfigPage::configurationChanged, this, &MainWindow::onConfigurationChanged);
    }
    if (m_rangeLimitPage) {
        connect(m_rangeLimitPage, &RangeLimitPage::rangeConfigured, this, &MainWindow::onRangeConfigured);
        connect(m_rangeLimitPage, &RangeLimitPage::motorStateChanged, this, [this](int axisNumber, const MotorState &state) {
            if (m_axisStatusPanel) m_axisStatusPanel->updateMotorState(axisNumber, state);
            // 레인지설정에서 모터 위치 변경을 녹화 허브에 전달 (P2P 현재위치 캡처 시 올바른 값 사용)
            if (m_recordingPage) m_recordingPage->updateMotorState(axisNumber, state);
            // EngineClient 내부 모터 상태 동기화 (초기화 시 현재 위치 반영)
            if (m_engine) m_engine->syncMotorPosition(axisNumber, state);
        });
    }
    if (m_recordingPage) {
        connect(m_recordingPage, &RecordingHubPage::motorStateChanged, this, [this](int axisNumber, const MotorState &state) {
            // 조그운전 시뮬레이션에서 발생한 상태 변경을 다른 컴포넌트에 전달
            if (m_axisStatusPanel) m_axisStatusPanel->updateMotorState(axisNumber, state);
            if (m_rangeLimitPage) m_rangeLimitPage->updateMotorState(axisNumber, state);
            // EngineClient 내부 모터 상태 동기화
            if (m_engine) m_engine->syncMotorPosition(axisNumber, state);
        });
        // 녹화 허브에서 세션 목록이 변경될 때 모션 생성기 페이지 갱신
        connect(m_recordingPage, &RecordingHubPage::sessionListChanged, this, [this]() {
            if (m_motionBuilderPage) {
                m_motionBuilderPage->updateSessionList();
            }
        });
    }
    if (m_motionBuilderPage) {
        connect(m_motionBuilderPage, &MotionBuilderPage::motorStateChanged, this, [this](int axisNumber, const MotorState &state) {
            // 모션 재생 시 모터 상태 변경을 축 상태 패널과 범위 제한 페이지에 전달
            if (m_axisStatusPanel) m_axisStatusPanel->updateMotorState(axisNumber, state);
            if (m_rangeLimitPage) m_rangeLimitPage->updateMotorState(axisNumber, state);
            // 모션 재생 시 위치 변경을 녹화 허브에 전달 (P2P 현재위치 캡처 시 올바른 값 사용)
            if (m_recordingPage) m_recordingPage->updateMotorState(axisNumber, state);
            // EngineClient 내부 모터 상태 동기화
            if (m_engine) m_engine->syncMotorPosition(axisNumber, state);
        });
    }
    if (m_initPage) {
        connect(m_initPage, &InitializationPage::initializationComplete, this, &MainWindow::onInitializationComplete);
    }
    if (m_operationPage) {
        connect(m_operationPage, &OperationSettingsPage::motorStateChanged, this, [this](int axisNumber, const MotorState &state) {
            // 운용설정에서 모션 재생 시 모터 상태 변경을 축 상태 패널에 전달
            if (m_axisStatusPanel) m_axisStatusPanel->updateMotorState(axisNumber, state);
            // 운용설정에서 모터 위치 변경을 레인지, 녹화 허브에 전달
            if (m_rangeLimitPage) m_rangeLimitPage->updateMotorState(axisNumber, state);
            if (m_recordingPage) m_recordingPage->updateMotorState(axisNumber, state);
            // EngineClient 내부 모터 상태 동기화
            if (m_engine) m_engine->syncMotorPosition(axisNumber, state);
        });
    }
    if (m_motionBuilderPage && m_operationPage) {
        // 모션 생성 시 운용설정 페이지에 알림 (모션 목록 갱신용)
        connect(m_motionBuilderPage, &MotionBuilderPage::motionCreated, this, [this](const QString &motionId) {
            Q_UNUSED(motionId);
            // 운용설정 페이지가 현재 표시 중이면 모션 목록이 자동으로 갱신됨
            // (onAddMotion에서 allMotions()를 호출하므로)
        });
    }

    // 로그 패널에서 페이지 자동 포커스
    if (m_logPanel && m_navList) {
        connect(m_logPanel, &LogErrorPanel::pageNavigationRequested, this, [this](const QString &pageName) {
            if (!m_navList) return;
            if (pageName == "AxisConfig") m_navList->setCurrentRow(PAGE_AXIS_CONFIG);
            else if (pageName == "RangeLimit") m_navList->setCurrentRow(PAGE_RANGE_LIMIT);
            else if (pageName == "Initialization") m_navList->setCurrentRow(PAGE_INITIALIZATION);
            else if (pageName == "RecordingHub") m_navList->setCurrentRow(PAGE_RECORDING_HUB);
            else if (pageName == "MotionBuilder") m_navList->setCurrentRow(PAGE_MOTION_BUILDER);
            else if (pageName == "OperationSettings") m_navList->setCurrentRow(PAGE_OPERATION_SETTINGS);
        });
    }
}

void MainWindow::onPageSelected(int index)
{
    if (index < 0 || index >= PAGE_COUNT) return;
    if (!m_stateMgr || !m_navList || !m_pageStack) return;

    if (!m_stateMgr->canAccessPage(index)) {
        QString reason;
        switch (index) {
        case PAGE_RANGE_LIMIT:
            reason = "축 정보 입력을 먼저 완료해주세요.";
            break;
        case PAGE_INITIALIZATION:
            reason = "축 정보와 레인지 설정을 먼저 완료해주세요.";
            break;
        case PAGE_RECORDING_HUB:
        case PAGE_MOTION_BUILDER:
            reason = "초기화를 먼저 완료해주세요.";
            break;
        default:
            reason = "이전 단계를 먼저 완료해주세요.";
        }
        if (m_stateMgr->isEStopActive()) {
            reason = "긴급 정지 상태입니다. 복구 후 접근 가능합니다.";
        }

        QMessageBox::warning(this, "접근 제한", reason);
        // 이전 페이지로 복귀
        m_navList->blockSignals(true);
        m_navList->setCurrentRow(m_pageStack->currentIndex());
        m_navList->blockSignals(false);
        return;
    }

    m_pageStack->setCurrentIndex(index);
    
    // 모션 생성기 페이지로 전환될 때 세션 목록 갱신
    if (index == PAGE_MOTION_BUILDER && m_motionBuilderPage) {
        m_motionBuilderPage->updateSessionList();
    }
    
    // 운용설정 페이지로 전환될 때 모션 프리뷰 갱신
    if (index == PAGE_OPERATION_SETTINGS && m_operationPage) {
        m_operationPage->updateMotionPreview();
    }
}

void MainWindow::onConnectionStateChanged(ConnectionState state)
{
    if (m_statusBar) m_statusBar->setConnectionState(state);
}

void MainWindow::onSystemStateChanged(SystemState state)
{
    if (m_statusBar) m_statusBar->setSystemState(state);
    if (m_stateMgr) m_stateMgr->setSystemState(state);
    if (m_operationPage) m_operationPage->onSystemStateChanged(state);
}

void MainWindow::onMotorStateUpdated(int axisNumber, const MotorState &state)
{
    if (m_rangeLimitPage) m_rangeLimitPage->updateMotorState(axisNumber, state);
    if (m_recordingPage) m_recordingPage->updateMotorState(axisNumber, state);
    if (m_axisStatusPanel) m_axisStatusPanel->updateMotorState(axisNumber, state);
}

void MainWindow::onErrorReceived(const ErrorInfo &error)
{
    m_errorMgr.addError(error);
    if (m_logPanel) m_logPanel->addError(error);
    if (m_statusBar) m_statusBar->setLatestError(error.description);
}

void MainWindow::onInitProgressUpdated(int axisNumber, int step, double progress)
{
    if (m_initPage) m_initPage->setInitProgress(axisNumber, step, progress);
}

void MainWindow::onInitCompleted(int axisNumber)
{
    if (m_initPage) m_initPage->setInitCompleted(axisNumber);
}

void MainWindow::onInitFailed(int axisNumber, const QString &reason)
{
    if (m_initPage) m_initPage->setInitFailed(axisNumber, reason);
}

void MainWindow::onEmergencyStop()
{
    if (m_engine) m_engine->emergencyStop();
    if (m_stateMgr) m_stateMgr->setEStopActive(true);

    LogEntry log;
    log.timestamp = QDateTime::currentDateTime();
    log.level = ErrorLevel::Critical;
    log.source = "UI";
    log.message = "긴급 정지(E-STOP) 실행";
    if (m_logPanel) m_logPanel->addLog(log);
}

void MainWindow::onStopAll()
{
    if (m_engine) {
        for (int i = 0; i < m_axisModel.count(); ++i) {
            m_engine->stop(m_axisModel.getAxis(i).axisNumber);
        }
    }

    LogEntry log;
    log.timestamp = QDateTime::currentDateTime();
    log.level = ErrorLevel::Warning;
    log.source = "UI";
    log.message = "전체 모터 정지 명령 전송";
    if (m_logPanel) m_logPanel->addLog(log);
}

void MainWindow::onDisableAllMotors()
{
    if (m_engine) {
        for (int i = 0; i < m_axisModel.count(); ++i) {
            m_engine->disableMotor(m_axisModel.getAxis(i).axisNumber);
        }
    }

    LogEntry log;
    log.timestamp = QDateTime::currentDateTime();
    log.level = ErrorLevel::Warning;
    log.source = "UI";
    log.message = "전체 모터 비활성화 명령 전송";
    if (m_logPanel) m_logPanel->addLog(log);
}

void MainWindow::onHome()
{
    if (m_engine) {
        for (int i = 0; i < m_axisModel.count(); ++i) {
            m_engine->homeReturn(m_axisModel.getAxis(i).axisNumber);
        }
    }

    LogEntry log;
    log.timestamp = QDateTime::currentDateTime();
    log.level = ErrorLevel::Info;
    log.source = "UI";
    log.message = "전체 모터 초기 위치(HOME) 복귀 명령 전송";
    if (m_logPanel) m_logPanel->addLog(log);
}

void MainWindow::onPageAccessChanged()
{
    updateNavigation();
}

void MainWindow::onConfigurationChanged()
{
    bool hasAxes = m_axisModel.count() > 0;
    if (m_stateMgr) m_stateMgr->setAxisConfigComplete(hasAxes);

    // 레인지, 초기화 페이지에 모델 갱신
    if (m_rangeLimitPage) m_rangeLimitPage->setAxisModel(&m_axisModel);
    if (m_initPage) m_initPage->setAxisModel(&m_axisModel);
    if (m_recordingPage) m_recordingPage->setAxisModel(&m_axisModel);
    if (m_motionBuilderPage) m_motionBuilderPage->setAxisModel(&m_axisModel);
    if (m_engine) m_engine->setAxisConfigModel(&m_axisModel);
    if (m_axisStatusPanel) m_axisStatusPanel->setAxisModel(&m_axisModel);
}

void MainWindow::onRangeConfigured(int axisNumber)
{
    if (!m_stateMgr) return;
    m_stateMgr->markAxisRangeConfigured(axisNumber);

    if (m_stateMgr->allAxesRangeConfigured(&m_axisModel)) {
        m_stateMgr->setRangeConfigComplete(true);
    }

    // 축정보입력 페이지에서 해당 축의 레인지 정보 업데이트
    if (m_axisConfigPage) {
        m_axisConfigPage->updateAxisRange(axisNumber);
        
        // 링크 설정 위젯에서도 해당 축의 레인지 정보 업데이트
        if (m_axisConfigPage->linkWidget()) {
            m_axisConfigPage->linkWidget()->updateAxisRange(axisNumber);
        }
    }

    // 녹화 허브에서 해당 축이 매핑된 채널의 레인지 업데이트
    if (m_recordingPage) {
        m_recordingPage->updateAxisRange(axisNumber);
    }
}

void MainWindow::onInitializationComplete()
{
    if (!m_stateMgr) return;
    m_stateMgr->setInitializationComplete(true);
    m_stateMgr->setSystemState(SystemState::Ready);
}

void MainWindow::updateNavigation()
{
    if (!m_navList || !m_stateMgr) return;
    
    for (int i = 0; i < PAGE_COUNT; ++i) {
        auto *item = m_navList->item(i);
        if (!item) continue;

        bool canAccess = m_stateMgr->canAccessPage(i);
        item->setFlags(canAccess ? (Qt::ItemIsEnabled | Qt::ItemIsSelectable) : Qt::NoItemFlags);

        // 시각적 표시 - 완료/미완료/잠금
        QString prefix;
        // 개발 모드가 아닐 때만 잠금 표시
        if (!m_stateMgr->isDevelopmentMode()) {
            if (m_stateMgr->isEStopActive() && i != PAGE_AXIS_CONFIG && i != PAGE_OPERATION_SETTINGS) {
                prefix = "🔒 ";
            } else if (!canAccess) {
                prefix = "🔒 ";
            }
        }

        QStringList pageNames = {"1. 축 정보 입력", "2. 레인지 설정", "3. 초기화",
                                  "4. 녹화 허브", "5. 모션 생성기", "6. 운용 설정"};
        if (i < pageNames.size()) {
            item->setText(prefix + pageNames[i]);
        }
    }
}

void MainWindow::setupMenuBar()
{
    m_menuBar = menuBar();

    // File Menu
    m_fileMenu = m_menuBar->addMenu("File");
    QAction *fileOpenAction = m_fileMenu->addAction("Open");
    QAction *fileSaveAction = m_fileMenu->addAction("Save");
    QAction *fileSaveAsAction = m_fileMenu->addAction("Save As");
    
    // 단축키 설정
    fileOpenAction->setShortcut(QKeySequence::Open);
    fileSaveAction->setShortcut(QKeySequence::Save);
    fileSaveAsAction->setShortcut(QKeySequence::SaveAs);
    
    connect(fileOpenAction, &QAction::triggered, this, &MainWindow::onFileOpen);
    connect(fileSaveAction, &QAction::triggered, this, &MainWindow::onFileSave);
    connect(fileSaveAsAction, &QAction::triggered, this, &MainWindow::onFileSaveAs);

    // Jog Menu
    m_jogMenu = m_menuBar->addMenu("Jog");
    QAction *jogAction = m_jogMenu->addAction("Jog");
    connect(jogAction, &QAction::triggered, this, &MainWindow::onJog);

    // Log Menu
    m_logMenu = m_menuBar->addMenu("Log");
    QAction *logViewAction = m_logMenu->addAction("View Logs");
    QAction *logClearAction = m_logMenu->addAction("Clear Logs");
    QAction *logExportAction = m_logMenu->addAction("Export Logs");
    m_logMenu->addSeparator();
    QAction *logSettingsAction = m_logMenu->addAction("Log Settings");
    
    connect(logViewAction, &QAction::triggered, this, &MainWindow::onLogView);
    connect(logClearAction, &QAction::triggered, this, &MainWindow::onLogClear);
    connect(logExportAction, &QAction::triggered, this, &MainWindow::onLogExport);
    connect(logSettingsAction, &QAction::triggered, this, &MainWindow::onLogSettings);

    // Settings Menu
    m_settingsMenu = m_menuBar->addMenu("Settings");
    QAction *settingsGeneralAction = m_settingsMenu->addAction("General Settings");
    QAction *settingsAxisAction = m_settingsMenu->addAction("Axis Settings");
    QAction *settingsNetworkAction = m_settingsMenu->addAction("Network Settings");
    QAction *settingsAppearanceAction = m_settingsMenu->addAction("Appearance Settings");
    
    connect(settingsGeneralAction, &QAction::triggered, this, &MainWindow::onSettingsGeneral);
    connect(settingsAxisAction, &QAction::triggered, this, &MainWindow::onSettingsAxis);
    connect(settingsNetworkAction, &QAction::triggered, this, &MainWindow::onSettingsNetwork);
    connect(settingsAppearanceAction, &QAction::triggered, this, &MainWindow::onSettingsAppearance);
}

void MainWindow::onJog()
{
    // Jog 다이얼로그가 없으면 생성
    if (!m_jogDialog) {
        m_jogDialog = new QDialog(this);
        m_jogDialog->setWindowTitle("조그운전");
        m_jogDialog->setModal(true);
        ThemeManager& theme = ThemeManager::instance();
        m_jogDialog->setStyleSheet(theme.getDialogStyle());
        
        auto *dialogLayout = new QVBoxLayout(m_jogDialog);
        dialogLayout->setSpacing(12);
        dialogLayout->setContentsMargins(16, 16, 16, 16);
        
        // 축 선택
        auto *axisLayout = new QHBoxLayout();
        axisLayout->addStretch();
        axisLayout->addWidget(new QLabel("축 선택:", m_jogDialog));
        m_jogAxisCombo = new QComboBox(m_jogDialog);
        m_jogAxisCombo->setMinimumWidth(200);
        axisLayout->addWidget(m_jogAxisCombo);
        axisLayout->addStretch();
        dialogLayout->addLayout(axisLayout);
        
        // 속도 입력
        auto *speedLayout = new QHBoxLayout();
        speedLayout->addStretch();
        speedLayout->addWidget(new QLabel("속도:", m_jogDialog));
        m_jogSpeedSpinBox = new QDoubleSpinBox(m_jogDialog);
        m_jogSpeedSpinBox->setRange(0.1, 100.0);
        m_jogSpeedSpinBox->setValue(10.0);
        m_jogSpeedSpinBox->setDecimals(1);
        m_jogSpeedSpinBox->setSuffix(" deg/s");
        m_jogSpeedSpinBox->setMinimumWidth(150);
        speedLayout->addWidget(m_jogSpeedSpinBox);
        speedLayout->addStretch();
        dialogLayout->addLayout(speedLayout);
        
        // CW/CCW 버튼
        auto *jogBtnLayout = new QHBoxLayout();
        jogBtnLayout->setSpacing(12);
        m_jogCCWBtn = new QPushButton("CCW", m_jogDialog);
        m_jogCCWBtn->setStyleSheet(theme.getButtonStyle("primary") + " padding: 12px 24px; font-size: 14px;");
        m_jogCCWBtn->setMinimumWidth(100);
        m_jogCCWBtn->setMinimumHeight(45);
        
        m_jogCWBtn = new QPushButton("CW", m_jogDialog);
        m_jogCWBtn->setStyleSheet(theme.getButtonStyle("primary") + " padding: 12px 24px; font-size: 14px;");
        m_jogCWBtn->setMinimumWidth(100);
        m_jogCWBtn->setMinimumHeight(45);
        
        // 버튼을 누르고 있을 때만 조그운전 (pressed/released 시그널 사용)
        connect(m_jogCWBtn, &QPushButton::pressed, this, &MainWindow::onJogCW);
        connect(m_jogCWBtn, &QPushButton::released, this, &MainWindow::onJogStop);
        connect(m_jogCCWBtn, &QPushButton::pressed, this, &MainWindow::onJogCCW);
        connect(m_jogCCWBtn, &QPushButton::released, this, &MainWindow::onJogStop);
        
        jogBtnLayout->addStretch();
        jogBtnLayout->addWidget(m_jogCCWBtn);
        jogBtnLayout->addWidget(m_jogCWBtn);
        jogBtnLayout->addStretch();
        dialogLayout->addLayout(jogBtnLayout);
        
        // 닫기 버튼
        auto *closeBtnLayout = new QHBoxLayout();
        closeBtnLayout->addStretch();
        auto *closeBtn = new QPushButton("닫기", m_jogDialog);
        closeBtn->setStyleSheet(theme.getButtonStyle());
        closeBtn->setMinimumWidth(100);
        connect(closeBtn, &QPushButton::clicked, m_jogDialog, &QDialog::accept);
        closeBtnLayout->addWidget(closeBtn);
        closeBtnLayout->addStretch();
        dialogLayout->addLayout(closeBtnLayout);
        
        // 다이얼로그가 닫힐 때 조그운전 정지
        connect(m_jogDialog, &QDialog::finished, this, [this](int) {
            if (m_currentJogAxis >= 0) {
                onJogStop();
            }
        });
    }
    
    // 축 목록 업데이트
    if (m_jogAxisCombo) {
        m_jogAxisCombo->clear();
        for (int i = 0; i < m_axisModel.count(); ++i) {
            const AxisConfig &axis = m_axisModel.getAxis(i);
            m_jogAxisCombo->addItem(QString("[%1] %2").arg(axis.axisNumber).arg(axis.axisName), axis.axisNumber);
        }
        
        // 축 목록이 비어있으면 경고
        if (m_jogAxisCombo->count() == 0) {
            QMessageBox::warning(this, "경고", "사용 가능한 축이 없습니다.");
            return;
        }
    }
    
    // 다이얼로그 표시
    m_jogDialog->exec();
}

void MainWindow::onJogCW()
{
    if (!m_engine || !m_jogAxisCombo) return;
    
    int axisIndex = m_jogAxisCombo->currentIndex();
    if (axisIndex < 0) return;
    
    int axisNumber = m_jogAxisCombo->currentData().toInt();
    double speed = m_jogSpeedSpinBox->value();
    
    m_currentJogAxis = axisNumber;
    m_engine->jogCW(axisNumber, speed);
}

void MainWindow::onJogCCW()
{
    if (!m_engine || !m_jogAxisCombo) return;
    
    int axisIndex = m_jogAxisCombo->currentIndex();
    if (axisIndex < 0) return;
    
    int axisNumber = m_jogAxisCombo->currentData().toInt();
    double speed = m_jogSpeedSpinBox->value();
    
    m_currentJogAxis = axisNumber;
    m_engine->jogCCW(axisNumber, speed);
}

void MainWindow::onJogStop()
{
    if (!m_engine || m_currentJogAxis < 0) return;
    
    m_engine->jogStop(m_currentJogAxis);
    m_currentJogAxis = -1;
}

void MainWindow::onLogView()
{
    // 로그 패널 표시/숨김 토글
    if (m_logPanel) {
        m_logPanel->setVisible(!m_logPanel->isVisible());
    }
}

void MainWindow::onLogClear()
{
    if (m_logPanel) {
        m_logPanel->clearAll();
        LogEntry log;
        log.timestamp = QDateTime::currentDateTime();
        log.level = ErrorLevel::Info;
        log.source = "Menu";
        log.message = "Logs cleared";
        m_logPanel->addLog(log);
    }
}

void MainWindow::onLogExport()
{
    // 파일 저장 다이얼로그
    QString defaultFileName = "logs_" + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "로그 내보내기",
        defaultFileName,
        "텍스트 파일 (*.txt);;CSV 파일 (*.csv);;모든 파일 (*.*)"
    );
    
    // 사용자가 취소한 경우
    if (filePath.isEmpty()) {
        return;
    }
    
    // 파일 확장자 확인 및 추가
    QFileInfo fileInfo(filePath);
    QString suffix = fileInfo.suffix().toLower();
    
    // 확장자가 없으면 기본값 설정
    if (suffix.isEmpty()) {
        // 필터에서 선택한 형식에 따라 확장자 추가
        // (QFileDialog는 선택한 필터에 따라 자동으로 확장자를 추가하지만, 확실하게 하기 위해)
        filePath += ".txt";
        suffix = "txt";
    }
    
    bool success = false;
    
    // 파일 형식에 따라 적절한 함수 호출
    if (suffix == "csv") {
        success = m_errorMgr.exportLogsToCSV(filePath);
    } else {
        // txt 또는 기타 형식은 텍스트 파일로
        success = m_errorMgr.exportLogsToFile(filePath);
    }
    
    // 결과 메시지 표시
    if (success) {
        QMessageBox::information(
            this,
            "내보내기 완료",
            QString("로그가 성공적으로 내보내기되었습니다.\n경로: %1").arg(filePath)
        );
        
        // 로그에 기록
        if (m_logPanel) {
            LogEntry log;
            log.timestamp = QDateTime::currentDateTime();
            log.level = ErrorLevel::Info;
            log.source = "Menu";
            log.message = QString("로그 내보내기 완료: %1").arg(filePath);
            m_logPanel->addLog(log);
        }
    } else {
        QMessageBox::warning(
            this,
            "내보내기 실패",
            QString("로그 내보내기에 실패했습니다.\n경로: %1").arg(filePath)
        );
    }
}

void MainWindow::onLogSettings()
{
    // TODO: 로그 설정 다이얼로그 구현
    if (m_logPanel) {
        LogEntry log;
        log.timestamp = QDateTime::currentDateTime();
        log.level = ErrorLevel::Info;
        log.source = "Menu";
        log.message = "Log Settings menu selected";
        m_logPanel->addLog(log);
    }
}

void MainWindow::onSettingsGeneral()
{
    // TODO: 일반 설정 다이얼로그 구현
    if (m_logPanel) {
        LogEntry log;
        log.timestamp = QDateTime::currentDateTime();
        log.level = ErrorLevel::Info;
        log.source = "Menu";
        log.message = "General Settings menu selected";
        m_logPanel->addLog(log);
    }
}

void MainWindow::onSettingsAxis()
{
    // 축 설정 페이지로 이동
    if (m_navList) {
        m_navList->setCurrentRow(PAGE_AXIS_CONFIG);
    }
}

void MainWindow::onSettingsNetwork()
{
    // TODO: 네트워크 설정 다이얼로그 구현
    if (m_logPanel) {
        LogEntry log;
        log.timestamp = QDateTime::currentDateTime();
        log.level = ErrorLevel::Info;
        log.source = "Menu";
        log.message = "Network Settings menu selected";
        m_logPanel->addLog(log);
    }
}

void MainWindow::onSettingsAppearance()
{
    QDialog *dialog = new QDialog(this);
    dialog->setWindowTitle("외관 설정");
    dialog->setModal(true);
    dialog->setMinimumSize(400, 200);
    
    // 다이얼로그 스타일 적용
    ThemeManager& theme = ThemeManager::instance();
    dialog->setStyleSheet(theme.getDialogStyle());
    
    auto *layout = new QVBoxLayout(dialog);
    layout->setSpacing(16);
    layout->setContentsMargins(20, 20, 20, 20);
    
    // 테마 선택
    auto *themeGroup = new QGroupBox("테마 선택", dialog);
    themeGroup->setStyleSheet(theme.getGroupBoxStyle());
    auto *themeLayout = new QVBoxLayout(themeGroup);
    themeLayout->setSpacing(12);
    themeLayout->setContentsMargins(12, 20, 12, 12);
    
    QRadioButton *darkRadio = new QRadioButton("다크 모드", themeGroup);
    QRadioButton *lightRadio = new QRadioButton("라이트 모드", themeGroup);
    
    darkRadio->setStyleSheet(theme.getLabelStyle());
    lightRadio->setStyleSheet(theme.getLabelStyle());
    
    ThemeMode currentTheme = theme.currentTheme();
    darkRadio->setChecked(currentTheme == ThemeMode::Dark);
    lightRadio->setChecked(currentTheme == ThemeMode::Light);
    
    themeLayout->addWidget(darkRadio);
    themeLayout->addWidget(lightRadio);
    layout->addWidget(themeGroup);
    
    layout->addStretch();
    
    // 버튼
    auto *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    QPushButton *applyBtn = new QPushButton("적용", dialog);
    applyBtn->setStyleSheet(theme.getButtonStyle("primary"));
    QPushButton *cancelBtn = new QPushButton("취소", dialog);
    cancelBtn->setStyleSheet(theme.getButtonStyle());
    
    buttonLayout->addWidget(applyBtn);
    buttonLayout->addWidget(cancelBtn);
    layout->addLayout(buttonLayout);
    
    connect(applyBtn, &QPushButton::clicked, [this, dialog, darkRadio]() {
        ThemeManager& theme = ThemeManager::instance();
        ThemeMode newTheme = darkRadio->isChecked() ? ThemeMode::Dark : ThemeMode::Light;
        theme.setTheme(newTheme);
        applyTheme(newTheme);
        
        if (m_logPanel) {
            LogEntry log;
            log.timestamp = QDateTime::currentDateTime();
            log.level = ErrorLevel::Info;
            log.source = "Settings";
            log.message = QString("테마가 %1로 변경되었습니다.").arg(newTheme == ThemeMode::Dark ? "다크 모드" : "라이트 모드");
            m_logPanel->addLog(log);
        }
        
        dialog->accept();
    });
    
    connect(cancelBtn, &QPushButton::clicked, dialog, &QDialog::reject);
    
    dialog->exec();
    delete dialog;
}

void MainWindow::onFileOpen()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "Open Project",
        "",
        "PRISM Project Files (*.prism);;All Files (*.*)"
    );
    
    if (!filePath.isEmpty()) {
        loadProject(filePath);
    }
}

void MainWindow::onFileSave()
{
    if (m_currentProjectPath.isEmpty()) {
        onFileSaveAs();
    } else {
        saveProject(m_currentProjectPath);
    }
}

void MainWindow::onFileSaveAs()
{
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "Save Project As",
        "",
        "PRISM Project Files (*.prism);;All Files (*.*)"
    );
    
    if (!filePath.isEmpty()) {
        // 확장자 추가
        if (!filePath.endsWith(".prism", Qt::CaseInsensitive)) {
            filePath += ".prism";
        }
        m_currentProjectPath = filePath;
        saveProject(filePath);
    }
}

void MainWindow::saveProject(const QString &filePath)
{
    QJsonObject project;
    project["version"] = "1.0";
    project["savedAt"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    
    // 축 설정 저장
    project["axisConfig"] = m_axisModel.toJson();
    
    // 세션 및 모션 데이터 저장
    project["sessionManager"] = m_sessionMgr.toJson();
    
    // 시스템 상태 저장
    if (m_stateMgr) {
        project["systemState"] = m_stateMgr->toJson();
    }
    
    // 에러 및 로그 저장
    project["errorManager"] = m_errorMgr.toJson();
    
    // JSON 파일로 저장
    QJsonDocument doc(project);
    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
        
        // 윈도우 제목 업데이트
        QString fileName = QFileInfo(filePath).fileName();
        setWindowTitle(QString("PRISM MCS - Motor Control System - %1").arg(fileName));
        
        if (m_logPanel) {
            LogEntry log;
            log.timestamp = QDateTime::currentDateTime();
            log.level = ErrorLevel::Info;
            log.source = "File";
            log.message = QString("Project saved: %1").arg(fileName);
            m_logPanel->addLog(log);
        }
    } else {
        QMessageBox::critical(this, "Save Error", 
            QString("Failed to save project:\n%1").arg(file.errorString()));
    }
}

void MainWindow::loadProject(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(this, "Load Error", 
            QString("Failed to open project file:\n%1").arg(file.errorString()));
        return;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(data, &error);
    
    if (error.error != QJsonParseError::NoError) {
        QMessageBox::critical(this, "Load Error", 
            QString("Failed to parse project file:\n%1").arg(error.errorString()));
        return;
    }
    
    QJsonObject project = doc.object();
    
    // 축 설정 불러오기
    if (project.contains("axisConfig")) {
        m_axisModel = AxisConfigModel::fromJson(project["axisConfig"].toObject());
        
        // 페이지에 모델 설정
        if (m_axisConfigPage) m_axisConfigPage->setAxisModel(&m_axisModel);
        if (m_rangeLimitPage) m_rangeLimitPage->setAxisModel(&m_axisModel);
        if (m_initPage) m_initPage->setAxisModel(&m_axisModel);
        if (m_recordingPage) m_recordingPage->setAxisModel(&m_axisModel);
        if (m_motionBuilderPage) m_motionBuilderPage->setAxisModel(&m_axisModel);
        if (m_operationPage) m_operationPage->setAxisModel(&m_axisModel);
        if (m_axisStatusPanel) m_axisStatusPanel->setAxisModel(&m_axisModel);
        if (m_engine) m_engine->setAxisConfigModel(&m_axisModel);
        
        onConfigurationChanged();
    }
    
    // 세션 및 모션 데이터 불러오기
    if (project.contains("sessionManager")) {
        m_sessionMgr.fromJson(project["sessionManager"].toObject());
        
        // 페이지에 세션 매니저 설정
        if (m_recordingPage) m_recordingPage->setSessionManager(&m_sessionMgr);
        if (m_motionBuilderPage) {
            m_motionBuilderPage->setSessionManager(&m_sessionMgr);
            m_motionBuilderPage->updateSessionList();
        }
        if (m_operationPage) {
            m_operationPage->setSessionManager(&m_sessionMgr);
            m_operationPage->updateMotionPreview();
        }
    }
    
    // 시스템 상태 불러오기
    if (project.contains("systemState") && m_stateMgr) {
        m_stateMgr->fromJson(project["systemState"].toObject());
        updateNavigation();
    }
    
    // 에러 및 로그 불러오기
    if (project.contains("errorManager")) {
        m_errorMgr.fromJson(project["errorManager"].toObject());
        
        // 로그 패널에 로그 추가
        if (m_logPanel) {
            for (const auto &log : m_errorMgr.logs()) {
                m_logPanel->addLog(log);
            }
            for (const auto &error : m_errorMgr.errors()) {
                m_logPanel->addError(error);
            }
        }
    }
    
    m_currentProjectPath = filePath;
    QString fileName = QFileInfo(filePath).fileName();
    setWindowTitle(QString("PRISM MCS - Motor Control System - %1").arg(fileName));
    
    if (m_logPanel) {
        LogEntry log;
        log.timestamp = QDateTime::currentDateTime();
        log.level = ErrorLevel::Info;
        log.source = "File";
        log.message = QString("Project loaded: %1").arg(fileName);
        m_logPanel->addLog(log);
    }
}

void MainWindow::autoLoadProject()
{
    // 기본 프로젝트 파일 경로 (프로그램 실행 디렉토리)
    QString defaultPath = QCoreApplication::applicationDirPath() + "/default.prism";
    QFileInfo fileInfo(defaultPath);
    
    if (fileInfo.exists()) {
        loadProject(defaultPath);
        m_currentProjectPath = defaultPath;
    }
}

void MainWindow::applyTheme(ThemeMode mode)
{
    ThemeManager& theme = ThemeManager::instance();
    
    // 메인 윈도우
    setStyleSheet(theme.getMainWindowStyle());
    
    // 메뉴바
    if (m_menuBar) {
        m_menuBar->setStyleSheet(theme.getMenuBarStyle());
    }
    
    // 네비게이션 리스트
    if (m_navList) {
        m_navList->setStyleSheet(theme.getNavListStyle());
    }
    
    // 사이드바 (오른쪽)
    QWidget* rightSidebar = nullptr;
    if (m_safetyControl && m_safetyControl->parentWidget()) {
        rightSidebar = qobject_cast<QWidget*>(m_safetyControl->parentWidget());
        if (rightSidebar) {
            rightSidebar->setStyleSheet(theme.getSidebarStyle());
        }
    }
    
    // QApplication 팔레트 적용
    QApplication::setPalette(theme.getPalette());
    
    // 모든 페이지와 위젯에 테마 적용
    applyThemeToAllWidgets();
}

void MainWindow::applyThemeToAllWidgets()
{
    ThemeManager& theme = ThemeManager::instance();
    
    // 조그 다이얼로그가 열려있으면 스타일 적용
    if (m_jogDialog) {
        m_jogDialog->setStyleSheet(theme.getDialogStyle());
    }
    
    // 각 페이지에 테마 적용 (페이지들이 자체적으로 테마를 적용하도록 할 수도 있음)
    // 현재는 기본 위젯들만 적용
}
