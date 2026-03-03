#include "RecordingHubPage.h"
#include "../widgets/XTouchExtenderWidget.h"
#include "../widgets/MotionPreviewWidget.h"
#include "../widgets/AxisLinkWidget.h"
#include "../../core/MotionData.h"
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
#include <QKeyEvent>
#include <QEvent>
#include <QDateTime>
#include <QInputDialog>
#include <QFileDialog>
#include <QFile>
#include <QJsonDocument>
#include <QUuid>
#include <algorithm>
#include <limits>
#include <QtMath>

RecordingHubPage::RecordingHubPage(EngineClient *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
    , m_updateTimer(new QTimer(this))
    , m_playbackTimer(new QTimer(this))
    , m_jogSimulationTimer(new QTimer(this))
{
    setupUi();
    connect(m_updateTimer, &QTimer::timeout, this, &RecordingHubPage::onUpdateTimer);
    m_updateTimer->setInterval(30);  // 30ms 샘플링으로 부드러운 곡선 그래프
    
    // 재생 타이머 설정
    m_playbackTimer->setInterval(16);  // 약 60fps로 부드러운 재생
    connect(m_playbackTimer, &QTimer::timeout, this, &RecordingHubPage::onPlaybackTimer);
    
    // 조그 시뮬레이션 타이머 설정
    m_jogSimulationTimer->setInterval(16);  // 약 60fps
    connect(m_jogSimulationTimer, &QTimer::timeout, this, &RecordingHubPage::onJogSimulationTimer);
    
    // 엔진 상태 변경 감지 (재생 완료 감지용)
    if (m_engine) {
        connect(m_engine, &EngineClient::systemStateChanged, this, &RecordingHubPage::onSystemStateChanged);
    }
    
    // 모션 프리뷰 시간바 클릭 시 처리
    if (m_motionPreview) {
        connect(m_motionPreview, &MotionPreviewWidget::timeClicked, this, [this](double time) {
            // 재생 중이면 시간 위치 업데이트 (추후 재생 위치 제어 기능 추가 가능)
            if (m_isPlaying) {
                // 재생 위치 변경은 엔진에서 처리해야 함
                // 현재는 시각적 표시만 업데이트
            }
        });

        // 모션 프리뷰 스크럽 이벤트 연결
        connect(m_motionPreview, &MotionPreviewWidget::timeDragged,
                this, &RecordingHubPage::onScrubTimeDragged);
        connect(m_motionPreview, &MotionPreviewWidget::scrubStarted,
                this, &RecordingHubPage::onScrubStarted);
        connect(m_motionPreview, &MotionPreviewWidget::scrubFinished,
                this, &RecordingHubPage::onScrubFinished);

        // ★ 모션 프리뷰에서 축 토글 (시각적 전용 — 재생에는 영향 없음)
        // 프리뷰 범례 클릭 시 해당 축의 그래프만 숨김/표시합니다.
        // 재생 시에는 세션에 저장된 모든 축이 동작합니다.
        // 축을 실제로 재생에서 제외하려면 우클릭 → "축 데이터 삭제"를 사용하세요.
        connect(m_motionPreview, &MotionPreviewWidget::axisVisibilityChanged,
                this, [this](int axisNumber, bool visible) {
            // 세션의 axisEnabled에 시각적 상태 저장 (세션 전환 시 복원용)
            if (!m_sessionMgr || m_currentSessionId.isEmpty()) return;
            auto *session = m_sessionMgr->getSession(m_currentSessionId);
            if (session) {
                session->axisEnabled[axisNumber] = visible;
                qDebug() << "[RecordingHub] 프리뷰 축" << axisNumber
                         << (visible ? "표시" : "숨김") << "(시각적 전용, 재생 영향 없음)";
            }
        });

        // ★ 모션 프리뷰 범례 우클릭 → 축 삭제 컨텍스트 메뉴
        connect(m_motionPreview, &MotionPreviewWidget::axisRightClicked,
                this, &RecordingHubPage::onAxisRightClicked);
    }
}

void RecordingHubPage::setLinkWidget(AxisLinkWidget *linkWidget)
{
    // XTouch 위젯에 슬레이브 축 체크 콜백 설정
    if (m_xtouchWidget && linkWidget) {
        m_xtouchWidget->setSlaveAxisChecker([linkWidget](int axisNumber) -> bool {
            return linkWidget->isSlaveAxis(axisNumber);
        });
    }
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
    // 조그운전 축 콤보 갱신
    if (m_jogAxisCombo) {
        m_jogAxisCombo->clear();
        if (model) {
            for (int i = 0; i < model->count(); ++i) {
                const auto &axis = model->getAxis(i);
                m_jogAxisCombo->addItem(QString("[%1] %2").arg(axis.axisNumber).arg(axis.axisName), axis.axisNumber);
            }
        }
    }
    // 테이블 헤더 갱신 (헤더는 항상 설정)
    if (m_axisModel && m_p2pPointTable) {
        QStringList headers;
        headers << "NO" << "시간";
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            headers << QString("축%1").arg(axis.axisNumber);
        }
        m_p2pPointTable->setColumnCount(headers.size());
        m_p2pPointTable->setHorizontalHeaderLabels(headers);
    }
    // 테이블 데이터 갱신
    refreshP2PTable();

    // 이미 매핑된 채널들의 레인지 업데이트
    if (m_xtouchWidget && model) {
        for (int ch = 0; ch < XTouchExtenderWidget::NUM_CHANNELS; ++ch) {
            const auto &chState = m_xtouchWidget->channelState(ch);
            if (chState.mappedAxis >= 0) {
                // 해당 축의 레인지 정보 찾기
                for (int i = 0; i < model->count(); ++i) {
                    const auto &axis = model->getAxis(i);
                    if (axis.axisNumber == chState.mappedAxis) {
                        m_xtouchWidget->setAxisRange(ch, axis.limitMin, axis.limitMax);
                        break;
                    }
                }
            }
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
    // 조그운전 시뮬레이션 중이면 내부 상태를 유지 (외부 업데이트 무시)
    if (m_currentJogAxis == axisNumber && m_currentJogDirection != JogDirection::None) {
        // 조그운전 중에는 시뮬레이션 상태를 유지
        return;
    }
    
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

void RecordingHubPage::updateAxisRange(int axisNumber)
{
    if (!m_axisModel || !m_xtouchWidget) return;

    // 해당 축의 레인지 정보 찾기
    double limitMin = -90.0;
    double limitMax = 90.0;
    bool found = false;

    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        if (axis.axisNumber == axisNumber) {
            limitMin = axis.limitMin;
            limitMax = axis.limitMax;
            found = true;
            break;
        }
    }

    if (!found) return;

    // 해당 축이 매핑된 모든 채널의 레인지 업데이트
    bool updated = false;
    for (int ch = 0; ch < XTouchExtenderWidget::NUM_CHANNELS; ++ch) {
        const auto &chState = m_xtouchWidget->channelState(ch);
        if (chState.mappedAxis == axisNumber) {
            m_xtouchWidget->setAxisRange(ch, limitMin, limitMax);
            updated = true;
        }
    }

    // 레인지가 업데이트되었으면 위젯 갱신
    if (updated) {
        m_xtouchWidget->update();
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
    nameLayout->addWidget(m_sessionNameEdit);
    sessionLayout->addLayout(nameLayout);

    auto *sessionBtnLayout = new QHBoxLayout();
    sessionBtnLayout->setSpacing(4);
    m_createSessionBtn = new QPushButton("생성", this);
    m_createSessionBtn->setStyleSheet("QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 4px; border-radius: 3px; font-size: 11px; } QPushButton:hover { background: #43A047; }");
    connect(m_createSessionBtn, &QPushButton::clicked, this, &RecordingHubPage::onCreateSession);
    m_duplicateSessionBtn = new QPushButton("복제", this);
    m_duplicateSessionBtn->setStyleSheet("QPushButton { background: #1565C0; color: white; font-weight: bold; padding: 4px; border-radius: 3px; font-size: 11px; } QPushButton:hover { background: #1976D2; }");
    m_duplicateSessionBtn->setToolTip("선택한 세션의 모든 데이터를 복사하여 새 세션을 만듭니다.\n복사본에서 특정 축을 삭제한 후 다시 녹화할 수 있습니다.");
    connect(m_duplicateSessionBtn, &QPushButton::clicked, this, &RecordingHubPage::onDuplicateSession);
    m_deleteSessionBtn = new QPushButton("삭제", this);
    m_deleteSessionBtn->setStyleSheet("QPushButton { background: #C62828; color: white; font-weight: bold; padding: 4px; border-radius: 3px; font-size: 11px; } QPushButton:hover { background: #E53935; }");
    connect(m_deleteSessionBtn, &QPushButton::clicked, this, &RecordingHubPage::onDeleteSession);
    sessionBtnLayout->addWidget(m_createSessionBtn);
    sessionBtnLayout->addWidget(m_duplicateSessionBtn);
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

    // MIDI 녹화 모드 선택 (병합/덮어쓰기) - MIDI 세션 선택 시에만 표시
    auto *midiRecModeLayout = new QHBoxLayout();
    midiRecModeLayout->setSpacing(4);
    m_midiRecordModeLabel = new QLabel("녹화 방식:", this);
    m_midiRecordModeLabel->setStyleSheet("color: #aaa; font-size: 11px; padding: 2px;");
    m_midiRecordModeCombo = new QComboBox(this);
    m_midiRecordModeCombo->addItem("새 레이어", static_cast<int>(MidiRecordMethod::NewLayer));
    m_midiRecordModeCombo->addItem("덮어쓰기", static_cast<int>(MidiRecordMethod::Overwrite));
    m_midiRecordModeCombo->setToolTip(
        "새 레이어: 기존 데이터를 유지하고 새 레이어로 녹화\n"
        "덮어쓰기: 기존 MIDI 데이터를 삭제하고 새로 녹화");
    m_midiRecordModeCombo->setStyleSheet(
        "QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 3px; font-size: 11px; }"
        "QComboBox:hover { border: 1px solid #777; }"
        "QComboBox QAbstractItemView { background: #2a2a2a; color: #eee; selection-background-color: #1565C0; }"
    );
    midiRecModeLayout->addWidget(m_midiRecordModeLabel);
    midiRecModeLayout->addWidget(m_midiRecordModeCombo, 1);
    recordLayout->addLayout(midiRecModeLayout);
    // 초기 표시 여부는 아래 초기 탭 상태 설정에서 결정

    auto *recBtnLayout = new QHBoxLayout();
    recBtnLayout->setSpacing(4);
    
    // REC 버튼 (녹화 시작)
    m_startRecordBtn = new QPushButton("REC", this);
    m_startRecordBtn->setStyleSheet(
        "QPushButton { background: #D32F2F; color: white; font-weight: bold; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background: #E53935; }"
        "QPushButton:disabled { background: #555; color: #888; }"
    );
    connect(m_startRecordBtn, &QPushButton::clicked, this, &RecordingHubPage::onStartRecording);

    // STOP 버튼 (녹화 정지)
    m_stopRecordBtn = new QPushButton("STOP", this);
    m_stopRecordBtn->setEnabled(false);
    m_stopRecordBtn->setStyleSheet(
        "QPushButton { background: #455A64; color: white; font-weight: bold; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background: #607D8B; }"
        "QPushButton:disabled { background: #333; color: #666; }"
    );
    connect(m_stopRecordBtn, &QPushButton::clicked, this, &RecordingHubPage::onStopRecording);

    // PLAY 버튼 (재생)
    m_playBtn = new QPushButton("PLAY", this);
    m_playBtn->setStyleSheet(
        "QPushButton { background: #1976D2; color: white; font-weight: bold; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background: #2196F3; }"
        "QPushButton:disabled { background: #333; color: #666; }"
    );
    connect(m_playBtn, &QPushButton::clicked, this, &RecordingHubPage::onPlayRecording);

    // P2P 모드용 저장 버튼
    m_saveP2PBtn = new QPushButton("SAVE", this);
    m_saveP2PBtn->setStyleSheet(
        "QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background: #43A047; }"
    );
    connect(m_saveP2PBtn, &QPushButton::clicked, this, &RecordingHubPage::onSaveP2PData);
    m_saveP2PBtn->setVisible(false);  // 초기에는 숨김

    // MIDI 모드용 저장 버튼 (SAVE)
    m_saveMidiBtn = new QPushButton("SAVE", this);
    m_saveMidiBtn->setStyleSheet(
        "QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background: #43A047; }"
        "QPushButton:disabled { background: #333; color: #666; }"
    );
    connect(m_saveMidiBtn, &QPushButton::clicked, this, &RecordingHubPage::onSaveMidiData);
    m_saveMidiBtn->setVisible(false);  // 초기에는 숨김

    recBtnLayout->addWidget(m_startRecordBtn);
    recBtnLayout->addWidget(m_stopRecordBtn);
    recBtnLayout->addWidget(m_playBtn);
    recBtnLayout->addWidget(m_saveP2PBtn);
    recBtnLayout->addWidget(m_saveMidiBtn);
    recordLayout->addLayout(recBtnLayout);

    leftLayout->addWidget(recordGroup);

    // 우측: 모션 프리뷰 + 모드별 탭 + 모니터링
    auto *rightPanel = new QWidget(this);
    auto *rightLayout = new QVBoxLayout(rightPanel);

    // ── 모션 프리뷰 (실시간 녹화 그래프) ──
    m_motionPreview = new MotionPreviewWidget(this);
    m_motionPreview->setStyleSheet("border: 1px solid #444; border-radius: 4px;");
    rightLayout->addWidget(m_motionPreview);

    // ── 스크럽 이동 스위치 (MIDI/P2P 공통 — 모션 프리뷰 바로 아래) ──
    auto *scrubLayout = new QHBoxLayout();
    scrubLayout->setContentsMargins(0, 0, 0, 0);
    m_scrubSwitch = new QCheckBox("🎚 스크럽 이동 (그래프 드래그로 위치 이동)", this);
    m_scrubSwitch->setStyleSheet(
        "QCheckBox { color: #ccc; font-size: 12px; padding: 4px; }"
        "QCheckBox::indicator { width: 18px; height: 18px; border: 2px solid #555; border-radius: 3px; background: #333; }"
        "QCheckBox::indicator:checked { background: #1565C0; border-color: #1976D2; }"
        "QCheckBox::indicator:hover { border-color: #777; }"
    );
    m_scrubSwitch->setToolTip("활성화하면 모션 프리뷰 그래프를 마우스로 드래그하여\n"
                               "녹화된 경로를 따라 각 위치로 천천히 이동할 수 있습니다.\n"
                               "한번에 휙 이동하지 않고 마우스를 끌어야만 이동합니다.\n"
                               "MIDI 녹화, P2P 녹화 모두 사용 가능합니다.");
    connect(m_scrubSwitch, &QCheckBox::toggled, this, &RecordingHubPage::onScrubSwitchToggled);
    scrubLayout->addWidget(m_scrubSwitch);
    scrubLayout->addStretch();
    rightLayout->addLayout(scrubLayout);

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

    // 슬레이브 축 체크 콜백을 XTouch 위젯에 설정 (슬레이브 축은 터치 불가)
    // EngineClient에 이미 슬레이브 체크 콜백이 설정되어 있으므로, 
    // RecordingHubPage에서도 같은 방식으로 체크할 수 있도록 설정
    // MainWindow를 통해 AxisConfigPage의 linkWidget에 접근하거나,
    // EngineClient의 슬레이브 체크를 재사용할 수 있도록 해야 함
    // 일단은 RecordingHubPage에서 직접 체크할 수 없으므로,
    // XTouch 위젯에서 EngineClient의 moveAbsolute를 호출할 때 자동으로 차단됨
    // 하지만 터치 자체를 막으려면 여기서 설정해야 함
    
    // 페이더 드래그 시: 모터 위치가 직접 전달됨 → 엔진에 이동 명령 + 모션 프리뷰 즉시 갱신
    connect(m_xtouchWidget, &XTouchExtenderWidget::faderPositionChanged, this, [this](int ch, double position) {
        const auto &chState = m_xtouchWidget->channelState(ch);
        if (chState.mappedAxis < 0 || !m_engine) return;

        // DAMPING LEVEL(0~13) 값에 따라 이동 속도 조절
        // 0 = 가장 빠름(100), 13 = 가장 부드러움(5)
        int sm = chState.smoothness;
        double velocity = (sm <= 0) ? 100.0 : qMax(5.0, 100.0 - sm * 7.3);
        m_engine->moveAbsolute(chState.mappedAxis, position, velocity);

        // 녹화 중이면 모션 프리뷰에 즉시 반영 (타이머 대기 없이 실시간 피드)
        if (m_isRecording && m_motionPreview) {
            int axisNum = chState.mappedAxis;

            // ── 덮어쓰기 모드: 축이 처음 움직일 때 해당 축의 이전 데이터 클리어 ──
            if (m_currentRecordMethod == MidiRecordMethod::Overwrite) {
                if (!m_overwriteActiveAxes.contains(axisNum)) {
                    m_overwriteActiveAxes.insert(axisNum);
                    // 이전 녹화의 해당 축 프리뷰 그래프를 지우고 새로 시작
                    m_motionPreview->clearAxisTrack(axisNum);
                }
            }

            QString axisName;
            if (m_axisModel) {
                for (int i = 0; i < m_axisModel->count(); ++i) {
                    const auto &axis = m_axisModel->getAxis(i);
                    if (axis.axisNumber == axisNum) {
                        axisName = axis.axisName;
                        break;
                    }
                }
            }
            if (axisName.isEmpty())
                axisName = QString("Axis %1").arg(axisNum);

            m_motionPreview->addSample(axisNum, axisName, position);
            m_motionPreview->update();
        }
    });

    // DAMPING LEVEL 변경 시: 값 저장 (로그 표시)
    connect(m_xtouchWidget, &XTouchExtenderWidget::smoothnessChanged, this, [this](int ch, int value) {
        const auto &chState = m_xtouchWidget->channelState(ch);
        Q_UNUSED(chState);
        qDebug() << "[DAMPING LEVEL] CH" << (ch + 1)
                 << "level =" << value
                 << "(velocity:" << qMax(5.0, 100.0 - value * 7.3) << ")";
    });

    setupMidiTab();

    auto *p2pWidget = new QWidget(this);
    auto *p2pLayout = new QVBoxLayout(p2pWidget);

    // 축 선택 콤보는 숨김 처리 (모든 축을 한 번에 표시하므로)
    auto *p2pTopLayout = new QHBoxLayout();
    auto *axisLabel = new QLabel("축:", this);
    axisLabel->setStyleSheet("color: #ccc;");
    m_p2pAxisCombo = new QComboBox(this);
    m_p2pAxisCombo->setStyleSheet("QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; }");
    connect(m_p2pAxisCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { refreshP2PTable(); });
    m_p2pAxisCombo->setVisible(false);  // 숨김 처리
    axisLabel->setVisible(false);  // 숨김 처리
    p2pTopLayout->addWidget(axisLabel);
    p2pTopLayout->addWidget(m_p2pAxisCombo, 1);
    p2pLayout->addLayout(p2pTopLayout);

    m_p2pPointTable = new QTableWidget(this);
    // 컬럼 수는 refreshP2PTable에서 동적으로 설정
    m_p2pPointTable->setHorizontalHeaderLabels({"NO", "시간"});  // 초기 헤더
    m_p2pPointTable->horizontalHeader()->setStretchLastSection(true);
    m_p2pPointTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_p2pPointTable->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
    m_p2pPointTable->setAlternatingRowColors(true);
    m_p2pPointTable->setStyleSheet(
        "QTableWidget { background: #1e1e1e; color: #ccc; gridline-color: #333; border: none; alternate-background-color: #252525; }"
        "QHeaderView::section { background: #333; color: #aaa; border: 1px solid #444; padding: 4px; font-weight: bold; }"
        "QTableWidget::item:selected { background: #1565C0; color: white; }"
        "QTableWidget::item:focus { background: #1976D2; border: 1px solid #42A5F5; }"
    );
    // 표 셀 편집 완료 시 데이터 저장
    connect(m_p2pPointTable, &QTableWidget::cellChanged, this, &RecordingHubPage::onP2PTableCellChanged);
    
    // 키보드 단축키: Enter로 포인트 추가, Delete로 삭제
    m_p2pPointTable->installEventFilter(this);
    
    p2pLayout->addWidget(m_p2pPointTable, 1);

    auto *p2pInputLayout = new QVBoxLayout();
    QString comboStyle = "QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }";
    
    // 보간 방식 선택
    auto *interpLayout = new QHBoxLayout();
    m_p2pInterpolationCombo = new QComboBox(this);
    m_p2pInterpolationCombo->addItem("일자 (직선)", static_cast<int>(MotionPreviewWidget::Linear));
    m_p2pInterpolationCombo->addItem("2차 곡선", static_cast<int>(MotionPreviewWidget::Quadratic));
    m_p2pInterpolationCombo->addItem("3차 곡선", static_cast<int>(MotionPreviewWidget::Cubic));
    m_p2pInterpolationCombo->addItem("베지어 곡선", static_cast<int>(MotionPreviewWidget::Bezier));
    m_p2pInterpolationCombo->setCurrentIndex(2);  // 기본값: 3차 곡선
    m_p2pInterpolationCombo->setStyleSheet(comboStyle);
    interpLayout->addWidget(new QLabel("보간 방식:", this));
    interpLayout->addWidget(m_p2pInterpolationCombo, 1);
    p2pInputLayout->addLayout(interpLayout);

    // 하단 버튼 레이아웃 (일렬로 배열)
    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(8);
    
    m_captureCurrentBtn = new QPushButton("현재위치캡처", this);
    m_captureCurrentBtn->setStyleSheet("QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 6px 12px; border-radius: 3px; } QPushButton:hover { background: #43A047; }");
    m_captureCurrentBtn->setToolTip("모든 모터의 현재 위치를 새 포인트로 추가");
    connect(m_captureCurrentBtn, &QPushButton::clicked, this, &RecordingHubPage::onCaptureCurrentPosition);
    
    m_captureInitialBtn = new QPushButton("초기위치캡처", this);
    m_captureInitialBtn->setStyleSheet("QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 6px 12px; border-radius: 3px; } QPushButton:hover { background: #43A047; }");
    m_captureInitialBtn->setToolTip("모든 모터의 초기 위치를 새 포인트로 추가");
    connect(m_captureInitialBtn, &QPushButton::clicked, this, &RecordingHubPage::onCaptureInitialPosition);

    m_addPointBtn = new QPushButton("포인트추가", this);
    m_addPointBtn->setStyleSheet("QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 6px 12px; border-radius: 3px; } QPushButton:hover { background: #43A047; }");
    m_addPointBtn->setToolTip("빈 포인트 추가 (Enter 키)");
    connect(m_addPointBtn, &QPushButton::clicked, this, &RecordingHubPage::onAddP2PPoint);

    m_removePointBtn = new QPushButton("삭제", this);
    m_removePointBtn->setStyleSheet("QPushButton { background: #C62828; color: white; font-weight: bold; padding: 6px 12px; border-radius: 3px; } QPushButton:hover { background: #E53935; }");
    m_removePointBtn->setToolTip("선택된 포인트 삭제 (Delete 키)");
    connect(m_removePointBtn, &QPushButton::clicked, this, &RecordingHubPage::onRemoveP2PPoint);

    m_plotGraphBtn = new QPushButton("곡선미리보기", this);
    m_plotGraphBtn->setStyleSheet("QPushButton { background: #1976D2; color: white; font-weight: bold; padding: 6px 12px; border-radius: 3px; } QPushButton:hover { background: #2196F3; }");
    m_plotGraphBtn->setToolTip("표의 포인트로 부드러운 곡선 모션 생성 및 미리보기");
    connect(m_plotGraphBtn, &QPushButton::clicked, this, &RecordingHubPage::onPlotP2PGraph);

    btnLayout->addWidget(m_captureCurrentBtn);
    btnLayout->addWidget(m_captureInitialBtn);
    btnLayout->addWidget(m_addPointBtn);
    btnLayout->addWidget(m_removePointBtn);
    btnLayout->addWidget(m_plotGraphBtn);
    btnLayout->addStretch();
    p2pInputLayout->addLayout(btnLayout);
    
    // 보간 방식 변경 시 자동으로 그래프 업데이트
    connect(m_p2pInterpolationCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        if (m_p2pPointTable->rowCount() > 0) {
            onPlotP2PGraph();
        }
    });
    p2pLayout->addLayout(p2pInputLayout);
    
    // 조그운전 스위치 추가
    auto *jogLayout = new QHBoxLayout();
    m_jogSwitch = new QCheckBox("🕹 조그운전", this);
    m_jogSwitch->setStyleSheet(
        "QCheckBox { color: #ccc; font-size: 12px; padding: 4px; }"
        "QCheckBox::indicator { width: 18px; height: 18px; border: 2px solid #555; border-radius: 3px; background: #333; }"
        "QCheckBox::indicator:checked { background: #388E3C; border-color: #4CAF50; }"
        "QCheckBox::indicator:hover { border-color: #777; }"
    );
    connect(m_jogSwitch, &QCheckBox::toggled, this, &RecordingHubPage::onJogSwitchToggled);
    jogLayout->addWidget(m_jogSwitch);
    jogLayout->addStretch();
    p2pLayout->addLayout(jogLayout);

    // 조그운전 팝업 다이얼로그 생성
    m_jogDialog = new QDialog(this);
    m_jogDialog->setWindowTitle("🕹 조그운전");
    m_jogDialog->setModal(true);
    m_jogDialog->setStyleSheet(
        "QDialog { background: #1e1e1e; }"
        "QLabel { color: #ccc; }"
        "QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }"
        "QComboBox:hover { border: 1px solid #777; }"
        "QComboBox QAbstractItemView { background: #2a2a2a; color: #eee; selection-background-color: #1565C0; }"
        "QDoubleSpinBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }"
        "QPushButton { padding: 8px 16px; border-radius: 4px; font-weight: bold; }"
    );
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
    m_jogCCWBtn->setStyleSheet("QPushButton { background: #1976D2; color: white; padding: 12px 24px; font-size: 14px; } QPushButton:hover { background: #2196F3; }");
    m_jogCCWBtn->setMinimumWidth(100);
    m_jogCCWBtn->setMinimumHeight(45);
    
    m_jogCWBtn = new QPushButton("CW", m_jogDialog);
    m_jogCWBtn->setStyleSheet("QPushButton { background: #1976D2; color: white; padding: 12px 24px; font-size: 14px; } QPushButton:hover { background: #2196F3; }");
    m_jogCWBtn->setMinimumWidth(100);
    m_jogCWBtn->setMinimumHeight(45);
    
    // 버튼을 누르고 있을 때만 조그운전 (pressed/released 시그널 사용)
    connect(m_jogCWBtn, &QPushButton::pressed, this, &RecordingHubPage::onJogCW);
    connect(m_jogCWBtn, &QPushButton::released, this, &RecordingHubPage::onJogStop);
    connect(m_jogCCWBtn, &QPushButton::pressed, this, &RecordingHubPage::onJogCCW);
    connect(m_jogCCWBtn, &QPushButton::released, this, &RecordingHubPage::onJogStop);
    
    jogBtnLayout->addStretch();
    jogBtnLayout->addWidget(m_jogCCWBtn);
    jogBtnLayout->addWidget(m_jogCWBtn);
    jogBtnLayout->addStretch();
    dialogLayout->addLayout(jogBtnLayout);
    
    // 닫기 버튼 및 현재위치캡쳐 버튼
    auto *closeBtnLayout = new QHBoxLayout();
    closeBtnLayout->setSpacing(12);
    closeBtnLayout->addStretch();
    
    auto *captureBtn = new QPushButton("현재위치캡쳐", m_jogDialog);
    captureBtn->setStyleSheet("QPushButton { background: #7B1FA2; color: white; } QPushButton:hover { background: #9C27B0; }");
    captureBtn->setMinimumWidth(120);
    connect(captureBtn, &QPushButton::clicked, this, &RecordingHubPage::onCaptureCurrentPosition);
    
    auto *closeBtn = new QPushButton("닫기", m_jogDialog);
    closeBtn->setStyleSheet("QPushButton { background: #455A64; color: white; } QPushButton:hover { background: #607D8B; }");
    closeBtn->setMinimumWidth(100);
    connect(closeBtn, &QPushButton::clicked, m_jogDialog, &QDialog::accept);
    
    closeBtnLayout->addWidget(captureBtn);
    closeBtnLayout->addWidget(closeBtn);
    closeBtnLayout->addStretch();
    dialogLayout->addLayout(closeBtnLayout);
    
    // 다이얼로그가 닫힐 때 조그운전 정지 및 스위치 해제
    connect(m_jogDialog, &QDialog::finished, this, [this](int) {
        if (m_currentJogAxis >= 0) {
            onJogStop();
        }
        m_jogSwitch->setChecked(false);
    });

    m_modeTab->addTab(midiWidget, "MIDI 녹화");
    m_modeTab->addTab(p2pWidget, "P2P 녹화");
    // 탭 변경 시 녹화 컨트롤 버튼 표시/숨김 처리
    connect(m_modeTab, &QTabWidget::currentChanged, this, [this](int index) {
        bool isP2PMode = (index == 1);  // 0: MIDI, 1: P2P
        
        // 세션 존재 여부 확인
        bool hasSession = !m_currentSessionId.isEmpty();
        
        if (isP2PMode) {
            // P2P 모드: PLAY, STOP, SAVE 표시 (REC/녹화방식 숨김)
            // 세션 없이도 SAVE/PLAY 활성화 (SAVE 시 자동 세션 생성)
            m_startRecordBtn->setVisible(false);
            m_stopRecordBtn->setVisible(true);
            m_stopRecordBtn->setEnabled(m_isRecording || m_isPlaying);
            m_playBtn->setVisible(true);
            m_saveMidiBtn->setVisible(false);
            m_midiRecordModeLabel->setVisible(false);
            m_midiRecordModeCombo->setVisible(false);
            // P2P SAVE 버튼은 항상 표시, 항상 활성화 (세션 없으면 SAVE 시 자동 생성)
            m_saveP2PBtn->setVisible(true);
            m_saveP2PBtn->setEnabled(true);
            
            // P2P PLAY 버튼: 항상 활성화 (PLAY 시 테이블 데이터로 자동 SAVE 후 재생)
            m_playBtn->setEnabled(!m_isRecording && !m_isPlaying);
        } else {
            // MIDI 모드: 녹화방식 + REC, STOP, PLAY, SAVE 표시
            m_startRecordBtn->setVisible(true);
            m_startRecordBtn->setEnabled(hasSession && !m_isRecording && !m_isPlaying);
            m_stopRecordBtn->setVisible(true);
            m_stopRecordBtn->setEnabled(m_isRecording || m_isPlaying);
            m_playBtn->setVisible(true);
            m_saveP2PBtn->setVisible(false);
            // MIDI SAVE 버튼은 항상 표시, 세션이 있으면 활성화
            m_saveMidiBtn->setVisible(true);
            bool enableMidiSave = false;
            if (hasSession && m_sessionMgr) {
                auto *session = m_sessionMgr->getSession(m_currentSessionId);
                if (session && session->mode == RecordingMode::MIDI) {
                    enableMidiSave = true;
                }
            }
            m_saveMidiBtn->setEnabled(enableMidiSave);
            // 녹화 방식 항상 표시, 세션이 있으면 활성화
            m_midiRecordModeLabel->setVisible(true);
            m_midiRecordModeCombo->setVisible(true);
            m_midiRecordModeCombo->setEnabled(hasSession && !m_isRecording);
            
            // MIDI 데이터가 있으면 PLAY 활성화
            bool hasData = false;
            if (hasSession && m_sessionMgr) {
                auto *session = m_sessionMgr->getSession(m_currentSessionId);
                if (session) {
                    for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
                        if (!it.value().isEmpty()) { hasData = true; break; }
                    }
                }
            }
            m_playBtn->setEnabled(hasData && !m_isRecording && !m_isPlaying);
        }
    });
    rightLayout->addWidget(m_modeTab, 1);
    
    // 초기 탭 상태에 맞춰 전체 컨트롤 세트 표시 (세션 없으면 disabled)
    bool isP2PTab = (m_modeTab->currentIndex() == 1);
    if (isP2PTab) {
        // P2P 모드: PLAY, STOP, SAVE 표시 (REC/녹화방식 숨김)
        // 세션 없이도 SAVE/PLAY 활성화 (SAVE 시 자동 세션 생성)
        m_startRecordBtn->setVisible(false);
        m_stopRecordBtn->setVisible(true);
        m_stopRecordBtn->setEnabled(false);
        m_playBtn->setVisible(true);
        m_playBtn->setEnabled(true);
        m_saveP2PBtn->setVisible(true);
        m_saveP2PBtn->setEnabled(true);
        m_saveMidiBtn->setVisible(false);
        m_midiRecordModeLabel->setVisible(false);
        m_midiRecordModeCombo->setVisible(false);
    } else {
        // MIDI 모드: 녹화방식 + REC, STOP, PLAY, SAVE 표시 (모두 disabled)
        m_startRecordBtn->setVisible(true);
        m_startRecordBtn->setEnabled(false);
        m_stopRecordBtn->setVisible(true);
        m_stopRecordBtn->setEnabled(false);
        m_playBtn->setVisible(true);
        m_playBtn->setEnabled(false);
        m_saveP2PBtn->setVisible(false);
        m_saveMidiBtn->setVisible(true);
        m_saveMidiBtn->setEnabled(false);
        m_midiRecordModeLabel->setVisible(true);
        m_midiRecordModeCombo->setVisible(true);
        m_midiRecordModeCombo->setEnabled(false);
    }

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
    if (!m_axisModel) return;

    // 헤더는 항상 설정 (세션이 없어도)
    QStringList headers;
    headers << "NO" << "시간";
    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        headers << QString("축%1").arg(axis.axisNumber);
    }
    m_p2pPointTable->setColumnCount(headers.size());
    m_p2pPointTable->setHorizontalHeaderLabels(headers);

    // 세션이 없으면 헤더만 설정하고 종료
    if (!m_sessionMgr || m_currentSessionId.isEmpty()) return;

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    if (!session) return;

    // 원본 포인트만 사용하여 표시 (originalP2PData 사용)
    QMap<double, QMap<int, double>> timeAxisMap;  // 시간 -> (축번호 -> 위치)
    QSet<double> allTimes;

    // 모든 축의 원본 포인트를 수집
    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        int axisNum = axis.axisNumber;
        if (session->originalP2PData.contains(axisNum)) {  // originalP2PData 사용
            for (const auto &pt : session->originalP2PData[axisNum]) {
                allTimes.insert(pt.absoluteTime);
                timeAxisMap[pt.absoluteTime][axisNum] = pt.position;
            }
        }
    }

    // 시간 순으로 정렬
    QList<double> sortedTimes = allTimes.values();
    std::sort(sortedTimes.begin(), sortedTimes.end());

    // 데이터 채우기
    int rowNum = 1;  // 순서넘버 시작값
    for (double time : sortedTimes) {
        int row = m_p2pPointTable->rowCount();
        m_p2pPointTable->insertRow(row);
        
        // 순서넘버 컬럼 (읽기 전용)
        QTableWidgetItem *orderItem = new QTableWidgetItem(QString::number(rowNum));
        orderItem->setFlags(orderItem->flags() & ~Qt::ItemIsEditable);  // 편집 불가
        orderItem->setTextAlignment(Qt::AlignCenter);
        m_p2pPointTable->setItem(row, 0, orderItem);
        
        // 시간 컬럼 (ms 단위로 표시, 저장은 초 단위)
        double timeMs = time * 1000.0;  // 초를 ms로 변환
        QTableWidgetItem *timeItem = new QTableWidgetItem(QString::number(timeMs, 'f', 0));  // ms는 정수로 표시
        timeItem->setData(Qt::UserRole, QString::number(time, 'f', 6));  // 시간 변경 추적을 위해 초 단위로 저장
        m_p2pPointTable->setItem(row, 1, timeItem);
        
        // 각 축의 위치 컬럼
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            int axisNum = axis.axisNumber;
            int col = i + 2;  // 순서(0), 시간(1) 다음부터
            
            if (timeAxisMap[time].contains(axisNum)) {
                // 해당 시간에 이 축의 데이터가 있으면 표시
                m_p2pPointTable->setItem(row, col, new QTableWidgetItem(
                    QString::number(timeAxisMap[time][axisNum], 'f', 3)));
            } else {
                // 데이터가 없으면 빈 셀 (입력값 없음)
                m_p2pPointTable->setItem(row, col, new QTableWidgetItem(""));
            }
        }
        rowNum++;
    }
}

