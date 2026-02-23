#include "RecordingHubPage.h"
#include "../widgets/XTouchExtenderWidget.h"
#include "../widgets/MotionPreviewWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QMessageBox>
#include <QSplitter>
#include <QScrollArea>
#include <QMenu>
#include <QAction>
#include <QCursor>

RecordingHubPage::RecordingHubPage(EngineClient *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
    , m_updateTimer(new QTimer(this))
{
    setupUi();
    connect(m_updateTimer, &QTimer::timeout, this, &RecordingHubPage::onUpdateTimer);
    m_updateTimer->setInterval(100);
}

void RecordingHubPage::setAxisModel(AxisConfigModel *model)
{
    m_axisModel = model;
    // P2P 축 콤보 갱신
    m_p2pAxisCombo->clear();
    if (model) {
        for (int i = 0; i < model->count(); ++i) {
            const auto &axis = model->getAxis(i);
            m_p2pAxisCombo->addItem(QString("[%1] %2").arg(axis.axisNumber).arg(axis.axisName), axis.axisNumber);
        }
    }
}

void RecordingHubPage::setSessionManager(SessionManager *sessionMgr)
{
    m_sessionMgr = sessionMgr;
    refreshSessionList();
}

void RecordingHubPage::updateMotorState(int axisNumber, const MotorState &state)
{
    m_motorStates[axisNumber] = state;

    // 장치 → UI 양방향 동기화: 해당 축이 매핑된 채널의 모터 위치를 직접 갱신
    if (m_xtouchWidget) {
        for (int ch = 0; ch < XTouchExtenderWidget::NUM_CHANNELS; ++ch) {
            const auto &chState = m_xtouchWidget->channelState(ch);
            if (chState.mappedAxis == axisNumber) {
                // 모터 위치를 직접 전달 (0~127 변환 불필요)
                m_xtouchWidget->setCurrentPosition(ch, state.currentPosition);
            }
        }
    }
}

void RecordingHubPage::setupUi()
{
    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(12);

    // 좌측: 세션 관리 + E-Stop (좁은 패널)
    auto *leftPanel = new QWidget(this);
    leftPanel->setMaximumWidth(220);
    leftPanel->setMinimumWidth(180);
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(6);

    // E-Stop 상시 노출
    m_estopButton = new QPushButton("E-STOP", this);
    m_estopButton->setFixedHeight(44);
    m_estopButton->setStyleSheet(
        "QPushButton { background-color: #D32F2F; color: white; font-size: 14px; font-weight: bold; border: 3px solid #B71C1C; border-radius: 6px; }"
        "QPushButton:hover { background-color: #F44336; }"
        "QPushButton:pressed { background-color: #B71C1C; }"
    );
    connect(m_estopButton, &QPushButton::clicked, this, [this]() {
        if (m_engine) m_engine->emergencyStop();
    });

    // 세션 관리 영역 재구성
    auto *sessionGroup = new QGroupBox("세션 관리", this);
    sessionGroup->setStyleSheet(
        "QGroupBox { color: #ccc; border: 1px solid #555; border-radius: 4px; margin-top: 8px; padding-top: 16px; }"
        "QGroupBox::title { subcontrol-origin: margin; padding: 0 6px; }"
    );
    auto *sessionLayout = new QVBoxLayout(sessionGroup);
    sessionLayout->setContentsMargins(6, 14, 6, 6);
    sessionLayout->setSpacing(4);

    auto *nameLayout = new QHBoxLayout();
    nameLayout->setSpacing(4);
    m_sessionNameEdit = new QLineEdit(this);
    m_sessionNameEdit->setPlaceholderText("세션 이름");
    m_sessionNameEdit->setStyleSheet("QLineEdit { background: #333; color: #eee; border: 1px solid #555; padding: 3px; border-radius: 3px; font-size: 11px; }");
    m_modeCombo = new QComboBox(this);
    m_modeCombo->addItem("P2P", static_cast<int>(RecordingMode::P2P));
    m_modeCombo->addItem("MIDI", static_cast<int>(RecordingMode::MIDI));
    m_modeCombo->setStyleSheet("QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 3px; font-size: 11px; }");
    nameLayout->addWidget(m_sessionNameEdit, 1);
    nameLayout->addWidget(m_modeCombo);
    sessionLayout->addLayout(nameLayout);

    auto *sessionBtnLayout = new QHBoxLayout();
    sessionBtnLayout->setSpacing(4);
    m_createSessionBtn = new QPushButton("생성", this);
    m_createSessionBtn->setStyleSheet("QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 4px; border-radius: 3px; font-size: 11px; } QPushButton:hover { background: #43A047; }");
    connect(m_createSessionBtn, &QPushButton::clicked, this, &RecordingHubPage::onCreateSession);
    m_deleteSessionBtn = new QPushButton("삭제", this);
    m_deleteSessionBtn->setStyleSheet("QPushButton { background: #C62828; color: white; font-weight: bold; padding: 4px; border-radius: 3px; font-size: 11px; } QPushButton:hover { background: #E53935; }");
    connect(m_deleteSessionBtn, &QPushButton::clicked, this, &RecordingHubPage::onDeleteSession);
    sessionBtnLayout->addWidget(m_createSessionBtn);
    sessionBtnLayout->addWidget(m_deleteSessionBtn);
    sessionLayout->addLayout(sessionBtnLayout);

    m_sessionList = new QListWidget(this);
    m_sessionList->setStyleSheet(
        "QListWidget { background: #252525; color: #ccc; border: 1px solid #444; font-size: 11px; }"
        "QListWidget::item { padding: 4px; border-bottom: 1px solid #333; }"
        "QListWidget::item:selected { background: #1565C0; }"
    );
    connect(m_sessionList, &QListWidget::currentRowChanged, this, [this](int) { onSessionSelected(); });
    sessionLayout->addWidget(m_sessionList);

    leftLayout->addWidget(sessionGroup);

    // 녹화 컨트롤
    auto *recordGroup = new QGroupBox("녹화 컨트롤", this);
    recordGroup->setStyleSheet(sessionGroup->styleSheet());
    auto *recordLayout = new QVBoxLayout(recordGroup);
    recordLayout->setContentsMargins(6, 14, 6, 6);
    recordLayout->setSpacing(4);

    m_recordStatusLabel = new QLabel("대기 중", this);
    m_recordStatusLabel->setStyleSheet("color: #aaa; font-size: 12px; font-weight: bold; padding: 2px;");
    m_recordTimerLabel = new QLabel("00:00.0", this);
    m_recordTimerLabel->setStyleSheet("color: #666; font-size: 16px; font-family: monospace; padding: 2px;");
    recordLayout->addWidget(m_recordStatusLabel);
    recordLayout->addWidget(m_recordTimerLabel);

    auto *recBtnLayout = new QHBoxLayout();
    recBtnLayout->setSpacing(4);
    m_startRecordBtn = new QPushButton("녹화 시작", this);
    m_startRecordBtn->setStyleSheet(
        "QPushButton { background: #D32F2F; color: white; font-weight: bold; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background: #E53935; }"
    );
    connect(m_startRecordBtn, &QPushButton::clicked, this, &RecordingHubPage::onStartRecording);

    m_stopRecordBtn = new QPushButton("녹화 정지", this);
    m_stopRecordBtn->setEnabled(false);
    m_stopRecordBtn->setStyleSheet(
        "QPushButton { background: #455A64; color: white; font-weight: bold; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background: #607D8B; }"
        "QPushButton:disabled { background: #333; color: #666; }"
    );
    connect(m_stopRecordBtn, &QPushButton::clicked, this, &RecordingHubPage::onStopRecording);

    recBtnLayout->addWidget(m_startRecordBtn);
    recBtnLayout->addWidget(m_stopRecordBtn);
    recordLayout->addLayout(recBtnLayout);

    leftLayout->addWidget(recordGroup);
    leftLayout->addWidget(m_estopButton);

    // 우측: 모션 프리뷰 + 모드별 탭 + 모니터링
    auto *rightPanel = new QWidget(this);
    auto *rightLayout = new QVBoxLayout(rightPanel);

    // ── 모션 프리뷰 (실시간 녹화 그래프) ──
    m_motionPreview = new MotionPreviewWidget(this);
    m_motionPreview->setStyleSheet("border: 1px solid #444; border-radius: 4px;");
    rightLayout->addWidget(m_motionPreview);

    m_modeTab = new QTabWidget(this);
    m_modeTab->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #444; background: #252525; }"
        "QTabBar::tab { background: #333; color: #aaa; padding: 6px 16px; border: none; }"
        "QTabBar::tab:selected { background: #252525; color: white; }"
    );

    auto *midiWidget = new QWidget(this);
    auto *midiLayout = new QVBoxLayout(midiWidget);
    midiLayout->setContentsMargins(6, 6, 6, 6);
    midiLayout->setSpacing(6);

    // ── MIDI 장치 연결 바 ──
    auto *midiTopBar = new QHBoxLayout();
    m_midiStatusLabel = new QLabel("MIDI 장비: 미연결", this);
    m_midiStatusLabel->setStyleSheet("color: #FF9800; font-weight: bold; padding: 4px;");
    midiTopBar->addWidget(m_midiStatusLabel);
    midiTopBar->addStretch();

    m_midiDeviceCombo = new QComboBox(this);
    m_midiDeviceCombo->addItem("X-Touch Extender");
    m_midiDeviceCombo->addItem("X-Touch Compact");
    m_midiDeviceCombo->setStyleSheet("QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; min-width: 140px; }");
    midiTopBar->addWidget(m_midiDeviceCombo);

    m_midiRefreshBtn = new QPushButton("새로고침", this);
    m_midiRefreshBtn->setStyleSheet("QPushButton { background: #455A64; color: white; padding: 4px 10px; border-radius: 3px; } QPushButton:hover { background: #607D8B; }");
    midiTopBar->addWidget(m_midiRefreshBtn);

    m_midiConnectBtn = new QPushButton("연결", this);
    m_midiConnectBtn->setStyleSheet("QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 4px 14px; border-radius: 3px; } QPushButton:hover { background: #43A047; }");
    connect(m_midiConnectBtn, &QPushButton::clicked, this, [this]() {
        m_midiStatusLabel->setText("MIDI 장비: " + m_midiDeviceCombo->currentText() + " (연결됨)");
        m_midiStatusLabel->setStyleSheet("color: #4CAF50; font-weight: bold; padding: 4px;");
        // 연결 시 페이더/노브 초기값 설정
        for (int i = 0; i < 8; ++i) {
            m_xtouchWidget->setFaderValue(i, 0);
            m_xtouchWidget->setKnobValue(i, 64);
        }
    });
    midiTopBar->addWidget(m_midiConnectBtn);
    midiLayout->addLayout(midiTopBar);

    // ── X-Touch Extender 시각화 위젯 ──
    m_xtouchWidget = new XTouchExtenderWidget(this);
    m_xtouchWidget->setMinimumHeight(320);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidget(m_xtouchWidget);
    scrollArea->setWidgetResizable(true);
    scrollArea->setStyleSheet("QScrollArea { border: 1px solid #444; background: #1a1a1a; }");
    midiLayout->addWidget(scrollArea, 1);

    // 기존 모니터 테이블은 숨김 처리 (하위 호환)
    m_midiMonitorTable = new QTableWidget(this);
    m_midiMonitorTable->setVisible(false);
    m_midiMappingTable = nullptr;  // 매핑 테이블 제거됨

    // LCD 스크리블 스트립 클릭 시 축 선택 메뉴 팝업
    connect(m_xtouchWidget, &XTouchExtenderWidget::scribbleClicked, this, [this](int ch) {
        if (!m_axisModel || m_axisModel->count() == 0) return;

        QMenu axisMenu(this);
        axisMenu.setStyleSheet(
            "QMenu { background: #2a2a2a; color: #eee; border: 1px solid #555; }"
            "QMenu::item { padding: 6px 20px; }"
            "QMenu::item:selected { background: #1565C0; }"
        );

        // "매핑 해제" 옵션
        QAction *clearAction = axisMenu.addAction("매핑 해제");
        axisMenu.addSeparator();

        // 축 목록
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            QAction *action = axisMenu.addAction(
                QString("[%1] %2").arg(axis.axisNumber).arg(axis.axisName));
            action->setData(i);
        }

        QAction *selected = axisMenu.exec(QCursor::pos());
        if (!selected) return;

        if (selected == clearAction) {
            // 매핑 해제
            m_xtouchWidget->setChannelName(ch, QString("CH %1").arg(ch + 1));
            m_xtouchWidget->setMappedAxis(ch, -1);
            m_xtouchWidget->setCurrentPosition(ch, 0.0);
            m_xtouchWidget->setAxisRange(ch, -90.0, 90.0);
        } else {
            // 축 선택
            int axisIdx = selected->data().toInt();
            const auto &axis = m_axisModel->getAxis(axisIdx);
            m_xtouchWidget->setChannelName(ch, axis.axisName);
            m_xtouchWidget->setMappedAxis(ch, axis.axisNumber);
            // 모터 레인지 설정
            m_xtouchWidget->setAxisRange(ch, axis.limitMin, axis.limitMax);
            // 현재 위치가 있으면 즉시 반영
            if (m_motorStates.contains(axis.axisNumber)) {
                m_xtouchWidget->setCurrentPosition(ch, m_motorStates[axis.axisNumber].currentPosition);
            }
        }
    });

    // SEL 버튼 토글 시: 활성화되면 현재 모터 위치를 페이더에 동기화
    connect(m_xtouchWidget, &XTouchExtenderWidget::selectToggled, this, [this](int ch, bool on) {
        const auto &chState = m_xtouchWidget->channelState(ch);
        if (on && chState.mappedAxis >= 0 && m_motorStates.contains(chState.mappedAxis)) {
            // 현재 모터 위치를 페이더(currentPosition)에 직접 동기화
            m_xtouchWidget->setCurrentPosition(ch, m_motorStates[chState.mappedAxis].currentPosition);
        }
    });

    // 페이더 드래그 시: 모터 위치가 직접 전달됨 → 엔진에 이동 명령
    connect(m_xtouchWidget, &XTouchExtenderWidget::faderPositionChanged, this, [this](int ch, double position) {
        const auto &chState = m_xtouchWidget->channelState(ch);
        if (chState.mappedAxis < 0 || !m_engine) return;

        double velocity = 30.0; // 기본 이동 속도
        m_engine->moveAbsolute(chState.mappedAxis, position, velocity);
    });

    setupMidiTab();

    auto *p2pWidget = new QWidget(this);
    auto *p2pLayout = new QVBoxLayout(p2pWidget);

    auto *p2pTopLayout = new QHBoxLayout();
    auto *axisLabel = new QLabel("축:", this);
    axisLabel->setStyleSheet("color: #ccc;");
    m_p2pAxisCombo = new QComboBox(this);
    m_p2pAxisCombo->setStyleSheet("QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; }");
    connect(m_p2pAxisCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { refreshP2PTable(); });
    p2pTopLayout->addWidget(axisLabel);
    p2pTopLayout->addWidget(m_p2pAxisCombo, 1);
    p2pLayout->addLayout(p2pTopLayout);

    m_p2pPointTable = new QTableWidget(this);
    m_p2pPointTable->setColumnCount(2);
    m_p2pPointTable->setHorizontalHeaderLabels({"시간 (초)", "위치"});
    m_p2pPointTable->horizontalHeader()->setStretchLastSection(true);
    m_p2pPointTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_p2pPointTable->setStyleSheet(
        "QTableWidget { background: #1e1e1e; color: #ccc; gridline-color: #333; border: none; }"
        "QHeaderView::section { background: #333; color: #aaa; border: 1px solid #444; padding: 4px; }"
    );
    p2pLayout->addWidget(m_p2pPointTable);

    auto *p2pInputLayout = new QHBoxLayout();
    QString spinStyle = "QDoubleSpinBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }";
    m_p2pTimeSpin = new QDoubleSpinBox(this);
    m_p2pTimeSpin->setRange(0, 99999);
    m_p2pTimeSpin->setDecimals(2);
    m_p2pTimeSpin->setSuffix(" s");
    m_p2pTimeSpin->setStyleSheet(spinStyle);

    m_p2pPosSpin = new QDoubleSpinBox(this);
    m_p2pPosSpin->setRange(-999999, 999999);
    m_p2pPosSpin->setDecimals(3);
    m_p2pPosSpin->setStyleSheet(spinStyle);

    m_addPointBtn = new QPushButton("+", this);
    m_addPointBtn->setFixedWidth(36);
    m_addPointBtn->setStyleSheet("QPushButton { background: #388E3C; color: white; font-weight: bold; border-radius: 3px; } QPushButton:hover { background: #43A047; }");
    connect(m_addPointBtn, &QPushButton::clicked, this, &RecordingHubPage::onAddP2PPoint);

    m_removePointBtn = new QPushButton("-", this);
    m_removePointBtn->setFixedWidth(36);
    m_removePointBtn->setStyleSheet("QPushButton { background: #C62828; color: white; font-weight: bold; border-radius: 3px; } QPushButton:hover { background: #E53935; }");
    connect(m_removePointBtn, &QPushButton::clicked, this, &RecordingHubPage::onRemoveP2PPoint);

    m_captureCurrentBtn = new QPushButton("현재위치", this);
    m_captureCurrentBtn->setStyleSheet("QPushButton { background: #7B1FA2; color: white; padding: 4px 8px; border-radius: 3px; } QPushButton:hover { background: #9C27B0; }");
    connect(m_captureCurrentBtn, &QPushButton::clicked, this, [this]() {
        int axisNum = m_p2pAxisCombo->currentData().toInt();
        if (m_motorStates.contains(axisNum)) {
            m_p2pPosSpin->setValue(m_motorStates[axisNum].currentPosition);
        }
    });

    p2pInputLayout->addWidget(new QLabel("시간:", this));
    p2pInputLayout->addWidget(m_p2pTimeSpin);
    p2pInputLayout->addWidget(new QLabel("위치:", this));
    p2pInputLayout->addWidget(m_p2pPosSpin);
    p2pInputLayout->addWidget(m_captureCurrentBtn);
    p2pInputLayout->addWidget(m_addPointBtn);
    p2pInputLayout->addWidget(m_removePointBtn);
    p2pLayout->addLayout(p2pInputLayout);

    m_modeTab->addTab(p2pWidget, "P2P 녹화");
    m_modeTab->addTab(midiWidget, "MIDI 녹화");
    rightLayout->addWidget(m_modeTab, 1);

    // 모터 상태 테이블 (숨김 - 하위 호환)
    m_motorStatusTable = new QTableWidget(this);
    m_motorStatusTable->setVisible(false);

    mainLayout->addWidget(leftPanel, 0);
    mainLayout->addWidget(rightPanel, 1);

    setStyleSheet("background-color: #1e1e1e;");
}

