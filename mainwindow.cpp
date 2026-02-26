#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QMessageBox>
#include <QTimer>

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
{
    try {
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

    // 상단 상태바
    m_statusBar = new StatusBarWidget(this);
    mainLayout->addWidget(m_statusBar);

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
    m_navList->setStyleSheet(
        "QListWidget { background: #252525; border: none; border-right: 1px solid #444; }"
        "QListWidget::item { padding: 8px 6px; color: #ccc; border-bottom: 1px solid #333; font-size: 11px; }"
        "QListWidget::item:selected { background: #1565C0; color: white; }"
        "QListWidget::item:hover { background: #333; }"
        "QListWidget::item:disabled { color: #555; }"
    );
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

    // 안전 제어 패널
    m_safetyControl = new SafetyControlWidget(this);

    midLayout->addWidget(leftSidebar);
    midLayout->addWidget(m_pageStack, 1);
    midLayout->addWidget(m_safetyControl);
    mainLayout->addLayout(midLayout, 1);

    // 하단 로그/에러 패널
    m_logPanel = new LogErrorPanel(this);
    mainLayout->addWidget(m_logPanel);

    // 전체 다크 테마
    setStyleSheet(
        "QMainWindow { background-color: #1e1e1e; }"
        "QLabel { color: #ccc; }"
        "QWidget { font-family: 'Segoe UI', 'Malgun Gothic', sans-serif; }"
    );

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
        });
    }
    if (m_recordingPage) {
        connect(m_recordingPage, &RecordingHubPage::motorStateChanged, this, [this](int axisNumber, const MotorState &state) {
            // 조그운전 시뮬레이션에서 발생한 상태 변경을 다른 컴포넌트에 전달
            if (m_axisStatusPanel) m_axisStatusPanel->updateMotorState(axisNumber, state);
            if (m_rangeLimitPage) m_rangeLimitPage->updateMotorState(axisNumber, state);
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
        });
    }
    if (m_initPage) {
        connect(m_initPage, &InitializationPage::initializationComplete, this, &MainWindow::onInitializationComplete);
    }
    if (m_operationPage) {
        connect(m_operationPage, &OperationSettingsPage::motorStateChanged, this, [this](int axisNumber, const MotorState &state) {
            // 운용설정에서 모션 재생 시 모터 상태 변경을 축 상태 패널에 전달
            if (m_axisStatusPanel) m_axisStatusPanel->updateMotorState(axisNumber, state);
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