void RecordingHubPage::onCreateSession()
{
    if (!m_sessionMgr) return;
    QString name = m_sessionNameEdit->text().trimmed();
    if (name.isEmpty()) name = QString("Session_%1").arg(m_sessionMgr->allSessions().size() + 1);

    // 현재 활성화된 탭에 따라 모드 결정 (0: MIDI, 1: P2P)
    RecordingMode mode;
    int currentTabIndex = m_modeTab->currentIndex();
    if (currentTabIndex == 0) {
        mode = RecordingMode::MIDI;
    } else {
        mode = RecordingMode::P2P;
    }
    
    // 세션 생성 및 현재 세션 ID 설정
    QString sessionId = m_sessionMgr->createSession(name, mode);
    
    // 새 세션 생성 시 모든 상태 초기화 (세션 간 독립성 보장)
    if (m_isRecording) {
        m_isRecording = false;
        m_updateTimer->stop();
    }
    if (m_isPlaying) {
        m_isPlaying = false;
        m_playbackTimer->stop();
    }
    m_recordingElapsed = 0.0;
    m_playbackElapsed = 0.0;
    m_playbackDuration = 0.0;
    m_currentMotionId.clear();
    m_overwriteActiveAxes.clear();
    m_currentRecordMethod = MidiRecordMethod::NewLayer;
    m_motorStates.clear();  // 모터 상태 초기화
    
    m_currentSessionId = sessionId;
    refreshSessionList();
    
    // 생성된 세션을 자동으로 선택
    for (int i = 0; i < m_sessionList->count(); ++i) {
        const auto &sessions = m_sessionMgr->allSessions();
        if (i < sessions.size() && sessions[i].sessionId == sessionId) {
            m_sessionList->setCurrentRow(i);
            break;
        }
    }
    
    // 세션 선택 이벤트 발생 (초기화 보장)
    onSessionSelected();
    
    m_sessionNameEdit->clear();
    
    // 세션 목록 변경 시그널 발생
    emit sessionListChanged();
}