void RecordingHubPage::setupMidiTab() { }
void RecordingHubPage::setupP2PTab() { }

void RecordingHubPage::setupSessionPanel() { }

void RecordingHubPage::refreshSessionList()
{
    m_sessionList->clear();
    if (!m_sessionMgr) return;

    for (const auto &session : m_sessionMgr->allSessions()) {
        QString modeStr = (session.mode == RecordingMode::MIDI) ? "MIDI" : "P2P";
        m_sessionList->addItem(QString("[%1] %2 (%3)").arg(modeStr, session.sessionName, session.createdAt.toString("MM/dd hh:mm")));
    }
}

void RecordingHubPage::refreshP2PTable()
{
    m_p2pPointTable->setRowCount(0);
    if (!m_sessionMgr || m_currentSessionId.isEmpty()) return;

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    if (!session) return;

    int axisNum = m_p2pAxisCombo->currentData().toInt();
    if (!session->p2pData.contains(axisNum)) return;

    const auto &points = session->p2pData[axisNum];
    for (const auto &pt : points) {
        int row = m_p2pPointTable->rowCount();
        m_p2pPointTable->insertRow(row);
        m_p2pPointTable->setItem(row, 0, new QTableWidgetItem(QString::number(pt.absoluteTime, 'f', 2)));
        m_p2pPointTable->setItem(row, 1, new QTableWidgetItem(QString::number(pt.position, 'f', 3)));
    }
}