void RecordingHubPage::onDuplicateSession()
{
    if (!m_sessionMgr) return;
    int row = m_sessionList->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "알림", "복제할 세션을 먼저 선택하세요.");
        return;
    }

    const auto &sessions = m_sessionMgr->allSessions();
    if (row >= sessions.size()) return;

    const QString &sourceId = sessions[row].sessionId;
    QString newId = m_sessionMgr->duplicateSession(sourceId);
    if (newId.isEmpty()) {
        QMessageBox::warning(this, "경고", "세션 복제에 실패했습니다.");
        return;
    }

    refreshSessionList();

    // 복제된 세션을 자동으로 선택
    const auto &updatedSessions = m_sessionMgr->allSessions();
    for (int i = 0; i < updatedSessions.size(); ++i) {
        if (updatedSessions[i].sessionId == newId) {
            m_sessionList->setCurrentRow(i);
            break;
        }
    }

    // 세션 목록 변경 시그널 발생
    emit sessionListChanged();

    qDebug() << "[RecordingHub] 세션 복제 완료:" << sessions[row].sessionName << "→" 
             << m_sessionMgr->getSession(newId)->sessionName;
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
        
        // 세션 목록 변경 시그널 발생
        emit sessionListChanged();
    }
}

void RecordingHubPage::onAxisRightClicked(int axisNumber, const QPoint &globalPos)
{
    if (!m_sessionMgr || m_currentSessionId.isEmpty()) return;
    if (m_isRecording || m_isPlaying) return;  // 녹화/재생 중에는 삭제 불가

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    if (!session) return;

    // 축 이름 찾기
    QString axisName = QString("축 %1").arg(axisNumber);
    if (m_axisModel) {
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            if (axis.axisNumber == axisNumber) {
                axisName = axis.axisName;
                break;
            }
        }
    }

    // 컨텍스트 메뉴 생성
    QMenu menu(this);
    menu.setStyleSheet(
        "QMenu { background: #333; color: #eee; border: 1px solid #555; padding: 4px; }"
        "QMenu::item { padding: 6px 20px; }"
        "QMenu::item:selected { background: #C62828; }"
    );

    QAction *deleteAction = menu.addAction(
        QString("🗑 \"%1\" 축 데이터 삭제").arg(axisName));
    deleteAction->setToolTip("이 축의 녹화 데이터를 현재 세션에서 완전히 삭제합니다.");

    QAction *chosen = menu.exec(globalPos);
    if (chosen == deleteAction) {
        onDeleteAxisData(axisNumber);
    }
}

void RecordingHubPage::onDeleteAxisData(int axisNumber)
{
    if (!m_sessionMgr || m_currentSessionId.isEmpty()) return;

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    if (!session) return;

    // 축 이름 찾기
    QString axisName = QString("축 %1").arg(axisNumber);
    if (m_axisModel) {
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            if (axis.axisNumber == axisNumber) {
                axisName = axis.axisName;
                break;
            }
        }
    }

    // 확인 다이얼로그
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "축 데이터 삭제",
        QString("\"%1\" 축의 녹화 데이터를 삭제하시겠습니까?\n\n"
                "세션: %2\n"
                "이 작업은 되돌릴 수 없습니다.\n"
                "(원본을 보존하려면 먼저 세션을 복제하세요)")
            .arg(axisName, session->sessionName),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (reply != QMessageBox::Yes) return;

    // 세션에서 해당 축 데이터 삭제
    bool deleted = false;
    if (session->mode == RecordingMode::MIDI) {
        if (session->midiData.contains(axisNumber)) {
            session->midiData.remove(axisNumber);
            deleted = true;
        }
    } else {
        if (session->p2pData.contains(axisNumber)) {
            session->p2pData.remove(axisNumber);
            deleted = true;
        }
        if (session->originalP2PData.contains(axisNumber)) {
            session->originalP2PData.remove(axisNumber);
        }
    }
    // axisEnabled도 정리
    session->axisEnabled.remove(axisNumber);

    if (deleted) {
        // 프리뷰 업데이트 (세션 다시 로드)
        onSessionSelected();

        qDebug() << "[RecordingHub] 축 데이터 삭제:" << axisName 
                 << "세션:" << session->sessionName;
    }
}

void RecordingHubPage::onSessionSelected()
{
    int row = m_sessionList->currentRow();
    if (!m_sessionMgr || row < 0) {
        // 선택 해제 시 탭에 맞는 컨트롤은 표시하되 P2P는 SAVE/PLAY 활성 유지
        m_currentSessionId.clear();
        bool isP2PTab = (m_modeTab->currentIndex() == 1);
        if (isP2PTab) {
            m_startRecordBtn->setVisible(false);
            m_stopRecordBtn->setVisible(true);
            m_stopRecordBtn->setEnabled(false);
            m_playBtn->setVisible(true);
            m_playBtn->setEnabled(true);  // 세션 없이도 활성화 (PLAY 시 자동 SAVE→세션 생성)
            m_saveP2PBtn->setVisible(true);
            m_saveP2PBtn->setEnabled(true);  // 세션 없이도 활성화 (SAVE 시 자동 세션 생성)
            m_saveMidiBtn->setVisible(false);
            m_midiRecordModeLabel->setVisible(false);
            m_midiRecordModeCombo->setVisible(false);
        } else {
            m_startRecordBtn->setVisible(true);
            m_startRecordBtn->setEnabled(false);
            m_stopRecordBtn->setVisible(true);
            m_stopRecordBtn->setEnabled(false);
            m_playBtn->setVisible(true);
            m_playBtn->setEnabled(false);
            m_saveP2PBtn->setVisible(false);
            m_saveMidiBtn->setVisible(true);
            m_saveMidiBtn->setEnabled(false);
            m_midiRecordModeLabel->setVisible(true);
            m_midiRecordModeCombo->setVisible(true);
            m_midiRecordModeCombo->setEnabled(false);
        }
        m_recordStatusLabel->setText("대기 중...");
        m_recordStatusLabel->setStyleSheet("color: #9E9E9E; font-size: 14px; font-weight: bold; padding: 4px;");
        // 모션 프리뷰 비우기
        if (m_motionPreview) {
            m_motionPreview->clearAll();
        }
        return;
    }

    const auto &sessions = m_sessionMgr->allSessions();
    if (row < sessions.size()) {
        // 세션 전환 시 모든 상태 초기화 (세션 간 독립성 보장)
        m_currentSessionId = sessions[row].sessionId;
        
        // 녹화/재생 상태 초기화
        if (m_isRecording) {
            m_isRecording = false;
            m_updateTimer->stop();
        }
        if (m_isPlaying) {
            m_isPlaying = false;
            m_playbackTimer->stop();
        }
        m_recordingElapsed = 0.0;
        m_playbackElapsed = 0.0;
        m_playbackDuration = 0.0;
        m_currentMotionId.clear();
        
        // 덮어쓰기 모드 관련 상태 초기화
        m_overwriteActiveAxes.clear();
        m_currentRecordMethod = MidiRecordMethod::NewLayer;
        
        // 모터 상태 초기화 (세션 간 독립성 보장)
        m_motorStates.clear();
        
        // UI 상태 초기화 (P2P 탭에서는 REC 버튼 없음)
        if (m_modeTab->currentIndex() != 1) {
            m_startRecordBtn->setEnabled(true);
        }
        m_stopRecordBtn->setEnabled(false);
        m_recordStatusLabel->setText("대기 중...");
        m_recordStatusLabel->setStyleSheet("color: #9E9E9E; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // 세션 duration 표시
        auto *session = m_sessionMgr->getSession(m_currentSessionId);
        if (session && session->duration > 0) {
            // 세션의 총 시간 표시
            int min = static_cast<int>(session->duration) / 60;
            int sec = static_cast<int>(session->duration) % 60;
            int tenth = static_cast<int>(session->duration * 10) % 10;
            m_recordTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
            m_recordTimerLabel->setStyleSheet("color: #4CAF50; font-size: 16px; font-family: monospace; padding: 2px;");
        } else {
            m_recordTimerLabel->setText("0:00.0");
            m_recordTimerLabel->setStyleSheet("color: #666; font-size: 16px; font-family: monospace; padding: 2px;");
        }
        
        refreshP2PTable();

        // MIDI 세션이면 녹화 방식 선택 표시
        bool isMidi = (sessions[row].mode == RecordingMode::MIDI);
        int currentTabIndex = m_modeTab->currentIndex();
        bool isP2PTab = (currentTabIndex == 1);
        
        // 탭 모드에 따라 버튼 표시/활성화 (세션이 선택되었으므로 활성화)
        if (isP2PTab) {
            // P2P 모드: PLAY, STOP, SAVE 표시 (REC/녹화방식 숨김)
            // 세션 없이도 SAVE/PLAY 활성화 (SAVE 시 자동 세션 생성)
            m_startRecordBtn->setVisible(false);
            m_stopRecordBtn->setVisible(true);
            m_stopRecordBtn->setEnabled(false);  // 재생 시작 전까지 비활성
            m_playBtn->setVisible(true);
            m_saveMidiBtn->setVisible(false);
            m_midiRecordModeLabel->setVisible(false);
            m_midiRecordModeCombo->setVisible(false);
            
            // P2P SAVE 버튼: 항상 표시, 항상 활성화 (세션 없으면 SAVE 시 자동 생성)
            m_saveP2PBtn->setVisible(true);
            m_saveP2PBtn->setEnabled(true);
            
            // P2P PLAY 버튼: 항상 활성화 (PLAY 시 테이블 데이터로 자동 SAVE 후 재생)
            m_playBtn->setEnabled(!m_isRecording && !m_isPlaying);
        } else {
            // MIDI 모드: 녹화방식 + REC, STOP, PLAY, SAVE 표시
            m_startRecordBtn->setVisible(true);
            m_startRecordBtn->setEnabled(true);
            m_stopRecordBtn->setVisible(true);
            m_stopRecordBtn->setEnabled(false);  // 녹화 시작 전까지 비활성
            m_playBtn->setVisible(true);
            m_saveP2PBtn->setVisible(false);
            // MIDI SAVE 버튼: 항상 표시, MIDI 세션이면 활성화
            m_saveMidiBtn->setVisible(true);
            m_saveMidiBtn->setEnabled(isMidi);
            // 녹화 방식: 항상 표시, MIDI 세션이면 활성화
            m_midiRecordModeLabel->setVisible(true);
            m_midiRecordModeCombo->setVisible(true);
            m_midiRecordModeCombo->setEnabled(isMidi);
            
            // 세션 데이터가 있으면 PLAY 버튼 활성화
            auto *session = m_sessionMgr->getSession(m_currentSessionId);
            bool hasData = false;
            if (session) {
                if (isMidi) {
                    for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
                        if (!it.value().isEmpty()) {
                            hasData = true;
                            break;
                        }
                    }
                } else {
                    for (auto it = session->p2pData.constBegin(); it != session->p2pData.constEnd(); ++it) {
                        if (!it.value().isEmpty()) {
                            hasData = true;
                            break;
                        }
                    }
                }
            }
            m_playBtn->setEnabled(hasData && !m_isRecording && !m_isPlaying);
        }

        // ── 모션 프리뷰 업데이트: 현재 세션의 모션 데이터 표시 ──
        if (m_motionPreview && m_axisModel) {
            auto *session = m_sessionMgr->getSession(m_currentSessionId);
            if (session) {
                // 기존 프리뷰 데이터 클리어
                m_motionPreview->clearAll();

                if (isMidi) {
                    // MIDI 세션: midiData를 프리뷰에 표시
                    bool hasMidiData = false;
                    for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
                        int axisNum = it.key();
                        const QVector<MidiSample> &samples = it.value();
                        
                        if (!samples.isEmpty()) {
                            hasMidiData = true;
                            
                            // 축 정보 찾기
                            QString axisName;
                            for (int i = 0; i < m_axisModel->count(); ++i) {
                                const auto &axis = m_axisModel->getAxis(i);
                                if (axis.axisNumber == axisNum) {
                                    axisName = axis.axisName;
                                    break;
                                }
                            }
                            
                            // MidiSample을 QPair<double, double>로 변환
                            QVector<QPair<double, double>> points;
                            for (const auto &sample : samples) {
                                points.append(qMakePair(sample.timestamp, sample.analogValue));
                            }
                            
                            // 프리뷰에 추가 (녹화 중과 동일한 표시 방식)
                            if (points.size() >= 2) {
                                m_motionPreview->setSessionData(axisNum, axisName, points);
                            }
                        }
                    }
                    
                    // MIDI 데이터가 없으면 프리뷰는 비어있음 (이미 clearAll 호출됨)
                } else {
                    // P2P 세션: p2pData를 프리뷰에 표시 (보간 곡선으로)
                    // 현재 선택된 보간 방식 설정
                    if (m_p2pInterpolationCombo) {
                        MotionPreviewWidget::InterpolationType interpType = static_cast<MotionPreviewWidget::InterpolationType>(
                            m_p2pInterpolationCombo->currentData().toInt());
                        m_motionPreview->setInterpolationType(interpType);
                    }
                    
                    bool hasP2PData = false;
                    for (auto it = session->p2pData.constBegin(); it != session->p2pData.constEnd(); ++it) {
                        int axisNum = it.key();
                        const QVector<EditingPoint> &points = it.value();
                        
                        if (!points.isEmpty()) {
                            hasP2PData = true;
                            
                            // 축 정보 찾기
                            QString axisName;
                            for (int i = 0; i < m_axisModel->count(); ++i) {
                                const auto &axis = m_axisModel->getAxis(i);
                                if (axis.axisNumber == axisNum) {
                                    axisName = axis.axisName;
                                    break;
                                }
                            }
                            
                            // EditingPoint를 QPair<double, double>로 변환
                            QVector<QPair<double, double>> previewPoints;
                            for (const auto &pt : points) {
                                previewPoints.append(qMakePair(pt.absoluteTime, pt.position));
                            }
                            
                            // 프리뷰에 추가 (P2P 데이터로 보간 곡선 표시)
                            if (previewPoints.size() >= 2) {
                                m_motionPreview->setP2PData(axisNum, axisName, previewPoints);
                            }
                        }
                    }
                    
                    // P2P 데이터가 없으면 프리뷰는 비어있음 (이미 clearAll 호출됨)
                }
                
                // ★ 세션의 axisEnabled 상태를 프리뷰에 반영 (축 토글 복원)
                for (auto eit = session->axisEnabled.constBegin(); eit != session->axisEnabled.constEnd(); ++eit) {
                    m_motionPreview->setAxisVisible(eit.key(), eit.value());
                }
                
                // 프리뷰 업데이트
                m_motionPreview->update();
            } else {
                // 세션을 찾을 수 없으면 프리뷰 비우기
                m_motionPreview->clearAll();
            }
        }
    }
}