void RecordingHubPage::onCreateSession()
{
    if (!m_sessionMgr) return;
    QString name = m_sessionNameEdit->text().trimmed();
    if (name.isEmpty()) name = QString("Session_%1").arg(m_sessionMgr->allSessions().size() + 1);

    RecordingMode mode = static_cast<RecordingMode>(m_modeCombo->currentData().toInt());
    m_sessionMgr->createSession(name, mode);
    refreshSessionList();
    m_sessionNameEdit->clear();
}

void RecordingHubPage::onDeleteSession()
{
    if (!m_sessionMgr) return;
    int row = m_sessionList->currentRow();
    if (row < 0) return;

    const auto &sessions = m_sessionMgr->allSessions();
    if (row < sessions.size()) {
        m_sessionMgr->removeSession(sessions[row].sessionId);
        refreshSessionList();
    }
}

void RecordingHubPage::onSessionSelected()
{
    int row = m_sessionList->currentRow();
    if (!m_sessionMgr || row < 0) return;

    const auto &sessions = m_sessionMgr->allSessions();
    if (row < sessions.size()) {
        m_currentSessionId = sessions[row].sessionId;
        refreshP2PTable();
    }
}

void RecordingHubPage::onStartRecording()
{
    if (m_currentSessionId.isEmpty()) {
        QMessageBox::warning(this, "경고", "세션을 먼저 선택하세요.");
        return;
    }
    m_isRecording = true;
    m_recordingElapsed = 0.0;
    m_startRecordBtn->setEnabled(false);
    m_stopRecordBtn->setEnabled(true);
    m_recordStatusLabel->setText("녹화 중...");
    m_recordStatusLabel->setStyleSheet("color: #F44336; font-size: 14px; font-weight: bold; padding: 4px;");

    // 모션 프리뷰 시작
    m_motionPreview->startRecording();

    m_updateTimer->start();

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    QString mode = (session && session->mode == RecordingMode::MIDI) ? "MIDI" : "P2P";
    if (m_engine) m_engine->startRecording(m_currentSessionId, mode);
    emit recordingStarted(m_currentSessionId);
}

void RecordingHubPage::onStopRecording()
{
    m_isRecording = false;
    m_startRecordBtn->setEnabled(true);
    m_stopRecordBtn->setEnabled(false);
    m_recordStatusLabel->setText("녹화 완료");
    m_recordStatusLabel->setStyleSheet("color: #4CAF50; font-size: 14px; font-weight: bold; padding: 4px;");

    // 모션 프리뷰 정지 (마지막 상태 유지)
    m_motionPreview->stopRecording();

    m_updateTimer->stop();

    if (m_engine) m_engine->stopRecording(m_currentSessionId);
    emit recordingStopped(m_currentSessionId);
}

void RecordingHubPage::onAddP2PPoint()
{
    if (!m_sessionMgr || m_currentSessionId.isEmpty()) return;

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    if (!session) return;

    int axisNum = m_p2pAxisCombo->currentData().toInt();
    EditingPoint pt;
    pt.absoluteTime = m_p2pTimeSpin->value();
    pt.position = m_p2pPosSpin->value();

    session->p2pData[axisNum].append(pt);

    // 시간 순으로 정렬
    std::sort(session->p2pData[axisNum].begin(), session->p2pData[axisNum].end(),
              [](const EditingPoint &a, const EditingPoint &b) { return a.absoluteTime < b.absoluteTime; });

    refreshP2PTable();
}