void RecordingHubPage::onStartRecording()
{
    // MIDI 모드일 때 세션이 없으면 자동으로 생성
    int currentTabIndex = m_modeTab->currentIndex();
    bool isMidiMode = (currentTabIndex == 0);
    
    if (m_currentSessionId.isEmpty()) {
        if (isMidiMode && m_sessionMgr) {
            // MIDI 모드일 때 자동으로 세션 생성
            QString name = QString("MIDI_Session_%1").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
            m_currentSessionId = m_sessionMgr->createSession(name, RecordingMode::MIDI);
            refreshSessionList();
            // 생성된 세션을 선택 상태로 설정
            for (int i = 0; i < m_sessionList->count(); ++i) {
                const auto &sessions = m_sessionMgr->allSessions();
                if (i < sessions.size() && sessions[i].sessionId == m_currentSessionId) {
                    m_sessionList->setCurrentRow(i);
                    break;
                }
            }
            // 세션 선택 이벤트 발생 (저장 버튼 표시를 위해)
            onSessionSelected();
            
            // 세션 목록 변경 시그널 발생
            emit sessionListChanged();
        } else {
            QMessageBox::warning(this, "경고", "세션을 먼저 선택하세요.");
            return;
        }
    }

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    if (!session) return;

    // MIDI 모드: 새 레이어 / 덮어쓰기 / 병합 처리
    // 새 세션이거나 세션에 데이터가 없으면 항상 클리어
    bool hasExistingData = false;
    if (session->mode == RecordingMode::MIDI) {
        for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
            if (!it.value().isEmpty()) {
                hasExistingData = true;
                break;
            }
        }
    } else {
        for (auto it = session->p2pData.constBegin(); it != session->p2pData.constEnd(); ++it) {
            if (!it.value().isEmpty()) {
                hasExistingData = true;
                break;
            }
        }
    }
    
    bool clearPreviewData = !hasExistingData;  // 기존 데이터가 없으면 클리어
    m_currentRecordMethod = MidiRecordMethod::NewLayer;  // 기본값
    // 녹화 시작 시 덮어쓰기 활성 축 초기화 (세션별 독립성 보장)
    m_overwriteActiveAxes.clear();

    if (session->mode == RecordingMode::MIDI) {
        m_currentRecordMethod = static_cast<MidiRecordMethod>(m_midiRecordModeCombo->currentData().toInt());

        switch (m_currentRecordMethod) {
        case MidiRecordMethod::NewLayer:
            // 새 레이어: 기존 데이터가 있으면 클리어하고 다시 녹화
            if (hasExistingData) {
                session->midiData.clear();
                session->nextMidiLayer = 0;
                session->duration = 0.0;
                clearPreviewData = true;  // 프리뷰도 클리어
            }
            break;

        case MidiRecordMethod::Overwrite:
            // 덮어쓰기: 기존 데이터 보존 (움직인 축만 나중에 교체)
            // → 기존 그래프도 유지하여 이전 녹화 축의 곡선이 재생됨
            if (hasExistingData) {
                clearPreviewData = false;
            }
            break;
        }
    }

    m_isRecording = true;
    m_recordingElapsed = 0.0;
    m_startRecordBtn->setEnabled(false);
    m_stopRecordBtn->setEnabled(true);
    m_stopRecordBtn->setVisible(true);  // 녹화 중에는 정지 버튼 표시
    m_playBtn->setEnabled(false);  // 녹화 중에는 재생 불가
    m_midiRecordModeCombo->setEnabled(false);  // 녹화 중 모드 변경 방지
    // MIDI 모드이고 세션이 있으면 저장 버튼 표시 및 활성화
    if (isMidiMode && session->mode == RecordingMode::MIDI) {
        m_saveMidiBtn->setVisible(true);
        m_saveMidiBtn->setEnabled(true);
    }
    m_recordStatusLabel->setText(session->mode == RecordingMode::MIDI
        ? QString("녹화 중... [%1]").arg(m_midiRecordModeCombo->currentText())
        : "녹화 중...");
    m_recordStatusLabel->setStyleSheet("color: #F44336; font-size: 14px; font-weight: bold; padding: 4px;");

    // 모션 프리뷰 시작 (녹화 방식에 따라 기존 데이터 보존/삭제)
    // 새 세션이거나 기존 데이터가 없으면 항상 클리어하여 깨끗한 상태에서 시작
    if (m_motionPreview) {
        m_motionPreview->startRecording(clearPreviewData);
        // 녹화 시작 시 경과 시간 및 시간바 초기화
        m_motionPreview->setElapsed(0.0);
        m_motionPreview->setCurrentTime(0.0);
    }

    m_updateTimer->start();

    QString mode = (session->mode == RecordingMode::MIDI) ? "MIDI" : "P2P";
    if (m_engine) m_engine->startRecording(m_currentSessionId, mode);
    emit recordingStarted(m_currentSessionId);
}

void RecordingHubPage::onStopRecording()
{
    // 현재 탭 확인
    bool isP2PTab = (m_modeTab->currentIndex() == 1);
    
    // 재생 중이면 재생 정지
    if (m_isPlaying) {
        m_isPlaying = false;
        m_playbackTimer->stop();
        m_playBtn->setEnabled(true);
        // P2P 탭에서는 REC 버튼 숨김 유지
        if (!isP2PTab) {
            m_startRecordBtn->setEnabled(true);
        }
        m_recordStatusLabel->setText("재생 정지");
        m_recordStatusLabel->setStyleSheet("color: #FF9800; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // 재생 정지 시 엔진에 정지 명령
        if (m_engine) {
            m_engine->stopPlayback();
        }
        
        // ★ 모션 데이터 정리
        if (m_sessionMgr && !m_currentMotionId.isEmpty()) {
            m_sessionMgr->removeMotion(m_currentMotionId);
            m_currentMotionId.clear();
        }
        
        // 세션 duration 표시로 복원
        if (m_sessionMgr && !m_currentSessionId.isEmpty()) {
            auto *session = m_sessionMgr->getSession(m_currentSessionId);
            if (session && session->duration > 0) {
                int min = static_cast<int>(session->duration) / 60;
                int sec = static_cast<int>(session->duration) % 60;
                int tenth = static_cast<int>(session->duration * 10) % 10;
                m_recordTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
                m_recordTimerLabel->setStyleSheet("color: #4CAF50; font-size: 16px; font-family: monospace; padding: 2px;");
            } else {
                m_recordTimerLabel->setText("0:00.0");
                m_recordTimerLabel->setStyleSheet("color: #666; font-size: 16px; font-family: monospace; padding: 2px;");
            }
        }
        return;
    }
    
    // 녹화 중이면 녹화 정지
    m_isRecording = false;
    // P2P 탭에서는 REC 버튼 숨김 유지
    if (!isP2PTab) {
        m_startRecordBtn->setEnabled(true);
    }
    m_stopRecordBtn->setEnabled(false);
    m_stopRecordBtn->setVisible(true);
    m_midiRecordModeCombo->setEnabled(true);  // 녹화 완료 시 모드 선택 다시 활성화

    // 모션 프리뷰 정지 (마지막 상태 유지)
    m_motionPreview->stopRecording();

    // MIDI 모드인 경우 모션 프리뷰 데이터를 세션의 midiData로 변환하여 저장
    if (m_sessionMgr && !m_currentSessionId.isEmpty()) {
        auto *session = m_sessionMgr->getSession(m_currentSessionId);
        if (session && session->mode == RecordingMode::MIDI) {
            // 모션 프리뷰에서 모든 샘플 데이터 가져오기
            QMap<int, QVector<QPair<double, double>>> allSamples = m_motionPreview->getAllSamples();
            
            // 덮어쓰기 모드: 움직인 축만 midiData 교체, 안 움직인 축은 보존
            if (m_currentRecordMethod == MidiRecordMethod::Overwrite) {
                // 실제로 움직인 축(m_overwriteActiveAxes)의 기존 midiData만 클리어
                for (int axisNum : m_overwriteActiveAxes) {
                    session->midiData.remove(axisNum);
                }
            }
            
            // 현재 레이어 번호 가져오기
            int currentLayer = session->nextMidiLayer;
            if (m_currentRecordMethod == MidiRecordMethod::NewLayer) {
                // 새 레이어 모드: 새 세션에 저장하므로 레이어 0 사용
                currentLayer = 0;
            } else {
                // 덮어쓰기 모드: 기존 레이어 번호 사용 (또는 0)
                currentLayer = 0;  // 덮어쓰기는 레이어 0으로 저장
            }
            
            // 각 축의 샘플 데이터를 MidiSample로 변환하여 세션에 저장
            for (auto it = allSamples.constBegin(); it != allSamples.constEnd(); ++it) {
                int axisNum = it.key();
                const QVector<QPair<double, double>> &samples = it.value();
                
                // 덮어쓰기 모드: 움직인 축만 저장
                if (m_currentRecordMethod == MidiRecordMethod::Overwrite) {
                    if (!m_overwriteActiveAxes.contains(axisNum)) {
                        continue;  // 움직이지 않은 축은 건너뛰기
                    }
                }
                
                QVector<MidiSample> midiSamples;
                for (const auto &sample : samples) {
                    MidiSample midiSample;
                    midiSample.timestamp = sample.first;  // 시간 (초)
                    midiSample.analogValue = sample.second; // 위치 값
                    midiSample.channel = 0;  // MIDI 채널 (필요시 매핑 정보에서 가져올 수 있음)
                    midiSample.layer = currentLayer;
                    midiSamples.append(midiSample);
                }
                
                // 새 레이어 모드: 새 세션이므로 직접 할당
                // 덮어쓰기 모드: 교체
                session->midiData[axisNum] = midiSamples;
            }
            
            // 세션 duration 업데이트
            if (!allSamples.isEmpty()) {
                double maxTime = 0.0;
                for (const auto &samples : allSamples) {
                    if (!samples.isEmpty()) {
                        double lastTime = samples.last().first;
                        if (lastTime > maxTime) maxTime = lastTime;
                    }
                }
                session->duration = qMax(session->duration, maxTime);
            }
            
            // 녹화 완료 후 재생 가능하도록 PLAY 버튼 활성화
            bool hasData = false;
            for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
                if (!it.value().isEmpty()) {
                    hasData = true;
                    break;
                }
            }
            m_playBtn->setEnabled(hasData && !m_isPlaying);
            
            if (m_currentRecordMethod == MidiRecordMethod::Overwrite) {
                m_recordStatusLabel->setText(QString("녹화 완료 [덮어쓰기: %1개 축]").arg(m_overwriteActiveAxes.size()));
            } else {
                m_recordStatusLabel->setText("녹화 완료");
            }
        }
    }
    
    m_recordStatusLabel->setStyleSheet("color: #4CAF50; font-size: 14px; font-weight: bold; padding: 4px;");

    m_updateTimer->stop();
    m_overwriteActiveAxes.clear();

    if (m_engine) m_engine->stopRecording(m_currentSessionId);
    emit recordingStopped(m_currentSessionId);
}

void RecordingHubPage::onAddP2PPoint()
{
    if (!m_axisModel) return;

    // 헤더가 설정되지 않았으면 먼저 헤더 설정
    if (m_p2pPointTable->columnCount() == 0 || m_p2pPointTable->horizontalHeaderItem(0) == nullptr) {
        QStringList headers;
        headers << "NO" << "시간";
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            headers << QString("축%1").arg(axis.axisNumber);
        }
        m_p2pPointTable->setColumnCount(headers.size());
        m_p2pPointTable->setHorizontalHeaderLabels(headers);
    }

    // 표에 빈 행 추가
    int row = m_p2pPointTable->rowCount();
    m_p2pPointTable->insertRow(row);
    
    // 순서넘버 컬럼 (자동 증가, 읽기 전용)
    int orderNum = row + 1;
    QTableWidgetItem *orderItem = new QTableWidgetItem(QString::number(orderNum));
    orderItem->setFlags(orderItem->flags() & ~Qt::ItemIsEditable);  // 편집 불가
    orderItem->setTextAlignment(Qt::AlignCenter);
    m_p2pPointTable->setItem(row, 0, orderItem);
    
    // 시간 컬럼 (빈 칸으로 시작)
    QTableWidgetItem *timeItem = new QTableWidgetItem("");
    m_p2pPointTable->setItem(row, 1, timeItem);
    
    // 각 축의 위치 컬럼 (모두 빈 칸으로 시작)
    for (int i = 0; i < m_axisModel->count(); ++i) {
        int col = i + 2;  // NO(0), 시간(1) 다음부터
        m_p2pPointTable->setItem(row, col, new QTableWidgetItem(""));
    }
    
    // 새로 추가된 행의 시간 셀에 포커스
    m_p2pPointTable->setCurrentCell(row, 1);
    m_p2pPointTable->editItem(timeItem);
}

void RecordingHubPage::onRemoveP2PPoint()
{
    if (!m_axisModel) return;

    int row = m_p2pPointTable->currentRow();
    if (row < 0) return;

    // 세션이 있으면 세션 데이터도 삭제
    auto *session = (m_sessionMgr && !m_currentSessionId.isEmpty()) 
                    ? m_sessionMgr->getSession(m_currentSessionId) 
                    : nullptr;

    // 선택된 행의 시간 값 가져오기 (ms 단위로 표시되므로 초로 변환)
    QTableWidgetItem *timeItem = m_p2pPointTable->item(row, 1);  // 시간은 1번 컬럼
    if (timeItem) {
        bool ok;
        double timeMs = timeItem->text().toDouble(&ok);
        if (ok && session) {
            // ms를 초로 변환 (저장은 초 단위)
            double time = timeMs / 1000.0;

            // 해당 시간의 모든 축 데이터 삭제
            for (int i = 0; i < m_axisModel->count(); ++i) {
                const auto &axis = m_axisModel->getAxis(i);
                int axisNum = axis.axisNumber;
                
                if (session->p2pData.contains(axisNum)) {
                    auto &points = session->p2pData[axisNum];
                    for (int j = points.size() - 1; j >= 0; --j) {
                        if (qAbs(points[j].absoluteTime - time) < 0.001) {  // 시간이 같으면
                            points.removeAt(j);
                        }
                    }
                }
            }
        }
    }

    // 행 삭제
    m_p2pPointTable->removeRow(row);
    
    // 삭제 후 순서넘버 재설정
    for (int r = 0; r < m_p2pPointTable->rowCount(); ++r) {
        QTableWidgetItem *orderItem = m_p2pPointTable->item(r, 0);
        if (orderItem) {
            orderItem->setText(QString::number(r + 1));
        }
    }
}

void RecordingHubPage::onCaptureCurrentPosition()
{
    if (!m_axisModel) return;

    // 헤더가 설정되지 않았으면 먼저 헤더 설정
    if (m_p2pPointTable->columnCount() == 0 || m_p2pPointTable->horizontalHeaderItem(0) == nullptr) {
        QStringList headers;
        headers << "NO" << "시간";
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            headers << QString("축%1").arg(axis.axisNumber);
        }
        m_p2pPointTable->setColumnCount(headers.size());
        m_p2pPointTable->setHorizontalHeaderLabels(headers);
    }

    // 시그널 차단: setItem 시 cellChanged가 발생하여 테이블 정렬이
    // 중간에 일어나면 row 인덱스가 틀어져 축 위치값이 잘못된 행에 들어가는 버그 방지
    m_p2pPointTable->blockSignals(true);

    // 표에 새 행 추가
    int row = m_p2pPointTable->rowCount();
    m_p2pPointTable->insertRow(row);
    
    // 순서넘버 컬럼
    int orderNum = row + 1;
    QTableWidgetItem *orderItem = new QTableWidgetItem(QString::number(orderNum));
    orderItem->setFlags(orderItem->flags() & ~Qt::ItemIsEditable);
    orderItem->setTextAlignment(Qt::AlignCenter);
    m_p2pPointTable->setItem(row, 0, orderItem);
    
    // 시간 컬럼: 이전 행의 시간을 기준으로 자동 증가
    double nextTimeMs = 0.0;
    if (row > 0) {
        QTableWidgetItem *prevTimeItem = m_p2pPointTable->item(row - 1, 1);
        if (prevTimeItem && !prevTimeItem->text().trimmed().isEmpty()) {
            bool ok;
            double prevTimeMs = prevTimeItem->text().toDouble(&ok);
            if (ok) {
                nextTimeMs = prevTimeMs + 1000.0;  // 1초 간격
            }
        }
    }
    
    QTableWidgetItem *timeItem = new QTableWidgetItem(nextTimeMs > 0 ? QString::number(nextTimeMs, 'f', 0) : "");
    if (nextTimeMs > 0) {
        timeItem->setData(Qt::UserRole, QString::number(nextTimeMs / 1000.0, 'f', 6));
    }
    m_p2pPointTable->setItem(row, 1, timeItem);
    
    // 각 축의 현재 위치(각도)를 자동으로 채우기
    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        int axisNum = axis.axisNumber;
        int col = i + 2;
        
        double currentAngle = 0.0;
        if (m_motorStates.contains(axisNum)) {
            currentAngle = m_motorStates[axisNum].currentPosition;
        }
        
        QTableWidgetItem *angleItem = new QTableWidgetItem(QString::number(currentAngle, 'f', 3));
        m_p2pPointTable->setItem(row, col, angleItem);
    }
    
    // 시그널 차단 해제 후 데이터 저장 (셀 변경 이벤트 트리거)
    m_p2pPointTable->blockSignals(false);
    onP2PTableCellChanged(row, 1);
    
    // 다음 행으로 이동하여 계속 입력할 수 있도록
    m_p2pPointTable->setCurrentCell(row, 1);
    
    // 자동으로 그래프 업데이트
    if (m_p2pPointTable->rowCount() >= 2) {
        onPlotP2PGraph();
    }
}

void RecordingHubPage::onCaptureInitialPosition()
{
    if (!m_axisModel) return;

    // 헤더가 설정되지 않았으면 먼저 헤더 설정
    if (m_p2pPointTable->columnCount() == 0 || m_p2pPointTable->horizontalHeaderItem(0) == nullptr) {
        QStringList headers;
        headers << "NO" << "시간";
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            headers << QString("축%1").arg(axis.axisNumber);
        }
        m_p2pPointTable->setColumnCount(headers.size());
        m_p2pPointTable->setHorizontalHeaderLabels(headers);
    }

    // 시그널 차단: setItem 시 cellChanged가 발생하여 테이블 정렬이
    // 중간에 일어나면 row 인덱스가 틀어져 축 위치값이 잘못된 행에 들어가는 버그 방지
    m_p2pPointTable->blockSignals(true);

    // 표에 새 행 추가
    int row = m_p2pPointTable->rowCount();
    m_p2pPointTable->insertRow(row);
    
    // 순서넘버 컬럼
    int orderNum = row + 1;
    QTableWidgetItem *orderItem = new QTableWidgetItem(QString::number(orderNum));
    orderItem->setFlags(orderItem->flags() & ~Qt::ItemIsEditable);
    orderItem->setTextAlignment(Qt::AlignCenter);
    m_p2pPointTable->setItem(row, 0, orderItem);
    
    // 시간 컬럼: 이전 행의 시간을 기준으로 자동 증가
    double nextTimeMs = 0.0;
    if (row > 0) {
        QTableWidgetItem *prevTimeItem = m_p2pPointTable->item(row - 1, 1);
        if (prevTimeItem && !prevTimeItem->text().trimmed().isEmpty()) {
            bool ok;
            double prevTimeMs = prevTimeItem->text().toDouble(&ok);
            if (ok) {
                nextTimeMs = prevTimeMs + 1000.0;  // 1초 간격
            }
        }
    }
    
    QTableWidgetItem *timeItem = new QTableWidgetItem(nextTimeMs > 0 ? QString::number(nextTimeMs, 'f', 0) : "");
    if (nextTimeMs > 0) {
        timeItem->setData(Qt::UserRole, QString::number(nextTimeMs / 1000.0, 'f', 6));
    }
    m_p2pPointTable->setItem(row, 1, timeItem);
    
    // 각 축의 초기 위치(각도)를 자동으로 채우기
    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        int axisNum = axis.axisNumber;
        int col = i + 2;
        
        // 시스템에 저장된 초기위치 값 사용
        double initialAngle = axis.initialPosition;
        
        QTableWidgetItem *angleItem = new QTableWidgetItem(QString::number(initialAngle, 'f', 3));
        m_p2pPointTable->setItem(row, col, angleItem);
    }
    
    // 시그널 차단 해제 후 데이터 저장 (셀 변경 이벤트 트리거)
    m_p2pPointTable->blockSignals(false);
    onP2PTableCellChanged(row, 1);
    
    // 다음 행으로 이동하여 계속 입력할 수 있도록
    m_p2pPointTable->setCurrentCell(row, 1);
    
    // 자동으로 그래프 업데이트
    if (m_p2pPointTable->rowCount() >= 2) {
        onPlotP2PGraph();
    }
}