void RecordingHubPage::onRemoveP2PPoint()
{
    if (!m_sessionMgr || m_currentSessionId.isEmpty()) return;

    int row = m_p2pPointTable->currentRow();
    if (row < 0) return;

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    if (!session) return;

    int axisNum = m_p2pAxisCombo->currentData().toInt();
    if (session->p2pData.contains(axisNum) && row < session->p2pData[axisNum].size()) {
        session->p2pData[axisNum].removeAt(row);
        refreshP2PTable();
    }
}

void RecordingHubPage::onUpdateTimer()
{
    if (m_isRecording) {
        m_recordingElapsed += 0.1;
        int min = static_cast<int>(m_recordingElapsed) / 60;
        int sec = static_cast<int>(m_recordingElapsed) % 60;
        int tenth = static_cast<int>(m_recordingElapsed * 10) % 10;
        m_recordTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));

        // ── 모션 프리뷰에 실시간 모터 위치 전달 ──
        m_motionPreview->setElapsed(m_recordingElapsed);
        if (m_axisModel) {
            for (int i = 0; i < m_axisModel->count(); ++i) {
                const auto &axis = m_axisModel->getAxis(i);
                if (m_motorStates.contains(axis.axisNumber)) {
                    m_motionPreview->addSample(
                        axis.axisNumber,
                        axis.axisName,
                        m_motorStates[axis.axisNumber].currentPosition
                    );
                }
            }
        }
        m_motionPreview->update();
    }

    // MIDI LCD 스크리블 스트립 + 모터 페이더에 현재위치 실시간 갱신
    if (m_xtouchWidget) {
        for (int i = 0; i < 8; ++i) {
            const auto &ch = m_xtouchWidget->channelState(i);
            if (ch.mappedAxis >= 0 && m_motorStates.contains(ch.mappedAxis)) {
                // 모터 위치를 직접 전달 (페이더는 currentPosition으로 직접 그려짐)
                m_xtouchWidget->setCurrentPosition(i, m_motorStates[ch.mappedAxis].currentPosition);
            }
        }
    }
}