void RecordingHubPage::onP2PTableCellChanged(int row, int column)
{
    if (!m_axisModel || !m_p2pPointTable) return;

    // row 유효성 검사
    if (row < 0 || row >= m_p2pPointTable->rowCount()) return;

    // 세션이 없어도 표 편집은 가능하도록 수정
    auto *session = (m_sessionMgr && !m_currentSessionId.isEmpty()) 
                    ? m_sessionMgr->getSession(m_currentSessionId) 
                    : nullptr;

    QTableWidgetItem *item = m_p2pPointTable->item(row, column);
    if (!item) return;

    QString text = item->text().trimmed();

    // 순서넘버 컬럼 (column == 0)은 편집 불가
    if (column == 0) {
        return;
    }

    // 시간 컬럼 (column == 1)
    if (column == 1) {
        // 기존 시간 값 가져오기 (UserRole에서)
        QString oldTimeText = item->data(Qt::UserRole).toString();
        
        if (text.isEmpty()) {
            // 시간이 비어있으면 해당 행의 모든 데이터 삭제
            if (!oldTimeText.isEmpty()) {
                bool ok;
                double oldTime = oldTimeText.toDouble(&ok);
                if (ok) {
                    // 해당 시간의 모든 축 데이터 삭제 (세션이 있는 경우만)
                    if (session) {
                        for (int i = 0; i < m_axisModel->count(); ++i) {
                            const auto &axis = m_axisModel->getAxis(i);
                            int axisNum = axis.axisNumber;
                            
                            // originalP2PData에서 삭제
                            if (session->originalP2PData.contains(axisNum)) {
                                auto &points = session->originalP2PData[axisNum];
                                for (int j = points.size() - 1; j >= 0; --j) {
                                    if (qAbs(points[j].absoluteTime - oldTime) < 0.000001) {  // 초 단위 비교
                                        points.removeAt(j);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            // UserRole도 비우기
            item->setData(Qt::UserRole, QString());
            return;
        }

        bool timeOk;
        double newTimeMs = text.toDouble(&timeOk);
        if (!timeOk || newTimeMs < 0) {
            // 잘못된 시간 값이면 원래 값으로 복원
            if (!oldTimeText.isEmpty()) {
                // 원래 값도 ms로 변환해서 표시 (안전하게)
                bool oldOk;
                double oldTimeSec = oldTimeText.toDouble(&oldOk);
                if (oldOk) {
                    item->setText(QString::number(oldTimeSec * 1000.0, 'f', 0));
                } else {
                    item->setText("");
                }
            } else {
                item->setText("");
            }
            return;
        }
        
        // ms를 초로 변환 (저장은 초 단위)
        double newTime = newTimeMs / 1000.0;

        // 시간이 변경되었으면 기존 데이터 삭제 후 새 시간으로 업데이트
        if (!oldTimeText.isEmpty()) {
            bool oldTimeOk;
            double oldTime = oldTimeText.toDouble(&oldTimeOk);  // 초 단위
            if (oldTimeOk && qAbs(oldTime - newTime) > 0.000001) {  // 초 단위 비교
                // 기존 시간의 모든 축 데이터 삭제 (세션이 있는 경우만)
                if (session) {
                    for (int i = 0; i < m_axisModel->count(); ++i) {
                        const auto &axis = m_axisModel->getAxis(i);
                        int axisNum = axis.axisNumber;
                        
                        // originalP2PData에서 삭제
                        if (session->originalP2PData.contains(axisNum)) {
                            auto &points = session->originalP2PData[axisNum];
                            for (int j = points.size() - 1; j >= 0; --j) {
                                    if (qAbs(points[j].absoluteTime - oldTime) < 0.000001) {  // 초 단위 비교
                                        points.removeAt(j);
                                    }
                            }
                        }
                    }
                }
            }
        }

        // 새 시간으로 모든 축의 위치 데이터 업데이트
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            int axisNum = axis.axisNumber;
            int col = i + 2;  // 순서(0), 시간(1) 다음부터
            
            // col 유효성 검사
            if (col >= m_p2pPointTable->columnCount()) continue;
            
            QTableWidgetItem *posItem = m_p2pPointTable->item(row, col);
            if (posItem) {
                QString posText = posItem->text().trimmed();
                if (!posText.isEmpty()) {
                    bool posOk;
                    double pos = posText.toDouble(&posOk);
                    if (posOk) {
                        // 기존 포인트가 있으면 업데이트, 없으면 추가 (세션이 있는 경우만)
                        // originalP2PData에 저장 (표시/편집용)
                        if (session) {
                            bool found = false;
                            for (auto &pt : session->originalP2PData[axisNum]) {
                                if (qAbs(pt.absoluteTime - newTime) < 0.000001) {  // 초 단위 비교
                                    pt.position = pos;
                                    found = true;
                                    break;
                                }
                            }
                            if (!found) {
                                EditingPoint pt;
                                pt.absoluteTime = newTime;
                                pt.position = pos;
                                pt.torque = 0.0;
                                session->originalP2PData[axisNum].append(pt);
                                std::sort(session->originalP2PData[axisNum].begin(), session->originalP2PData[axisNum].end(),
                                          [](const EditingPoint &a, const EditingPoint &b) { return a.absoluteTime < b.absoluteTime; });
                            }
                        }
                    }
                }
            }
        }

        // 새 시간 값을 UserRole에 저장 (초 단위)
        item->setData(Qt::UserRole, QString::number(newTime, 'f', 6));
        
        // 시간 순으로 정렬 후 순서넘버 재설정 (숫자 비교로 정렬)
        // 중요: 정렬 중에는 cellChanged 시그널을 차단해야 함
        m_p2pPointTable->blockSignals(true);  // 시그널 차단 시작
        
        if (m_p2pPointTable->rowCount() > 0) {
            // 행 인덱스와 시간 값을 쌍으로 저장
            QList<QPair<int, double>> rowTimePairs;
            for (int r = 0; r < m_p2pPointTable->rowCount(); ++r) {
                QTableWidgetItem *timeItem = m_p2pPointTable->item(r, 1);
                if (timeItem) {
                    QString timeText = timeItem->text().trimmed();
                    if (!timeText.isEmpty()) {
                        bool ok;
                        double timeMs = timeText.toDouble(&ok);
                        if (ok) {
                            rowTimePairs.append(qMakePair(r, timeMs));
                        } else {
                            // 변환 실패한 행은 뒤로 (큰 값으로 처리)
                            rowTimePairs.append(qMakePair(r, std::numeric_limits<double>::max()));
                        }
                    } else {
                        // 빈 값은 뒤로 (큰 값으로 처리)
                        rowTimePairs.append(qMakePair(r, std::numeric_limits<double>::max()));
                    }
                } else {
                    rowTimePairs.append(qMakePair(r, std::numeric_limits<double>::max()));
                }
            }
            
            // 시간 값 기준으로 정렬
            std::sort(rowTimePairs.begin(), rowTimePairs.end(),
                      [](const QPair<int, double> &a, const QPair<int, double> &b) {
                          return a.second < b.second;
                      });
            
            // 정렬된 순서대로 행 재배치
            QList<QList<QTableWidgetItem*>> sortedRows;
            for (const auto &pair : rowTimePairs) {
                int oldRow = pair.first;
                QList<QTableWidgetItem*> rowItems;
                for (int col = 0; col < m_p2pPointTable->columnCount(); ++col) {
                    QTableWidgetItem *item = m_p2pPointTable->takeItem(oldRow, col);
                    rowItems.append(item);
                }
                sortedRows.append(rowItems);
            }
            
            // 테이블을 비우고 정렬된 행으로 다시 채우기
            m_p2pPointTable->setRowCount(0);
            for (const auto &rowItems : sortedRows) {
                int newRow = m_p2pPointTable->rowCount();
                m_p2pPointTable->insertRow(newRow);
                for (int col = 0; col < rowItems.size(); ++col) {
                    m_p2pPointTable->setItem(newRow, col, rowItems[col]);
                }
            }
            
            // 정렬 후 순서넘버 재설정
            for (int r = 0; r < m_p2pPointTable->rowCount(); ++r) {
                QTableWidgetItem *orderItem = m_p2pPointTable->item(r, 0);
                if (orderItem) {
                    orderItem->setText(QString::number(r + 1));
                }
            }
        }
        
        m_p2pPointTable->blockSignals(false);  // 시그널 차단 해제
        return;
    }

    // 위치 컬럼 (column > 1)
    int axisIdx = column - 2;  // 순서(0), 시간(1) 제외
    if (axisIdx < 0 || axisIdx >= m_axisModel->count()) return;

    const auto &axis = m_axisModel->getAxis(axisIdx);
    int axisNum = axis.axisNumber;

    // 시간 값 가져오기
    QTableWidgetItem *timeItem = m_p2pPointTable->item(row, 1);  // 시간은 1번 컬럼
    if (!timeItem) return;

    QString timeText = timeItem->text().trimmed();
    if (timeText.isEmpty()) {
        // 시간이 없으면 위치만 저장하지 않음
        return;
    }

    bool timeOk;
    double timeMs = timeText.toDouble(&timeOk);
    if (!timeOk || timeMs < 0) return;
    
    // ms를 초로 변환 (저장은 초 단위)
    double time = timeMs / 1000.0;

    if (text.isEmpty()) {
        // 위치가 비어있으면 해당 포인트 삭제 (세션이 있는 경우만)
        if (session && session->originalP2PData.contains(axisNum)) {
            auto &points = session->originalP2PData[axisNum];
            for (int j = points.size() - 1; j >= 0; --j) {
                if (qAbs(points[j].absoluteTime - time) < 0.000001) {  // 초 단위 비교
                    points.removeAt(j);
                }
            }
        }
        return;
    }

    bool posOk;
    double pos = text.toDouble(&posOk);
    if (!posOk) {
        // 잘못된 위치 값이면 원래 값으로 복원
        item->setText("");
        return;
    }

    // 기존 포인트가 있으면 업데이트, 없으면 추가 (세션이 있는 경우만)
    // originalP2PData에 저장 (표시/편집용)
    bool found = false;
    if (session && session->originalP2PData.contains(axisNum)) {
        for (auto &pt : session->originalP2PData[axisNum]) {
            if (qAbs(pt.absoluteTime - time) < 0.000001) {  // 초 단위 비교
                pt.position = pos;
                found = true;
                break;
            }
        }
    }

    if (!found && session) {
        EditingPoint pt;
        pt.absoluteTime = time;
        pt.position = pos;
        pt.torque = 0.0;
        session->originalP2PData[axisNum].append(pt);
        std::sort(session->originalP2PData[axisNum].begin(), session->originalP2PData[axisNum].end(),
                  [](const EditingPoint &a, const EditingPoint &b) { return a.absoluteTime < b.absoluteTime; });
    }
}

void RecordingHubPage::onPlotP2PGraph()
{
    if (!m_axisModel || !m_motionPreview) return;

    // 보간 방식 가져오기
    MotionPreviewWidget::InterpolationType interpType = MotionPreviewWidget::Cubic;  // 기본값
    if (m_p2pInterpolationCombo) {
        interpType = static_cast<MotionPreviewWidget::InterpolationType>(
            m_p2pInterpolationCombo->currentData().toInt());
    }
    m_motionPreview->setInterpolationType(interpType);

    // 기존 그래프 데이터 클리어
    m_motionPreview->clearAll();

    // 표에서 직접 데이터 읽기
    // 시간별로 정렬된 데이터 수집
    QMap<double, QMap<int, double>> timeAxisMap;  // 시간(초) -> (축번호 -> 각도)

    for (int row = 0; row < m_p2pPointTable->rowCount(); ++row) {
        // 시간 컬럼 읽기 (ms 단위)
        QTableWidgetItem *timeItem = m_p2pPointTable->item(row, 1);
        if (!timeItem) continue;
        
        QString timeText = timeItem->text().trimmed();
        if (timeText.isEmpty()) continue;
        
        bool timeOk;
        double timeMs = timeText.toDouble(&timeOk);
        if (!timeOk || timeMs < 0) continue;
        
        // ms를 초로 변환
        double time = timeMs / 1000.0;

        // 각 축의 위치(각도) 값 읽기
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            int axisNum = axis.axisNumber;
            int col = i + 2;  // NO(0), 시간(1) 다음부터
            
            QTableWidgetItem *posItem = m_p2pPointTable->item(row, col);
            if (!posItem) continue;
            
            QString posText = posItem->text().trimmed();
            if (posText.isEmpty()) continue;
            
            bool posOk;
            double angle = posText.toDouble(&posOk);  // 각도 값
            if (!posOk) continue;
            
            // 시간별로 축 데이터 저장
            timeAxisMap[time][axisNum] = angle;
        }
    }

    // 세션에 원본 데이터 저장 (그래프를 그릴 때 세션에 반영) - 세션이 있는 경우만
    // 표에서 직접 읽은 원본 포인트를 originalP2PData에 저장
    if (m_sessionMgr && !m_currentSessionId.isEmpty()) {
        auto *session = m_sessionMgr->getSession(m_currentSessionId);
        if (session) {
            // 기존 원본 P2P 데이터 클리어 (새 그래프로 교체)
            session->originalP2PData.clear();
            
            // 각 축별로 포인트 데이터를 세션에 저장
            for (int i = 0; i < m_axisModel->count(); ++i) {
                const auto &axis = m_axisModel->getAxis(i);
                int axisNum = axis.axisNumber;
                
                QVector<EditingPoint> sessionPoints;
                
                // 해당 축의 데이터만 수집 (시간 순으로)
                QList<double> sortedTimes = timeAxisMap.keys();
                std::sort(sortedTimes.begin(), sortedTimes.end());
                
                for (double time : sortedTimes) {
                    if (timeAxisMap[time].contains(axisNum)) {
                        EditingPoint pt;
                        pt.absoluteTime = time;
                        pt.position = timeAxisMap[time][axisNum];
                        pt.torque = 0.0;
                        sessionPoints.append(pt);
                    }
                }
                
                // 포인트가 있으면 세션에 저장 (원본 포인트만)
                if (!sessionPoints.isEmpty()) {
                    session->originalP2PData[axisNum] = sessionPoints;
                }
            }
        }
    }
    // 세션이 없어도 그래프는 그릴 수 있음 (표에서 직접 읽어서)

    // 각 축별로 포인트 데이터 구성 및 그래프에 추가
    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        int axisNum = axis.axisNumber;
        
        QVector<QPair<double, double>> points;  // (시간(초), 각도) - 샘플링된 모든 포인트
        QVector<QPair<double, double>> originalPoints;  // (시간(초), 각도) - 원본 포인트
        
        // 해당 축의 데이터만 수집 (시간 순으로)
        QList<double> sortedTimes = timeAxisMap.keys();
        std::sort(sortedTimes.begin(), sortedTimes.end());
        
        for (double time : sortedTimes) {
            if (timeAxisMap[time].contains(axisNum)) {
                double angle = timeAxisMap[time][axisNum];
                points.append(qMakePair(time, angle));
            }
        }
        
        // 세션에서 원본 포인트 가져오기
        if (m_sessionMgr && !m_currentSessionId.isEmpty()) {
            auto *session = m_sessionMgr->getSession(m_currentSessionId);
            if (session && session->originalP2PData.contains(axisNum)) {
                for (const auto &pt : session->originalP2PData[axisNum]) {
                    originalPoints.append(qMakePair(pt.absoluteTime, pt.position));
                }
            }
        }
        
        // 포인트가 2개 이상이면 그래프에 추가 (원본 포인트도 함께 전달)
        if (points.size() >= 2) {
            m_motionPreview->setP2PData(axisNum, axis.axisName, points, originalPoints);
        }
    }
    
    // 그래프 업데이트
    m_motionPreview->update();
}

void RecordingHubPage::onUpdateTimer()
{
    if (m_isRecording) {
        m_recordingElapsed += 0.03;  // 30ms 간격
        int min = static_cast<int>(m_recordingElapsed) / 60;
        int sec = static_cast<int>(m_recordingElapsed) % 60;
        int tenth = static_cast<int>(m_recordingElapsed * 10) % 10;
        m_recordTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));

        // ── 모션 프리뷰에 실시간 모터 위치 전달 ──
        m_motionPreview->setElapsed(m_recordingElapsed);
        if (m_axisModel) {
            for (int i = 0; i < m_axisModel->count(); ++i) {
                const auto &axis = m_axisModel->getAxis(i);
                if (!m_motorStates.contains(axis.axisNumber)) continue;

                // 덮어쓰기 모드: 실제로 움직인 축(활성 축)만 실시간 샘플 추가
                // → 안 움직인 축은 이전 녹화의 그래프가 그대로 유지됨
                // 단, 새 세션이거나 기존 데이터가 없으면 모든 축 녹화
                if (m_currentRecordMethod == MidiRecordMethod::Overwrite) {
                    // 세션에 기존 데이터가 있는지 확인
                    auto *session = m_sessionMgr ? m_sessionMgr->getSession(m_currentSessionId) : nullptr;
                    bool hasExistingData = false;
                    if (session && session->mode == RecordingMode::MIDI) {
                        hasExistingData = session->midiData.contains(axis.axisNumber) && 
                                         !session->midiData[axis.axisNumber].isEmpty();
                    }
                    
                    // 기존 데이터가 있고 아직 활성화되지 않은 축만 스킵
                    if (hasExistingData && !m_overwriteActiveAxes.contains(axis.axisNumber)) {
                        continue;  // 이전 녹화 데이터 보존 (건드리지 않음)
                    }
                }

                m_motionPreview->addSample(
                    axis.axisNumber,
                    axis.axisName,
                    m_motorStates[axis.axisNumber].currentPosition
                );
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

bool RecordingHubPage::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_p2pPointTable && event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);
        
        // Enter 키: 포인트 추가
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
            if (keyEvent->modifiers() == Qt::NoModifier) {
                onAddP2PPoint();
                return true;
            }
        }
        
        // Delete 키: 선택된 포인트 삭제
        if (keyEvent->key() == Qt::Key_Delete) {
            if (m_p2pPointTable->currentRow() >= 0) {
                onRemoveP2PPoint();
                return true;
            }
        }
    }
    
    return QWidget::eventFilter(obj, event);
}

// 보간 곡선에서 특정 시간의 위치를 계산하는 함수
double RecordingHubPage::interpolatePosition(
    const QVector<QPair<double, double>> &points,
    double time,
    MotionPreviewWidget::InterpolationType interpType)
{
    if (points.isEmpty()) return 0.0;
    if (points.size() == 1) return points[0].second;
    
    // 시간 범위 확인
    if (time <= points.first().first) return points.first().second;
    if (time >= points.last().first) return points.last().second;
    
    // 구간 찾기
    for (int i = 0; i < points.size() - 1; ++i) {
        double t0 = points[i].first;
        double t1 = points[i + 1].first;
        
        if (time >= t0 && time <= t1) {
            double p0 = points[i].second;
            double p1 = points[i + 1].second;
            
            if (qFuzzyCompare(t0, t1)) return p0;
            
            double ratio = (time - t0) / (t1 - t0);
            
            switch (interpType) {
            case MotionPreviewWidget::Linear:
                // 선형 보간
                return p0 + ratio * (p1 - p0);
                
            case MotionPreviewWidget::Quadratic: {
                // 2차 베지어 곡선
                if (i < points.size() - 2) {
                    double p2 = points[i + 2].second;
                    // 제어점: 중간점
                    double cp = (p0 + p1) * 0.5;
                    // 2차 베지어: (1-t)^2 * P0 + 2*(1-t)*t * CP + t^2 * P1
                    double t_val = ratio;
                    return (1 - t_val) * (1 - t_val) * p0 + 
                           2 * (1 - t_val) * t_val * cp + 
                           t_val * t_val * p1;
                } else {
                    return p0 + ratio * (p1 - p0);
                }
            }
            
            case MotionPreviewWidget::Cubic: {
                // 3차 Catmull-Rom → Cubic Bezier
                double p_prev = (i > 0) ? points[i - 1].second : p0;
                double p_next = (i + 2 < points.size()) ? points[i + 2].second : p1;
                
                // Catmull-Rom 제어점
                double cp1 = p0 + (p1 - p_prev) / 6.0;
                double cp2 = p1 - (p_next - p0) / 6.0;
                
                // 3차 베지어 곡선
                double t_val = ratio;
                double t2 = t_val * t_val;
                double t3 = t2 * t_val;
                double mt = 1 - t_val;
                double mt2 = mt * mt;
                double mt3 = mt2 * mt;
                
                return mt3 * p0 + 3 * mt2 * t_val * cp1 + 3 * mt * t2 * cp2 + t3 * p1;
            }
            
            case MotionPreviewWidget::Bezier: {
                // 베지어 곡선
                if (i < points.size() - 2) {
                    double p2 = points[i + 2].second;
                    
                    // 제어점 계산
                    double cp1 = p0 + (p1 - p0) * 0.33;
                    double cp2 = p1 - (p2 - p1) * 0.33;
                    
                    // 3차 베지어 곡선
                    double t_val = ratio;
                    double t2_val = t_val * t_val;
                    double t3_val = t2_val * t_val;
                    double mt = 1 - t_val;
                    double mt2 = mt * mt;
                    double mt3 = mt2 * mt;
                    
                    return mt3 * p0 + 3 * mt2 * t_val * cp1 + 3 * mt * t2_val * cp2 + t3_val * p1;
                } else {
                    return p0 + ratio * (p1 - p0);
                }
            }
            }
        }
    }
    
    return points.last().second;
}

// 보간 곡선을 샘플링하는 함수 (곡선의 모든 포인트 생성)
QVector<QPair<double, double>> RecordingHubPage::sampleInterpolatedCurve(
    const QVector<QPair<double, double>> &points,
    MotionPreviewWidget::InterpolationType interpType,
    double sampleInterval)
{
    QVector<QPair<double, double>> sampledPoints;
    
    if (points.isEmpty()) return sampledPoints;
    if (points.size() == 1) {
        sampledPoints.append(points[0]);
        return sampledPoints;
    }
    
    double startTime = points.first().first;
    double endTime = points.last().first;
    
    // 샘플링 간격으로 곡선을 따라 포인트 생성
    for (double t = startTime; t <= endTime; t += sampleInterval) {
        double pos = interpolatePosition(points, t, interpType);
        sampledPoints.append(qMakePair(t, pos));
    }
    
    // 마지막 포인트 보장
    if (sampledPoints.isEmpty() || sampledPoints.last().first < endTime) {
        sampledPoints.append(points.last());
    }
    
    return sampledPoints;
}

void RecordingHubPage::onSaveP2PData()
{
    if (!m_axisModel) {
        QMessageBox::warning(this, "경고", "축 정보가 없습니다.");
        return;
    }

    if (!m_sessionMgr) {
        QMessageBox::warning(this, "경고", "세션 관리자가 없습니다.");
        return;
    }

    if (!m_p2pPointTable) {
        QMessageBox::warning(this, "경고", "P2P 포인트 테이블이 없습니다.");
        return;
    }

    // 표에서 직접 데이터 읽기
    QMap<double, QMap<int, double>> timeAxisMap;  // 시간(초) -> (축번호 -> 각도)
    
    for (int row = 0; row < m_p2pPointTable->rowCount(); ++row) {
        QTableWidgetItem *timeItem = m_p2pPointTable->item(row, 1);
        if (!timeItem) continue;
        
        QString timeText = timeItem->text().trimmed();
        if (timeText.isEmpty()) continue;
        
        bool timeOk;
        double timeMs = timeText.toDouble(&timeOk);
        if (!timeOk || timeMs < 0) continue;
        
        double time = timeMs / 1000.0;  // ms를 초로 변환
        
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            int axisNum = axis.axisNumber;
            int col = i + 2;  // NO(0), 시간(1) 다음부터
            
            QTableWidgetItem *posItem = m_p2pPointTable->item(row, col);
            if (!posItem) continue;
            
            QString posText = posItem->text().trimmed();
            if (posText.isEmpty()) continue;
            
            bool posOk;
            double angle = posText.toDouble(&posOk);
            if (!posOk) continue;
            
            timeAxisMap[time][axisNum] = angle;
        }
    }
    
    // 데이터가 없으면 경고
    if (timeAxisMap.isEmpty()) {
        QMessageBox::information(this, "알림", "저장할 데이터가 없습니다. 포인트를 추가해주세요.");
        return;
    }

    // 세션이 없으면 자동으로 생성
    if (m_currentSessionId.isEmpty()) {
        QString sessionName = QString("P2P_Session_%1").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
        m_currentSessionId = m_sessionMgr->createSession(sessionName, RecordingMode::P2P);
        refreshSessionList();
        
        // 생성된 세션을 선택 상태로 설정 (세션 ID로 직접 찾기)
        const auto &sessions = m_sessionMgr->allSessions();
        for (int i = 0; i < m_sessionList->count(); ++i) {
            if (i < sessions.size() && sessions[i].sessionId == m_currentSessionId) {
                m_sessionList->setCurrentRow(i);
                // 세션 선택 이벤트 발생
                onSessionSelected();
                break;
            }
        }
        
        // 세션 목록 변경 시그널 발생
        emit sessionListChanged();
    }

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    if (!session) {
        QMessageBox::warning(this, "경고", "세션을 찾을 수 없습니다.");
        return;
    }

    // 세션의 P2P 데이터 클리어 후 새 데이터 저장
    session->p2pData.clear();
    session->originalP2PData.clear();  // 원본 데이터도 클리어
    
    // 현재 선택된 보간 방식 가져오기
    MotionPreviewWidget::InterpolationType interpType = MotionPreviewWidget::Cubic;  // 기본값
    if (m_p2pInterpolationCombo) {
        interpType = static_cast<MotionPreviewWidget::InterpolationType>(
            m_p2pInterpolationCombo->currentData().toInt());
    }
    
    // 시간 순으로 정렬
    QList<double> sortedTimes = timeAxisMap.keys();
    std::sort(sortedTimes.begin(), sortedTimes.end());
    
    // 각 축별로 포인트 데이터를 세션에 저장
    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        int axisNum = axis.axisNumber;
        
        // 원본 포인트 수집 (표에서 읽은 데이터)
        QVector<QPair<double, double>> originalPoints;  // (time, position)
        QVector<EditingPoint> originalEditingPoints;  // 원본 포인트를 EditingPoint로 변환
        
        for (double time : sortedTimes) {
            if (timeAxisMap[time].contains(axisNum)) {
                originalPoints.append(qMakePair(time, timeAxisMap[time][axisNum]));
                
                // 원본 포인트를 EditingPoint로 변환하여 저장
                EditingPoint originalPt;
                originalPt.absoluteTime = time;
                originalPt.position = timeAxisMap[time][axisNum];
                originalPt.torque = 0.0;
                originalEditingPoints.append(originalPt);
            }
        }
        
        // 원본 포인트가 없으면 스킵
        if (originalPoints.isEmpty()) {
            continue;
        }
        
        // 원본 포인트를 세션에 저장 (표시/편집용)
        session->originalP2PData[axisNum] = originalEditingPoints;
        
        // 보간 곡선을 샘플링해서 저장 (10ms 간격으로 샘플링)
        QVector<QPair<double, double>> sampledPoints = sampleInterpolatedCurve(
            originalPoints, interpType, 0.01);
        
        // 샘플링된 포인트를 EditingPoint로 변환하여 세션에 저장 (실행용)
        QVector<EditingPoint> sessionPoints;
        for (const auto &pt : sampledPoints) {
            EditingPoint editingPt;
            editingPt.absoluteTime = pt.first;
            editingPt.position = pt.second;
            editingPt.torque = 0.0;  // 기본값
            sessionPoints.append(editingPt);
        }
        
        // 포인트가 있으면 세션에 저장
        if (!sessionPoints.isEmpty()) {
            session->p2pData[axisNum] = sessionPoints;
        }
    }
    
    // 세션 duration 업데이트
    if (!sortedTimes.isEmpty()) {
        session->duration = sortedTimes.last();
    }

    // 저장 완료 메시지
    int totalPoints = 0;
    for (auto it = session->p2pData.constBegin(); it != session->p2pData.constEnd(); ++it) {
        totalPoints += it.value().size();
    }
    
    QMessageBox::information(this, "저장 완료", 
        QString("P2P 데이터가 세션에 저장되었습니다.\n세션 이름: %1\n포인트 수: %2개")
        .arg(session->sessionName)
        .arg(totalPoints));
    
    // 세션 리스트 갱신 (저장 후 항상 갱신하여 세션이 보이도록 보장)
    refreshSessionList();
    
    // 현재 세션을 선택 상태로 유지
    const auto &sessions = m_sessionMgr->allSessions();
    for (int i = 0; i < m_sessionList->count(); ++i) {
        if (i < sessions.size() && sessions[i].sessionId == m_currentSessionId) {
            m_sessionList->setCurrentRow(i);
            break;
        }
    }
    
    m_recordStatusLabel->setText("P2P 데이터 저장 완료");
    m_recordStatusLabel->setStyleSheet("color: #4CAF50; font-size: 14px; font-weight: bold; padding: 4px;");
    
    // PLAY 버튼 활성화
    m_playBtn->setEnabled(true);
    
    // 그래프 다시 그리기 (원본 포인트 포함)
    onPlotP2PGraph();
}

void RecordingHubPage::onSaveMidiData()
{
    if (!m_sessionMgr || m_currentSessionId.isEmpty()) {
        QMessageBox::warning(this, "경고", "세션을 먼저 선택하세요.");
        return;
    }

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    if (!session) {
        QMessageBox::warning(this, "경고", "세션을 찾을 수 없습니다.");
        return;
    }

    if (session->mode != RecordingMode::MIDI) {
        QMessageBox::warning(this, "경고", "MIDI 세션이 아닙니다.");
        return;
    }

    // 녹화 중이면 현재 모션 프리뷰 데이터를 세션에 저장
    if (m_isRecording && m_motionPreview) {
        // 모션 프리뷰에서 모든 샘플 데이터 가져오기
        QMap<int, QVector<QPair<double, double>>> allSamples = m_motionPreview->getAllSamples();
        
        if (allSamples.isEmpty()) {
            QMessageBox::information(this, "알림", "저장할 MIDI 데이터가 없습니다.");
            return;
        }
        
        // 새 레이어 모드: 무조건 새 세션 생성 후 저장
        if (m_currentRecordMethod == MidiRecordMethod::NewLayer) {
            QString newName = QString("MIDI_Session_%1").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
            QString newSessionId = m_sessionMgr->createSession(newName, RecordingMode::MIDI);
            auto *newSession = m_sessionMgr->getSession(newSessionId);
            if (!newSession) {
                QMessageBox::warning(this, "경고", "새 세션 생성에 실패했습니다.");
                return;
            }
            
            // 새 세션에 데이터 저장 (레이어 0)
            for (auto it = allSamples.constBegin(); it != allSamples.constEnd(); ++it) {
                int axisNum = it.key();
                const QVector<QPair<double, double>> &samples = it.value();
                
                QVector<MidiSample> midiSamples;
                for (const auto &sample : samples) {
                    MidiSample midiSample;
                    midiSample.timestamp = sample.first;
                    midiSample.analogValue = sample.second;
                    midiSample.channel = 0;
                    midiSample.layer = 0;
                    midiSamples.append(midiSample);
                }
                newSession->midiData[axisNum] = midiSamples;
            }
            
            // 새 세션 duration 업데이트
            double maxTime = 0.0;
            for (const auto &samples : allSamples) {
                if (!samples.isEmpty()) {
                    double lastTime = samples.last().first;
                    if (lastTime > maxTime) maxTime = lastTime;
                }
            }
            newSession->duration = maxTime;
            
            // 현재 세션을 새 세션으로 전환
            m_currentSessionId = newSessionId;
            session = newSession;
            
            refreshSessionList();
            // 생성된 세션을 자동으로 선택
            for (int i = 0; i < m_sessionList->count(); ++i) {
                const auto &sessions = m_sessionMgr->allSessions();
                if (i < sessions.size() && sessions[i].sessionId == m_currentSessionId) {
                    m_sessionList->setCurrentRow(i);
                    break;
                }
            }
            onSessionSelected();
            emit sessionListChanged();
        } else {
            // 덮어쓰기 모드: 움직인 축만 midiData 교체, 안 움직인 축은 보존
            if (m_currentRecordMethod == MidiRecordMethod::Overwrite) {
                for (int axisNum : m_overwriteActiveAxes) {
                    session->midiData.remove(axisNum);
                }
            }
            
            int currentLayer = 0;  // 덮어쓰기는 레이어 0으로 저장
            
            for (auto it = allSamples.constBegin(); it != allSamples.constEnd(); ++it) {
                int axisNum = it.key();
                const QVector<QPair<double, double>> &samples = it.value();
                
                if (m_currentRecordMethod == MidiRecordMethod::Overwrite) {
                    if (!m_overwriteActiveAxes.contains(axisNum)) {
                        continue;
                    }
                }
                
                QVector<MidiSample> midiSamples;
                for (const auto &sample : samples) {
                    MidiSample midiSample;
                    midiSample.timestamp = sample.first;
                    midiSample.analogValue = sample.second;
                    midiSample.channel = 0;
                    midiSample.layer = currentLayer;
                    midiSamples.append(midiSample);
                }
                session->midiData[axisNum] = midiSamples;
            }
            
            // 세션 duration 업데이트
            if (!allSamples.isEmpty()) {
                double maxTime = 0.0;
                for (const auto &samples : allSamples) {
                    if (!samples.isEmpty()) {
                        double lastTime = samples.last().first;
                        if (lastTime > maxTime) maxTime = lastTime;
                    }
                }
                session->duration = qMax(session->duration, maxTime);
            }
        }
        
        // 저장 완료 메시지
        int totalSamples = 0;
        for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
            totalSamples += it.value().size();
        }
        
        QMessageBox::information(this, "저장 완료", 
            QString("MIDI 데이터가 세션에 저장되었습니다.\n세션 이름: %1\n샘플 수: %2개")
            .arg(session->sessionName)
            .arg(totalSamples));
        
        m_recordStatusLabel->setText("저장 완료");
        m_recordStatusLabel->setStyleSheet("color: #4CAF50; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // PLAY 버튼 활성화
        m_playBtn->setEnabled(true);
        
        // 세션 리스트 갱신
        refreshSessionList();
        
        return;
    }
    
    // 녹화가 완료된 경우: 이미 저장된 데이터 확인
    bool hasData = false;
    for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
        if (!it.value().isEmpty()) {
            hasData = true;
            break;
        }
    }

    if (!hasData) {
        QMessageBox::information(this, "알림", "저장할 MIDI 데이터가 없습니다. 먼저 녹화를 완료하세요.");
        return;
    }

    // 저장 완료 메시지
    int totalSamples = 0;
    for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
        totalSamples += it.value().size();
    }
    
    QMessageBox::information(this, "저장 완료", 
        QString("MIDI 데이터가 세션에 저장되어 있습니다.\n세션 이름: %1\n샘플 수: %2개")
        .arg(session->sessionName)
        .arg(totalSamples));
    
    m_recordStatusLabel->setText("저장 완료");
    m_recordStatusLabel->setStyleSheet("color: #4CAF50; font-size: 14px; font-weight: bold; padding: 4px;");
}

void RecordingHubPage::onPlayRecording()
{
    // P2P 모드에서 세션이 없거나 데이터가 없으면 자동으로 SAVE(세션 생성 포함) 후 재생
    bool isP2PTab = (m_modeTab->currentIndex() == 1);
    
    if (isP2PTab && (m_currentSessionId.isEmpty() || !m_sessionMgr)) {
        // P2P 모드: 세션 없으면 자동으로 SAVE 실행 (SAVE 내부에서 세션 자동 생성)
        if (m_sessionMgr) {
            onSaveP2PData();
            // SAVE 후에도 세션이 없으면 (데이터 부족 등) 중단
            if (m_currentSessionId.isEmpty()) return;
        } else {
            QMessageBox::warning(this, "경고", "세션 관리자가 없습니다.");
            return;
        }
    } else if (!isP2PTab && (!m_sessionMgr || m_currentSessionId.isEmpty())) {
        QMessageBox::warning(this, "경고", "세션을 먼저 선택하세요.");
        return;
    }

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    if (!session) {
        QMessageBox::warning(this, "경고", "세션을 찾을 수 없습니다.");
        return;
    }

    // 세션 데이터 확인 (MIDI 또는 P2P)
    bool hasData = false;
    if (session->mode == RecordingMode::MIDI) {
        for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
            if (!it.value().isEmpty()) {
                hasData = true;
                break;
            }
        }
    } else {
        // P2P 모드: 세션에 데이터가 없으면 자동으로 SAVE 시도
        for (auto it = session->p2pData.constBegin(); it != session->p2pData.constEnd(); ++it) {
            if (!it.value().isEmpty()) {
                hasData = true;
                break;
            }
        }
        if (!hasData) {
            // 테이블에 데이터가 있을 수 있으므로 SAVE 시도
            onSaveP2PData();
            // SAVE 후 다시 세션 확인
            session = m_sessionMgr->getSession(m_currentSessionId);
            if (session) {
                for (auto it = session->p2pData.constBegin(); it != session->p2pData.constEnd(); ++it) {
                    if (!it.value().isEmpty()) {
                        hasData = true;
                        break;
                    }
                }
            }
        }
    }

    if (!hasData) {
        QMessageBox::information(this, "알림", "재생할 데이터가 없습니다. 포인트를 추가한 후 다시 시도해주세요.");
        return;
    }

    // 세션을 모션으로 변환
    MotionData motion;
    motion.motionId = QString("motion_%1").arg(session->sessionId);
    motion.motionName = session->sessionName;
    motion.sourceSessionId = session->sessionId;
    motion.createdAt = QDateTime::currentDateTime();
    motion.totalDuration = session->duration;
    motion.speedMultiplier = 1.0;

    // 세션 데이터를 모션 데이터로 변환
    // 프리뷰 범례에서 OFF된 축은 재생에서 제외됩니다.
    // 축 데이터를 완전히 삭제하려면 우클릭 → "축 데이터 삭제"를 사용하세요.
    if (session->mode == RecordingMode::MIDI) {
        // MIDI 데이터를 EditingPoint로 변환
        for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
            int axisNum = it.key();

            // ★ 비활성화(OFF)된 축은 모션 변환에서 제외
            if (!session->axisEnabled.value(axisNum, true))
                continue;

            const QVector<MidiSample> &samples = it.value();
            
            QVector<EditingPoint> points;
            for (const auto &sample : samples) {
                EditingPoint pt;
                pt.absoluteTime = sample.timestamp;
                pt.position = sample.analogValue;
                pt.torque = 0.0;  // MIDI 데이터에는 토크 정보가 없음
                points.append(pt);
            }
            
            // 시간 순으로 정렬
            std::sort(points.begin(), points.end(),
                      [](const EditingPoint &a, const EditingPoint &b) { 
                          return a.absoluteTime < b.absoluteTime; 
                      });
            
            if (!points.isEmpty()) {
                motion.axisMotions[axisNum] = points;
                motion.axisEnabled[axisNum] = true;
            }
        }
    } else {
        // P2P 데이터를 그대로 사용
        for (auto it = session->p2pData.constBegin(); it != session->p2pData.constEnd(); ++it) {
            // ★ 비활성화(OFF)된 축은 모션 변환에서 제외
            if (!session->axisEnabled.value(it.key(), true))
                continue;
            motion.axisMotions[it.key()] = it.value();
            motion.axisEnabled[it.key()] = true;
        }
    }

    // ★ 이전 재생 모션이 남아있으면 정리 (메모리 누적 방지)
    if (!m_currentMotionId.isEmpty() && m_sessionMgr) {
        m_sessionMgr->removeMotion(m_currentMotionId);
        m_currentMotionId.clear();
    }

    // 세션 관리자에 모션 추가 (임시 모션으로 저장)
    m_sessionMgr->addMotion(motion);
    
    // 재생 시작
    if (m_engine && m_sessionMgr) {
        m_isPlaying = true;
        m_currentMotionId = motion.motionId;
        m_playbackElapsed = 0.0;
        m_playbackDuration = motion.totalDuration;
        m_playBtn->setEnabled(false);
        m_startRecordBtn->setEnabled(false);
        m_stopRecordBtn->setEnabled(true);  // 재생 중에는 STOP 버튼 활성화
        m_recordStatusLabel->setText("재생 중...");
        m_recordStatusLabel->setStyleSheet("color: #2196F3; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // 재생 시작 시 타이머 레이블 초기화
        m_recordTimerLabel->setText("0:00.0");
        m_recordTimerLabel->setStyleSheet("color: #2196F3; font-size: 16px; font-family: monospace; padding: 2px;");
        
        // 재생 시작 전 모든 축 초기화
        if (m_axisModel) {
            for (int i = 0; i < m_axisModel->count(); ++i) {
                const auto &axis = m_axisModel->getAxis(i);
                int axisNum = axis.axisNumber;
                
                // 모션에 해당 축 데이터가 있는지 확인
                if (motion.axisMotions.contains(axisNum) && !motion.axisMotions[axisNum].isEmpty()) {
                    // 첫 위치 계산
                    const QVector<EditingPoint> &points = motion.axisMotions[axisNum];
                    double initialPosition = points.first().position;
                    
                    // 모터 상태 초기화
                    MotorState state;
                    state.axisNumber = axisNum;
                    state.currentPosition = initialPosition;
                    state.targetPosition = initialPosition;
                    state.currentVelocity = 0.0;
                    state.currentTorque = 0.0;
                    state.enabled = true;
                    state.controlMode = ControlMode::Position;
                    state.isMoving = false;
                    m_motorStates[axisNum] = state;
                    
                    // 초기 위치로 이동
                    double velocity = 30.0;
                    m_engine->moveAbsolute(axisNum, initialPosition, velocity);
                }
            }
        }
        
        // 재생 타이머 시작
        m_playbackTimer->start();
        
        // 시간바 초기화
        if (m_motionPreview) {
            m_motionPreview->setCurrentTime(0.0);
        }
        
        // 엔진에 재생 요청
        m_engine->startPlayback(motion.motionId);
    }
}

void RecordingHubPage::onSystemStateChanged(SystemState state)
{
    // 재생 중이었는데 Ready 상태로 변경되면 재생 완료로 간주
    if (m_isPlaying && state == SystemState::Ready) {
        m_isPlaying = false;
        m_playbackTimer->stop();
        m_playBtn->setEnabled(true);
        m_startRecordBtn->setEnabled(true);
        m_stopRecordBtn->setEnabled(false);
        m_recordStatusLabel->setText("재생 완료");
        m_recordStatusLabel->setStyleSheet("color: #4CAF50; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // ★ 모션 데이터 정리
        if (m_sessionMgr && !m_currentMotionId.isEmpty()) {
            m_sessionMgr->removeMotion(m_currentMotionId);
            m_currentMotionId.clear();
        }
        
        // 재생 완료 시 총 시간 표시로 복원
        if (m_sessionMgr && !m_currentSessionId.isEmpty()) {
            auto *session = m_sessionMgr->getSession(m_currentSessionId);
            if (session && session->duration > 0) {
                int min = static_cast<int>(session->duration) / 60;
                int sec = static_cast<int>(session->duration) % 60;
                int tenth = static_cast<int>(session->duration * 10) % 10;
                m_recordTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
                m_recordTimerLabel->setStyleSheet("color: #4CAF50; font-size: 16px; font-family: monospace; padding: 2px;");
            }
        }
        
        // 재생 완료 시 시간바를 마지막 위치로 이동
        if (m_motionPreview) {
            m_motionPreview->setCurrentTime(m_playbackDuration);
        }
    }
}

void RecordingHubPage::onPlaybackTimer()
{
    if (!m_isPlaying || !m_sessionMgr || m_currentMotionId.isEmpty()) {
        m_playbackTimer->stop();
        return;
    }
    
    // 재생 시간 업데이트
    m_playbackElapsed += 0.016;  // 약 16ms (60fps)
    
    // 재생 경과 시간을 레이블에 표시
    int min = static_cast<int>(m_playbackElapsed) / 60;
    int sec = static_cast<int>(m_playbackElapsed) % 60;
    int tenth = static_cast<int>(m_playbackElapsed * 10) % 10;
    m_recordTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
    m_recordTimerLabel->setStyleSheet("color: #2196F3; font-size: 16px; font-family: monospace; padding: 2px;");
    
    // 재생 완료 체크
    if (m_playbackElapsed >= m_playbackDuration) {
        m_playbackElapsed = m_playbackDuration;
        m_isPlaying = false;
        m_playbackTimer->stop();
        m_playBtn->setEnabled(true);
        // P2P 탭에서는 REC 버튼 숨김 유지
        if (m_modeTab->currentIndex() != 1) {
            m_startRecordBtn->setEnabled(true);
        }
        m_recordStatusLabel->setText("재생 완료");
        m_recordStatusLabel->setStyleSheet("color: #4CAF50; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // ★ 엔진 재생 상태 정리 (다음 재생을 위해 Ready로 복귀)
        if (m_engine) {
            m_engine->stopPlayback();
        }
        
        // ★ 이전 모션 데이터 정리 (메모리 누적 방지)
        if (m_sessionMgr && !m_currentMotionId.isEmpty()) {
            m_sessionMgr->removeMotion(m_currentMotionId);
            m_currentMotionId.clear();
        }
        
        // 재생 완료 시 총 시간 표시로 복원
        if (m_sessionMgr && !m_currentSessionId.isEmpty()) {
            auto *session = m_sessionMgr->getSession(m_currentSessionId);
            if (session && session->duration > 0) {
                int min = static_cast<int>(session->duration) / 60;
                int sec = static_cast<int>(session->duration) % 60;
                int tenth = static_cast<int>(session->duration * 10) % 10;
                m_recordTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
                m_recordTimerLabel->setStyleSheet("color: #4CAF50; font-size: 16px; font-family: monospace; padding: 2px;");
            }
        }
        
        if (m_motionPreview) {
            m_motionPreview->setCurrentTime(m_playbackDuration);
        }
        return;
    }
    
    // 시간바 업데이트
    if (m_motionPreview) {
        m_motionPreview->setCurrentTime(m_playbackElapsed);
    }
    
    // 모션 데이터 가져오기
    MotionData *motion = m_sessionMgr->getMotion(m_currentMotionId);
    if (!motion || !m_axisModel || !m_engine) return;
    
    // 각 축의 현재 시간 위치 계산 및 모터 제어
    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        int axisNum = axis.axisNumber;
        
        // 모션에 해당 축 데이터가 있는지 확인
        if (!motion->axisMotions.contains(axisNum)) {
            // 모션 데이터에 없는 축은 스킵
            continue;
        }
        
        const QVector<EditingPoint> &points = motion->axisMotions[axisNum];
        if (points.isEmpty()) {
            // 포인트가 없으면 스킵
            continue;
        }
        
        // ★ 비활성화(OFF)된 축은 재생 스킵
        if (!motion->axisEnabled.value(axisNum, true)) {
            continue;
        }
        
        // 현재 시간의 위치 계산 (보간)
        double targetPosition = MotionData::interpolatePosition(points, m_playbackElapsed);
        
        // 모터 상태 업데이트 및 엔진에 명령 전송
        // 재생 중에는 모든 축이 매 프레임마다 동시에 명령을 받아야 함
        double velocity = 30.0;  // 기본 속도 (deg/s)
        
        if (!m_motorStates.contains(axisNum)) {
            MotorState state;
            state.axisNumber = axisNum;
            state.currentPosition = targetPosition;
            state.targetPosition = targetPosition;
            state.currentVelocity = 0.0;
            state.currentTorque = 0.0;
            state.enabled = true;
            state.controlMode = ControlMode::Position;
            state.isMoving = true;
            m_motorStates[axisNum] = state;
            
            // 첫 위치 설정 시 엔진에 명령 전송
            m_engine->moveAbsolute(axisNum, targetPosition, velocity);
        } else {
            MotorState &state = m_motorStates[axisNum];
            double oldPosition = state.currentPosition;
            state.currentPosition = targetPosition;
            state.targetPosition = targetPosition;
            double positionDiff = qAbs(oldPosition - targetPosition);
            state.isMoving = (positionDiff > 0.0001);
            
            // 재생 중에는 모든 축이 동시에 움직여야 하므로
            // 위치가 변경되었을 때만 엔진에 명령 전송 (매우 작은 임계값 사용)
            // 0번 축이 자리를 유지하려고 하는 문제를 해결하기 위해
            // 재생 중에는 항상 명령을 보내도록 수정 (동시 움직임 보장)
            if (positionDiff > 0.000001 || m_playbackElapsed < 0.5) {
                // 위치가 변경되었거나 재생 시작 직후(0.5초 이내)에는 항상 명령 전송
                m_engine->moveAbsolute(axisNum, targetPosition, velocity);
            }
        }
        
        // 모터 상태 업데이트 신호 발생
        emit motorStateChanged(axisNum, m_motorStates[axisNum]);
        
        // XTouch 슬라이드 업데이트 (재생 중 모든 활성 축의 슬라이드가 데이터와 동일하게 움직임)
        if (m_xtouchWidget) {
            for (int ch = 0; ch < XTouchExtenderWidget::NUM_CHANNELS; ++ch) {
                const auto &chState = m_xtouchWidget->channelState(ch);
                if (chState.mappedAxis == axisNum) {
                    // 재생 중인 모터 위치를 슬라이드에 직접 동기화
                    m_xtouchWidget->setCurrentPosition(ch, targetPosition);
                    break;
                }
            }
        }
    }
    
    // 모션 프리뷰 업데이트
    if (m_motionPreview) {
        m_motionPreview->update();
    }
}

void RecordingHubPage::onJogSwitchToggled(bool checked)
{
    if (checked) {
        // 축 목록이 비어있으면 경고
        if (!m_jogAxisCombo || m_jogAxisCombo->count() == 0) {
            QMessageBox::warning(this, "경고", "사용 가능한 축이 없습니다.");
            m_jogSwitch->setChecked(false);
            return;
        }
        // 팝업 다이얼로그 표시
        m_jogDialog->exec();
    } else {
        // 스위치가 해제되면 다이얼로그 닫기
        if (m_jogDialog->isVisible()) {
            m_jogDialog->close();
        }
    }
}

void RecordingHubPage::onJogCW()
{
    if (!m_engine || !m_jogAxisCombo) return;
    
    int axisIndex = m_jogAxisCombo->currentIndex();
    if (axisIndex < 0) return;
    
    int axisNumber = m_jogAxisCombo->currentData().toInt();
    double speed = m_jogSpeedSpinBox->value();
    
    m_currentJogAxis = axisNumber;
    m_engine->jogCW(axisNumber, speed);
    
    // 시뮬레이션 시작
    m_currentJogDirection = JogDirection::CW;
    m_lastJogUpdateTime = QDateTime::currentMSecsSinceEpoch();
    
    // 모터 상태가 없으면 현재 위치로 초기화
    if (!m_motorStates.contains(axisNumber)) {
        MotorState state;
        state.axisNumber = axisNumber;
        // 현재 모터 상태가 있으면 그 위치 사용, 없으면 0.0
        state.currentPosition = 0.0;
        state.currentVelocity = 0.0;
        state.isMoving = false;
        m_motorStates[axisNumber] = state;
    }
    
    // 즉시 속도 설정
    MotorState &state = m_motorStates[axisNumber];
    state.currentVelocity = speed;
    state.isMoving = true;
    
    m_jogSimulationTimer->start();
}

void RecordingHubPage::onJogCCW()
{
    if (!m_engine || !m_jogAxisCombo) return;
    
    int axisIndex = m_jogAxisCombo->currentIndex();
    if (axisIndex < 0) return;
    
    int axisNumber = m_jogAxisCombo->currentData().toInt();
    double speed = m_jogSpeedSpinBox->value();
    
    m_currentJogAxis = axisNumber;
    m_engine->jogCCW(axisNumber, speed);
    
    // 시뮬레이션 시작
    m_currentJogDirection = JogDirection::CCW;
    m_lastJogUpdateTime = QDateTime::currentMSecsSinceEpoch();
    
    // 모터 상태가 없으면 현재 위치로 초기화
    if (!m_motorStates.contains(axisNumber)) {
        MotorState state;
        state.axisNumber = axisNumber;
        // 현재 모터 상태가 있으면 그 위치 사용, 없으면 0.0
        state.currentPosition = 0.0;
        state.currentVelocity = 0.0;
        state.isMoving = false;
        m_motorStates[axisNumber] = state;
    }
    
    // 즉시 속도 설정
    MotorState &state = m_motorStates[axisNumber];
    state.currentVelocity = speed;
    state.isMoving = true;
    
    m_jogSimulationTimer->start();
}

void RecordingHubPage::onJogStop()
{
    if (!m_engine || m_currentJogAxis < 0) return;
    
    m_engine->jogStop(m_currentJogAxis);
    
    // 시뮬레이션 정지
    m_currentJogDirection = JogDirection::None;
    m_jogSimulationTimer->stop();
    
    // 속도를 0으로 설정
    if (m_motorStates.contains(m_currentJogAxis)) {
        m_motorStates[m_currentJogAxis].currentVelocity = 0.0;
        m_motorStates[m_currentJogAxis].isMoving = false;
    }
    
    m_currentJogAxis = -1;
}

void RecordingHubPage::onJogSimulationTimer()
{
    if (m_currentJogAxis < 0 || m_currentJogDirection == JogDirection::None) {
        m_jogSimulationTimer->stop();
        return;
    }
    
    if (!m_motorStates.contains(m_currentJogAxis)) {
        m_jogSimulationTimer->stop();
        return;
    }
    
    qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
    qint64 deltaTime = currentTime - m_lastJogUpdateTime;
    
    // deltaTime이 0 이하이거나 너무 크면 (예: 시스템 시간 변경) 재설정
    if (deltaTime <= 0 || deltaTime > 1000) {
        m_lastJogUpdateTime = currentTime;
        return;
    }
    
    double velocity = m_jogSpeedSpinBox->value(); // deg/s
    double deltaTimeSeconds = deltaTime / 1000.0; // 초 단위로 변환
    double deltaPosition = velocity * deltaTimeSeconds; // 이동 거리 (deg)
    
    MotorState &state = m_motorStates[m_currentJogAxis];
    
    // 방향에 따라 위치 업데이트
    if (m_currentJogDirection == JogDirection::CW) {
        state.currentPosition += deltaPosition;
    } else if (m_currentJogDirection == JogDirection::CCW) {
        state.currentPosition -= deltaPosition;
    }
    
    state.currentVelocity = velocity;
    state.isMoving = true;
    
    // 축 설정에서 리미트 체크
    if (m_axisModel) {
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            if (axis.axisNumber == m_currentJogAxis) {
                // 리미트 체크
                if (axis.limitMin < axis.limitMax) {
                    if (state.currentPosition <= axis.limitMin && m_currentJogDirection == JogDirection::CCW) {
                        state.currentPosition = axis.limitMin;
                        state.currentVelocity = 0.0;
                        state.isMoving = false;
                        m_currentJogDirection = JogDirection::None;
                        m_jogSimulationTimer->stop();
                        m_engine->jogStop(m_currentJogAxis);
                    } else if (state.currentPosition >= axis.limitMax && m_currentJogDirection == JogDirection::CW) {
                        state.currentPosition = axis.limitMax;
                        state.currentVelocity = 0.0;
                        state.isMoving = false;
                        m_currentJogDirection = JogDirection::None;
                        m_jogSimulationTimer->stop();
                        m_engine->jogStop(m_currentJogAxis);
                    }
                }
                break;
            }
        }
    }
    
    m_lastJogUpdateTime = currentTime;
    
    // 모터 상태 업데이트 - EngineClient의 시그널을 발생시켜 다른 컴포넌트에 알림
    // MainWindow의 onMotorStateUpdated가 호출되어 AxisStatusPanel 등에 반영됨
    if (m_engine) {
        // EngineClient의 motorStateUpdated 시그널을 직접 발생시킬 수 없으므로
        // 시뮬레이션 상태를 EngineClient에도 반영하고 시그널 발생
        // 하지만 EngineClient의 시그널은 private이므로, 대신 updateMotorState를 호출
        // 단, updateMotorState는 조그운전 중에는 무시하도록 수정했으므로
        // 여기서는 직접 시그널을 발생시켜야 함
        
        // 임시로 updateMotorState를 호출하지 않고, 대신 motorStateChanged 시그널 발생
        emit motorStateChanged(m_currentJogAxis, state);
    }
}

// ═══════════════════════════════════════════════════════════════
//  스크럽 이동 (그래프 드래그로 모터 위치 이동 — MIDI/P2P 공통)
// ═══════════════════════════════════════════════════════════════

void RecordingHubPage::onScrubSwitchToggled(bool checked)
{
    if (!m_motionPreview) return;

    m_motionPreview->setScrubEnabled(checked);

    if (checked) {
        // 재생/녹화 중이면 스크럽 불가
        if (m_isPlaying || m_isRecording) {
            m_scrubSwitch->setChecked(false);
            QMessageBox::information(this, "알림", "재생/녹화 중에는 스크럽 이동을 사용할 수 없습니다.");
            return;
        }

        bool isP2PMode = (m_modeTab->currentIndex() == 1);

        if (isP2PMode) {
            // ── P2P 모드: 테이블 데이터로 그래프 준비 ──
            if (m_p2pPointTable->rowCount() < 2) {
                m_scrubSwitch->setChecked(false);
                QMessageBox::information(this, "알림", "P2P 포인트가 2개 이상 있어야 스크럽 이동을 사용할 수 있습니다.");
                return;
            }
            onPlotP2PGraph();
        } else {
            // ── MIDI 모드: 세션의 MIDI 데이터를 프리뷰에 로드 ──
            if (!m_sessionMgr || m_currentSessionId.isEmpty()) {
                m_scrubSwitch->setChecked(false);
                QMessageBox::information(this, "알림", "세션을 먼저 선택하세요.");
                return;
            }
            auto *session = m_sessionMgr->getSession(m_currentSessionId);
            if (!session) {
                m_scrubSwitch->setChecked(false);
                return;
            }

            // MIDI 데이터 존재 여부 확인
            bool hasMidiData = false;
            for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
                if (it.value().size() >= 2) { hasMidiData = true; break; }
            }
            if (!hasMidiData) {
                m_scrubSwitch->setChecked(false);
                QMessageBox::information(this, "알림", "MIDI 녹화 데이터가 있어야 스크럽 이동을 사용할 수 있습니다.\n먼저 MIDI 녹화를 진행하세요.");
                return;
            }

            // MIDI 데이터를 모션 프리뷰에 로드 (세션 선택 시와 동일)
            m_motionPreview->clearAll();
            for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
                int axisNum = it.key();
                const QVector<MidiSample> &samples = it.value();
                if (samples.isEmpty()) continue;

                QString axisName;
                if (m_axisModel) {
                    for (int i = 0; i < m_axisModel->count(); ++i) {
                        const auto &axis = m_axisModel->getAxis(i);
                        if (axis.axisNumber == axisNum) {
                            axisName = axis.axisName;
                            break;
                        }
                    }
                }

                QVector<QPair<double, double>> points;
                for (const auto &sample : samples) {
                    points.append(qMakePair(sample.timestamp, sample.analogValue));
                }
                if (points.size() >= 2) {
                    m_motionPreview->setSessionData(axisNum, axisName, points);
                }
            }
            m_motionPreview->update();
        }

        m_recordStatusLabel->setText("스크럽 모드\n그래프를 드래그하세요");
        m_recordStatusLabel->setStyleSheet("color: #1976D2; font-size: 11px; font-weight: bold; padding: 4px;");
    } else {
        // 스크럽 모드 OFF
        m_isScrubbing = false;
        m_recordStatusLabel->setText("대기 중...");
        m_recordStatusLabel->setStyleSheet("color: #888; font-size: 14px; padding: 4px;");
    }
}

void RecordingHubPage::onScrubStarted()
{
    m_isScrubbing = true;

    // 재생/녹화 중이면 무시
    if (m_isPlaying || m_isRecording) return;

    m_recordStatusLabel->setText("스크럽 이동 중...");
    m_recordStatusLabel->setStyleSheet("color: #2196F3; font-size: 11px; font-weight: bold; padding: 4px;");
}

void RecordingHubPage::onScrubFinished()
{
    m_isScrubbing = false;

    if (m_scrubSwitch && m_scrubSwitch->isChecked()) {
        m_recordStatusLabel->setText("스크럽 모드\n그래프를 드래그하세요");
        m_recordStatusLabel->setStyleSheet("color: #1976D2; font-size: 11px; font-weight: bold; padding: 4px;");
    }
}

void RecordingHubPage::onScrubTimeDragged(double time)
{
    if (!m_isScrubbing || m_isPlaying || m_isRecording) return;
    if (!m_axisModel || !m_engine || !m_motionPreview) return;

    // 보간 방식 결정: P2P 모드는 사용자 선택, MIDI 모드는 Linear (밀집 샘플)
    bool isP2PMode = (m_modeTab->currentIndex() == 1);
    MotionPreviewWidget::InterpolationType interpType = MotionPreviewWidget::Linear;  // MIDI 기본값
    if (isP2PMode && m_p2pInterpolationCombo) {
        interpType = static_cast<MotionPreviewWidget::InterpolationType>(
            m_p2pInterpolationCombo->currentData().toInt());
    }

    // 모션 프리뷰에서 각 축의 샘플 데이터 가져오기
    QMap<int, QVector<QPair<double, double>>> allSamples = m_motionPreview->getAllSamples();

    // 각 축에 대해 현재 시간의 위치를 계산하고 모터 이동
    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        int axisNum = axis.axisNumber;

        if (!allSamples.contains(axisNum)) continue;

        const QVector<QPair<double, double>> &points = allSamples[axisNum];
        if (points.size() < 2) continue;

        // 보간을 사용하여 현재 시간의 위치 계산
        double targetPosition = interpolatePosition(points, time, interpType);

        // 모터 상태 업데이트
        MotorState state;
        if (m_motorStates.contains(axisNum)) {
            state = m_motorStates[axisNum];
        } else {
            state.axisNumber = axisNum;
            state.enabled = true;
            state.controlMode = ControlMode::Position;
        }

        double oldPosition = state.currentPosition;
        state.currentPosition = targetPosition;
        state.targetPosition = targetPosition;
        state.isMoving = (qAbs(oldPosition - targetPosition) > 0.0001);
        state.currentVelocity = 30.0;
        m_motorStates[axisNum] = state;

        // 엔진에 이동 명령 전송
        double velocity = 30.0;  // deg/s
        m_engine->moveAbsolute(axisNum, targetPosition, velocity);

        // 모터 상태 변경 시그널 발생
        emit motorStateChanged(axisNum, state);
    }

    // 시간 표시 업데이트
    int min = static_cast<int>(time) / 60;
    int sec = static_cast<int>(time) % 60;
    int tenth = static_cast<int>(time * 10) % 10;
    m_recordTimerLabel->setText(QString("%1:%2.%3")
        .arg(min, 2, 10, QChar('0'))
        .arg(sec, 2, 10, QChar('0'))
        .arg(tenth));
    m_recordTimerLabel->setStyleSheet("color: #2196F3; font-size: 16px; font-family: monospace; padding: 2px;");
}
