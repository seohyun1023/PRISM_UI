#include "OperationSettingsPage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QScrollArea>
#include <QJsonObject>
#include <QJsonArray>
#include <QInputDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QUuid>
#include <QDateTime>
#include <algorithm>

// OperationSettings JSON
QJsonObject OperationSettings::toJson() const
{
    QJsonObject obj;
    obj["operationMode"] = static_cast<int>(operationMode);
    obj["playbackOrder"] = static_cast<int>(playbackOrder);
    obj["motionDelay"] = motionDelay;
    obj["repeatMode"] = static_cast<int>(repeatMode);
    obj["repeatCount"] = repeatCount;
    return obj;
}

OperationSettings OperationSettings::fromJson(const QJsonObject &json)
{
    OperationSettings s;
    s.operationMode = static_cast<OperationMode>(json["operationMode"].toInt(0));
    s.playbackOrder = static_cast<PlaybackOrder>(json["playbackOrder"].toInt(0));
    s.motionDelay = json["motionDelay"].toDouble(1.0);
    s.repeatMode = static_cast<RepeatMode>(json["repeatMode"].toInt(0));
    s.repeatCount = json["repeatCount"].toInt(1);
    return s;
}

OperationSettingsPage::OperationSettingsPage(EngineClient *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
    , m_sessionMgr(nullptr)
    , m_axisModel(nullptr)
    , m_operationModeGroup(nullptr)
    , m_operationModeGroupBtn(nullptr)
    , m_manualModeRadio(nullptr)
    , m_automaticModeRadio(nullptr)
    , m_statusGroup(nullptr)
    , m_systemStatusLabel(nullptr)
    , m_modeLabel(nullptr)
    , m_playlistStatusLabel(nullptr)
    , m_currentMotionLabel(nullptr)
    , m_loopLabel(nullptr)
    , m_readyCondition1(nullptr)
    , m_readyCondition2(nullptr)
    , m_readyCondition3(nullptr)
    , m_readyMessage(nullptr)
    , m_playlistGroup(nullptr)
    , m_playlistList(nullptr)
    , m_addMotionBtn(nullptr)
    , m_removeMotionBtn(nullptr)
    , m_moveUpBtn(nullptr)
    , m_moveDownBtn(nullptr)
    , m_playbackOrderCombo(nullptr)
    , m_motionDelaySpin(nullptr)
    , m_repeatGroup(nullptr)
    , m_repeatModeGroupBtn(nullptr)
    , m_repeatOnceRadio(nullptr)
    , m_repeatCountRadio(nullptr)
    , m_repeatCountSpin(nullptr)
    , m_repeatInfiniteRadio(nullptr)
    , m_executionConditionGroup(nullptr)
    , m_executionConditionText(nullptr)
    , m_playBtn(nullptr)
    , m_stopBtn(nullptr)
    , m_playbackStatusLabel(nullptr)
    , m_playbackTimerLabel(nullptr)
    , m_playbackTimer(nullptr)
    , m_statusUpdateTimer(nullptr)
    , m_isPlaying(false)
    , m_isPaused(false)
    , m_currentPlaylistIndex(-1)
    , m_currentMotionElapsed(0.0)
    , m_currentMotionDuration(0.0)
    , m_playbackElapsed(0.0)
    , m_playbackDuration(0.0)
    , m_currentLoop(1)
    , m_totalLoops(1)
    , m_noFatalError(true)
    , m_allAxesAtHome(true)
    , m_initComplete(false)
{
    setupUi();
    loadSettingsToForm(m_settings);
    
    // 타이머 설정
    m_playbackTimer = new QTimer(this);
    m_playbackTimer->setInterval(100); // 100ms마다 업데이트
    connect(m_playbackTimer, &QTimer::timeout, this, &OperationSettingsPage::updatePlaybackStatus);
    connect(m_playbackTimer, &QTimer::timeout, this, &OperationSettingsPage::updatePreviewPlayback);
    
    m_statusUpdateTimer = new QTimer(this);
    m_statusUpdateTimer->setInterval(500); // 500ms마다 상태 업데이트
    connect(m_statusUpdateTimer, &QTimer::timeout, this, &OperationSettingsPage::checkReadyConditions);
    m_statusUpdateTimer->start();
    
    // 초기 상태 설정
    updateSystemStatus("NOT READY", "MANUAL", "Stopped", "-", 1);
    updateReadyConditions(true, true, false);
    
    // 재생 버튼 초기 상태 설정
    if (m_playBtn) {
        m_playBtn->setEnabled(false);  // 플레이리스트가 비어있으므로 비활성화
    }
}

void OperationSettingsPage::setSessionManager(SessionManager *sessionMgr)
{
    m_sessionMgr = sessionMgr;
}

void OperationSettingsPage::setAxisModel(AxisConfigModel *axisModel)
{
    m_axisModel = axisModel;
}

OperationSettings OperationSettingsPage::currentSettings() const
{
    return m_settings;
}

void OperationSettingsPage::setSettings(const OperationSettings &settings)
{
    m_settings = settings;
    loadSettingsToForm(settings);
}

void OperationSettingsPage::addMotionToPlaylist(const QString &motionId)
{
    if (!m_sessionMgr) return;
    
    MotionData *motion = m_sessionMgr->getMotion(motionId);
    if (!motion) return;
    
    PlaylistItem item;
    item.motionId = motionId;
    item.motionName = motion->motionName;
    item.duration = motion->totalDuration;
    
    m_playlist.append(item);
    updatePlaylistDisplay();
    emit playlistChanged();
}

void OperationSettingsPage::removeMotionFromPlaylist(int index)
{
    if (index < 0 || index >= m_playlist.size()) return;
    
    m_playlist.removeAt(index);
    updatePlaylistDisplay();
    emit playlistChanged();
}

void OperationSettingsPage::clearPlaylist()
{
    m_playlist.clear();
    updatePlaylistDisplay();
    emit playlistChanged();
}

QVector<PlaylistItem> OperationSettingsPage::getPlaylist() const
{
    return m_playlist;
}

void OperationSettingsPage::updateSystemStatus(const QString &systemStatus, const QString &mode,
                                              const QString &playlistStatus, const QString &currentMotion, int loop)
{
    if (m_systemStatusLabel) {
        m_systemStatusLabel->setText(QString("System: %1").arg(systemStatus));
        if (systemStatus == "NOT READY") {
            m_systemStatusLabel->setStyleSheet("color: #f44336;");
        } else {
            m_systemStatusLabel->setStyleSheet("color: #4CAF50;");
        }
    }
    if (m_modeLabel) m_modeLabel->setText(QString("Mode: %1").arg(mode));
    if (m_playlistStatusLabel) m_playlistStatusLabel->setText(QString("Playlist: %1").arg(playlistStatus));
    if (m_currentMotionLabel) m_currentMotionLabel->setText(QString("Current Motion: %1").arg(currentMotion));
    if (m_loopLabel) m_loopLabel->setText(QString("Loop: %1").arg(loop));
}

void OperationSettingsPage::updateReadyConditions(bool noFatalError, bool allAxesAtHome, bool initComplete)
{
    m_noFatalError = noFatalError;
    m_allAxesAtHome = allAxesAtHome;
    m_initComplete = initComplete;
    
    if (m_readyCondition1) {
        m_readyCondition1->setText(QString("- Fatal 수준 에러 없음: %1").arg(noFatalError ? "✓" : "X"));
        m_readyCondition1->setStyleSheet(noFatalError ? "color: #4CAF50;" : "color: #f44336;");
    }
    if (m_readyCondition2) {
        m_readyCondition2->setText(QString("- 모든 축 = 초기 위치: %1").arg(allAxesAtHome ? "✓" : "X"));
        m_readyCondition2->setStyleSheet(allAxesAtHome ? "color: #4CAF50;" : "color: #f44336;");
    }
    if (m_readyCondition3) {
        m_readyCondition3->setText(QString("- 초기화 완료: %1").arg(initComplete ? "✓" : "X"));
        m_readyCondition3->setStyleSheet(initComplete ? "color: #4CAF50;" : "color: #f44336;");
    }
    
    if (m_readyMessage) {
        if (!initComplete) {
            m_readyMessage->setText("시스템 초기화가 완료되지 않았습니다");
            m_readyMessage->setStyleSheet("color: #f44336;");
        } else if (!allAxesAtHome) {
            m_readyMessage->setText("모든 축이 초기 위치에 있지 않습니다");
            m_readyMessage->setStyleSheet("color: #f44336;");
        } else if (!noFatalError) {
            m_readyMessage->setText("Fatal 수준 에러가 있습니다");
            m_readyMessage->setStyleSheet("color: #f44336;");
        } else {
            m_readyMessage->setText("");
        }
    }
}

void OperationSettingsPage::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(12);
    
    // 스타일 정의
    QString groupStyle =
        "QGroupBox { color: #ccc; border: 1px solid #555; border-radius: 4px; margin-top: 8px; padding-top: 16px; font-weight: bold; }"
        "QGroupBox::title { subcontrol-origin: margin; padding: 0 6px; }";
    QString spinStyle = "QDoubleSpinBox, QSpinBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }";
    QString comboStyle = "QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }";
    QString radioStyle = "QRadioButton { color: #ccc; }";
    QString listStyle = "QListWidget { background: #2a2a2a; color: #eee; border: 1px solid #555; border-radius: 3px; }";
    QString btnStyle = 
        "QPushButton { background: #444; color: white; font-weight: bold; padding: 6px 12px; border-radius: 3px; }"
        "QPushButton:hover { background: #555; }"
        "QPushButton:disabled { background: #333; color: #666; }";
    
    // 상단: 모션 프리뷰
    auto *previewGroup = new QGroupBox("모션 프리뷰", this);
    previewGroup->setStyleSheet(groupStyle);
    auto *previewLayout = new QVBoxLayout(previewGroup);
    previewLayout->setContentsMargins(8, 8, 8, 8);
    previewLayout->setSpacing(4);
    m_motionPreview = new MotionPreviewWidget(this);
    m_motionPreview->setMinimumHeight(200);
    m_motionPreview->setMaximumHeight(250);
    m_motionPreview->setVisibleDuration(10.0);
    previewLayout->addWidget(m_motionPreview);
    
    // 프리뷰 하단 안내 문구
    auto *previewHint = new QLabel("CTRL+스크롤: Y축 확대 | SHIFT+스크롤: 좌우 이동 | 스크롤: X축 확대", this);
    previewHint->setStyleSheet("color: #888; font-size: 10px; padding: 2px;");
    previewHint->setWordWrap(true);
    previewLayout->addWidget(previewHint);
    
    // 재생 컨트롤
    auto *playbackControlLayout = new QHBoxLayout();
    playbackControlLayout->setSpacing(8);
    
    m_playbackStatusLabel = new QLabel("대기 중", this);
    m_playbackStatusLabel->setStyleSheet("color: #aaa; font-size: 12px; font-weight: bold; padding: 2px;");
    playbackControlLayout->addWidget(m_playbackStatusLabel);
    
    m_playbackTimerLabel = new QLabel("00:00.0", this);
    m_playbackTimerLabel->setStyleSheet("color: #666; font-size: 16px; font-family: monospace; padding: 2px;");
    playbackControlLayout->addWidget(m_playbackTimerLabel);
    
    playbackControlLayout->addStretch();
    
    // PLAY 버튼
    m_playBtn = new QPushButton("PLAY", this);
    m_playBtn->setStyleSheet(
        "QPushButton { background: #1976D2; color: white; font-weight: bold; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background: #2196F3; }"
        "QPushButton:disabled { background: #333; color: #666; }"
    );
    connect(m_playBtn, &QPushButton::clicked, this, &OperationSettingsPage::onPlayPreview);
    
    // STOP 버튼
    m_stopBtn = new QPushButton("STOP", this);
    m_stopBtn->setStyleSheet(
        "QPushButton { background: #455A64; color: white; font-weight: bold; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background: #607D8B; }"
        "QPushButton:disabled { background: #333; color: #666; }"
    );
    m_stopBtn->setEnabled(false);
    connect(m_stopBtn, &QPushButton::clicked, this, &OperationSettingsPage::onStopPreview);
    
    playbackControlLayout->addWidget(m_playBtn);
    playbackControlLayout->addWidget(m_stopBtn);
    previewLayout->addLayout(playbackControlLayout);
    
    mainLayout->addWidget(previewGroup, 0);  // 0 = 고정 크기, 늘어나지 않음
    
    // 중간 영역: 좌우 분할
    auto *midLayout = new QHBoxLayout();
    midLayout->setSpacing(12);
    
    // 왼쪽: 운용 모드 + 현재 운용 상태
    auto *leftLayout = new QVBoxLayout();
    leftLayout->setSpacing(12);
    
    // 운용 모드
    m_operationModeGroup = new QGroupBox("운용 모드", this);
    m_operationModeGroup->setStyleSheet(groupStyle);
    auto *modeLayout = new QVBoxLayout(m_operationModeGroup);
    
    m_operationModeGroupBtn = new QButtonGroup(this);
    m_manualModeRadio = new QRadioButton("수동 운용", this);
    m_manualModeRadio->setStyleSheet(radioStyle);
    m_automaticModeRadio = new QRadioButton("자동 운용", this);
    m_automaticModeRadio->setStyleSheet(radioStyle);
    
    m_operationModeGroupBtn->addButton(m_manualModeRadio, 0);
    m_operationModeGroupBtn->addButton(m_automaticModeRadio, 1);
    m_manualModeRadio->setChecked(true);
    
    connect(m_operationModeGroupBtn, &QButtonGroup::idClicked, 
            this, &OperationSettingsPage::onOperationModeChanged);
    
    modeLayout->addWidget(m_manualModeRadio);
    modeLayout->addWidget(m_automaticModeRadio);
    
    auto *modeHint = new QLabel("※ 자동 운용 선택 시 하위 옵션 활성화", this);
    modeHint->setStyleSheet("color: #888; font-size: 10px; padding: 4px;");
    modeLayout->addWidget(modeHint);
    
    leftLayout->addWidget(m_operationModeGroup);
    
    // 현재 운용 상태
    m_statusGroup = new QGroupBox("현재 운용 상태", this);
    m_statusGroup->setStyleSheet(groupStyle);
    auto *statusLayout = new QVBoxLayout(m_statusGroup);
    
    m_systemStatusLabel = new QLabel("System: NOT READY", this);
    m_systemStatusLabel->setStyleSheet("color: #f44336; font-size: 12px;");
    statusLayout->addWidget(m_systemStatusLabel);
    
    m_modeLabel = new QLabel("Mode: MANUAL", this);
    m_modeLabel->setStyleSheet("color: #ccc; font-size: 12px;");
    statusLayout->addWidget(m_modeLabel);
    
    m_playlistStatusLabel = new QLabel("Playlist: Stopped", this);
    m_playlistStatusLabel->setStyleSheet("color: #ccc; font-size: 12px;");
    statusLayout->addWidget(m_playlistStatusLabel);
    
    m_currentMotionLabel = new QLabel("Current Motion: -", this);
    m_currentMotionLabel->setStyleSheet("color: #ccc; font-size: 12px;");
    statusLayout->addWidget(m_currentMotionLabel);
    
    m_loopLabel = new QLabel("Loop: 1", this);
    m_loopLabel->setStyleSheet("color: #ccc; font-size: 12px;");
    statusLayout->addWidget(m_loopLabel);
    
    // READY 조건
    auto *readyLabel = new QLabel("READY 조건:", this);
    readyLabel->setStyleSheet("color: #ccc; font-weight: bold; font-size: 12px; margin-top: 8px;");
    statusLayout->addWidget(readyLabel);
    
    m_readyCondition1 = new QLabel("- Fatal 수준 에러 없음: ✓", this);
    m_readyCondition1->setStyleSheet("color: #4CAF50; font-size: 11px;");
    statusLayout->addWidget(m_readyCondition1);
    
    m_readyCondition2 = new QLabel("- 모든 축 = 초기 위치: ✓", this);
    m_readyCondition2->setStyleSheet("color: #4CAF50; font-size: 11px;");
    statusLayout->addWidget(m_readyCondition2);
    
    m_readyCondition3 = new QLabel("- 초기화 완료: X", this);
    m_readyCondition3->setStyleSheet("color: #f44336; font-size: 11px;");
    statusLayout->addWidget(m_readyCondition3);
    
    m_readyMessage = new QLabel("시스템 초기화가 완료되지 않았습니다", this);
    m_readyMessage->setStyleSheet("color: #f44336; font-size: 11px; margin-top: 4px;");
    statusLayout->addWidget(m_readyMessage);
    
    leftLayout->addWidget(m_statusGroup);
    leftLayout->addStretch();
    
    // 오른쪽: 플레이리스트 관리 + 반복 설정
    auto *rightLayout = new QVBoxLayout();
    rightLayout->setSpacing(12);
    
    // 플레이리스트 관리
    m_playlistGroup = new QGroupBox("플레이리스트 관리", this);
    m_playlistGroup->setStyleSheet(groupStyle);
    auto *playlistLayout = new QVBoxLayout(m_playlistGroup);
    
    m_playlistList = new QListWidget(this);
    m_playlistList->setStyleSheet(listStyle);
    m_playlistList->setMinimumHeight(120);
    connect(m_playlistList, &QListWidget::itemSelectionChanged, 
            this, &OperationSettingsPage::onPlaylistItemSelectionChanged);
    playlistLayout->addWidget(m_playlistList);
    
    // 플레이리스트 버튼들
    auto *playlistBtnLayout = new QHBoxLayout();
    m_addMotionBtn = new QPushButton("+ 추가", this);
    m_addMotionBtn->setStyleSheet(btnStyle);
    connect(m_addMotionBtn, &QPushButton::clicked, this, &OperationSettingsPage::onAddMotion);
    
    m_removeMotionBtn = new QPushButton("삭제", this);
    m_removeMotionBtn->setStyleSheet(btnStyle);
    m_removeMotionBtn->setEnabled(false);
    connect(m_removeMotionBtn, &QPushButton::clicked, this, &OperationSettingsPage::onRemoveMotion);
    
    playlistBtnLayout->addWidget(m_addMotionBtn);
    playlistBtnLayout->addWidget(m_removeMotionBtn);
    playlistBtnLayout->addStretch();
    
    // 위/아래 이동 버튼
    m_moveUpBtn = new QPushButton("▲", this);
    m_moveUpBtn->setStyleSheet(btnStyle);
    m_moveUpBtn->setFixedWidth(30);
    m_moveUpBtn->setEnabled(false);
    connect(m_moveUpBtn, &QPushButton::clicked, this, [this]() {
        int row = m_playlistList->currentRow();
        if (row > 0) {
            m_playlist.move(row, row - 1);
            updatePlaylistDisplay();
            m_playlistList->setCurrentRow(row - 1);
        }
    });
    
    m_moveDownBtn = new QPushButton("▼", this);
    m_moveDownBtn->setStyleSheet(btnStyle);
    m_moveDownBtn->setFixedWidth(30);
    m_moveDownBtn->setEnabled(false);
    connect(m_moveDownBtn, &QPushButton::clicked, this, [this]() {
        int row = m_playlistList->currentRow();
        if (row >= 0 && row < m_playlist.size() - 1) {
            m_playlist.move(row, row + 1);
            updatePlaylistDisplay();
            m_playlistList->setCurrentRow(row + 1);
        }
    });
    
    playlistBtnLayout->addWidget(m_moveUpBtn);
    playlistBtnLayout->addWidget(m_moveDownBtn);
    playlistLayout->addLayout(playlistBtnLayout);
    
    // 재생 순서
    auto *orderLayout = new QHBoxLayout();
    auto *orderLabel = new QLabel("재생 순서:", this);
    orderLabel->setStyleSheet("color: #ccc;");
    m_playbackOrderCombo = new QComboBox(this);
    m_playbackOrderCombo->addItems({"순차 재생", "무작위 재생", "셔플 재생"});
    m_playbackOrderCombo->setStyleSheet(comboStyle);
    connect(m_playbackOrderCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &OperationSettingsPage::onPlaybackOrderChanged);
    orderLayout->addWidget(orderLabel);
    orderLayout->addWidget(m_playbackOrderCombo);
    orderLayout->addStretch();
    playlistLayout->addLayout(orderLayout);
    
    // 모션 간 딜레이
    auto *delayLayout = new QHBoxLayout();
    auto *delayLabel = new QLabel("모션 간 딜레이:", this);
    delayLabel->setStyleSheet("color: #ccc;");
    m_motionDelaySpin = new QDoubleSpinBox(this);
    m_motionDelaySpin->setRange(0.0, 60.0);
    m_motionDelaySpin->setDecimals(2);
    m_motionDelaySpin->setSuffix(" s");
    m_motionDelaySpin->setValue(1.0);
    m_motionDelaySpin->setStyleSheet(spinStyle);
    connect(m_motionDelaySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &OperationSettingsPage::onMotionDelayChanged);
    delayLayout->addWidget(delayLabel);
    delayLayout->addWidget(m_motionDelaySpin);
    delayLayout->addStretch();
    playlistLayout->addLayout(delayLayout);
    
    rightLayout->addWidget(m_playlistGroup);
    
    // 반복 설정
    m_repeatGroup = new QGroupBox("반복 설정", this);
    m_repeatGroup->setStyleSheet(groupStyle);
    auto *repeatLayout = new QVBoxLayout(m_repeatGroup);
    
    m_repeatModeGroupBtn = new QButtonGroup(this);
    m_repeatOnceRadio = new QRadioButton("1회 실행", this);
    m_repeatOnceRadio->setStyleSheet(radioStyle);
    m_repeatCountRadio = new QRadioButton("횟수 지정:", this);
    m_repeatCountRadio->setStyleSheet(radioStyle);
    m_repeatInfiniteRadio = new QRadioButton("무한 반복", this);
    m_repeatInfiniteRadio->setStyleSheet(radioStyle);
    
    m_repeatModeGroupBtn->addButton(m_repeatOnceRadio, 0);
    m_repeatModeGroupBtn->addButton(m_repeatCountRadio, 1);
    m_repeatModeGroupBtn->addButton(m_repeatInfiniteRadio, 2);
    m_repeatOnceRadio->setChecked(true);
    
    connect(m_repeatModeGroupBtn, &QButtonGroup::idClicked,
            this, &OperationSettingsPage::onRepeatModeChanged);
    
    repeatLayout->addWidget(m_repeatOnceRadio);
    
    auto *countLayout = new QHBoxLayout();
    countLayout->addWidget(m_repeatCountRadio);
    m_repeatCountSpin = new QSpinBox(this);
    m_repeatCountSpin->setRange(1, 9999);
    m_repeatCountSpin->setValue(1);
    m_repeatCountSpin->setStyleSheet(spinStyle);
    m_repeatCountSpin->setEnabled(false);
    connect(m_repeatCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &OperationSettingsPage::onRepeatCountChanged);
    countLayout->addWidget(m_repeatCountSpin);
    auto *countLabel = new QLabel("회", this);
    countLabel->setStyleSheet("color: #ccc;");
    countLayout->addWidget(countLabel);
    countLayout->addStretch();
    repeatLayout->addLayout(countLayout);
    
    repeatLayout->addWidget(m_repeatInfiniteRadio);
    
    rightLayout->addWidget(m_repeatGroup);
    
    // 실행 조건
    m_executionConditionGroup = new QGroupBox("실행 조건", this);
    m_executionConditionGroup->setStyleSheet(groupStyle);
    auto *execLayout = new QVBoxLayout(m_executionConditionGroup);
    m_executionConditionText = new QTextEdit(this);
    m_executionConditionText->setStyleSheet("QTextEdit { background: #2a2a2a; color: #eee; border: 1px solid #555; border-radius: 3px; }");
    m_executionConditionText->setPlaceholderText("실행 조건을 입력하세요...");
    m_executionConditionText->setMaximumHeight(100);
    execLayout->addWidget(m_executionConditionText);
    
    rightLayout->addWidget(m_executionConditionGroup);
    rightLayout->addStretch();
    
    midLayout->addLayout(leftLayout, 1);
    midLayout->addLayout(rightLayout, 1);
    mainLayout->addLayout(midLayout, 1);
    
    setStyleSheet("background-color: #1e1e1e;");
}

void OperationSettingsPage::loadSettingsToForm(const OperationSettings &settings)
{
    if (m_manualModeRadio && m_automaticModeRadio) {
        if (settings.operationMode == OperationMode::Manual) {
            m_manualModeRadio->setChecked(true);
        } else {
            m_automaticModeRadio->setChecked(true);
        }
    }
    
    if (m_playbackOrderCombo) {
        m_playbackOrderCombo->setCurrentIndex(static_cast<int>(settings.playbackOrder));
    }
    
    if (m_motionDelaySpin) {
        m_motionDelaySpin->setValue(settings.motionDelay);
    }
    
    if (m_repeatOnceRadio && m_repeatCountRadio && m_repeatInfiniteRadio) {
        switch (settings.repeatMode) {
        case RepeatMode::Once:
            m_repeatOnceRadio->setChecked(true);
            break;
        case RepeatMode::Count:
            m_repeatCountRadio->setChecked(true);
            break;
        case RepeatMode::Infinite:
            m_repeatInfiniteRadio->setChecked(true);
            break;
        }
    }
    
    if (m_repeatCountSpin) {
        m_repeatCountSpin->setValue(settings.repeatCount);
        m_repeatCountSpin->setEnabled(settings.repeatMode == RepeatMode::Count);
    }
}

void OperationSettingsPage::updatePlaylistDisplay()
{
    if (!m_playlistList) return;
    
    m_playlistList->clear();
    for (const auto &item : m_playlist) {
        m_playlistList->addItem(item.motionName);
    }
    
    // 재생 버튼 활성화 상태 업데이트
    if (m_playBtn) {
        m_playBtn->setEnabled(!m_playlist.isEmpty() && !m_isPlaying);
    }
}

void OperationSettingsPage::updateMotionPreview()
{
    if (!m_motionPreview || !m_sessionMgr) return;
    
    m_motionPreview->clearAll();
    
    // 플레이리스트의 모든 모션을 프리뷰에 표시
    for (const auto &item : m_playlist) {
        MotionData *motion = m_sessionMgr->getMotion(item.motionId);
        if (!motion || !m_axisModel) continue;
        
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            int axisNum = axis.axisNumber;
            
            if (motion->axisMotions.contains(axisNum)) {
                const QVector<EditingPoint> &points = motion->axisMotions[axisNum];
                QVector<QPair<double, double>> graphPoints;
                
                for (const auto &point : points) {
                    graphPoints.append(qMakePair(point.absoluteTime, point.position));
                }
                
                m_motionPreview->setP2PData(axisNum, axis.axisName, graphPoints);
            }
        }
    }
    
    m_motionPreview->update();
}

void OperationSettingsPage::onOperationModeChanged(int id)
{
    m_settings.operationMode = (id == 0) ? OperationMode::Manual : OperationMode::Automatic;
    
    // 자동 운용 선택 시 하위 옵션 활성화
    bool autoMode = (m_settings.operationMode == OperationMode::Automatic);
    if (m_playlistGroup) m_playlistGroup->setEnabled(autoMode);
    if (m_repeatGroup) m_repeatGroup->setEnabled(autoMode);
    
    if (m_modeLabel) {
        m_modeLabel->setText(QString("Mode: %1").arg(autoMode ? "AUTOMATIC" : "MANUAL"));
    }
    
    emit settingsChanged();
}

void OperationSettingsPage::onAddMotion()
{
    if (!m_sessionMgr) {
        QMessageBox::warning(this, "경고", "세션 관리자가 설정되지 않았습니다.");
        return;
    }
    
    const QVector<MotionData> &motions = m_sessionMgr->allMotions();
    if (motions.isEmpty()) {
        QMessageBox::information(this, "알림", "추가할 모션이 없습니다. 먼저 모션 생성기에서 모션을 만드세요.");
        return;
    }
    
    QStringList motionNames;
    for (const auto &motion : motions) {
        motionNames.append(motion.motionName);
    }
    
    bool ok;
    QString selected = QInputDialog::getItem(this, "모션 추가", "추가할 모션을 선택하세요:", 
                                             motionNames, 0, false, &ok);
    if (!ok || selected.isEmpty()) return;
    
    // 선택된 모션 찾기
    for (const auto &motion : motions) {
        if (motion.motionName == selected) {
            addMotionToPlaylist(motion.motionId);
            updateMotionPreview();
            break;
        }
    }
}

void OperationSettingsPage::onRemoveMotion()
{
    int row = m_playlistList->currentRow();
    if (row < 0 || row >= m_playlist.size()) return;
    
    removeMotionFromPlaylist(row);
    updateMotionPreview();
}

void OperationSettingsPage::onPlaylistItemSelectionChanged()
{
    bool hasSelection = m_playlistList->currentRow() >= 0;
    if (m_removeMotionBtn) m_removeMotionBtn->setEnabled(hasSelection);
    if (m_moveUpBtn) m_moveUpBtn->setEnabled(hasSelection && m_playlistList->currentRow() > 0);
    if (m_moveDownBtn) m_moveDownBtn->setEnabled(hasSelection && m_playlistList->currentRow() < m_playlist.size() - 1);
}

void OperationSettingsPage::onPlaylistItemMoved(int from, int to)
{
    // 플레이리스트 항목 이동 처리
    // 실제로는 위/아래 버튼에서 직접 처리하므로 여기서는 빈 구현
    Q_UNUSED(from);
    Q_UNUSED(to);
}

void OperationSettingsPage::onPlaybackOrderChanged(int index)
{
    m_settings.playbackOrder = static_cast<PlaybackOrder>(index);
    emit settingsChanged();
}

void OperationSettingsPage::onMotionDelayChanged(double value)
{
    m_settings.motionDelay = value;
    emit settingsChanged();
}

void OperationSettingsPage::onRepeatModeChanged(int id)
{
    switch (id) {
    case 0:
        m_settings.repeatMode = RepeatMode::Once;
        break;
    case 1:
        m_settings.repeatMode = RepeatMode::Count;
        if (m_repeatCountSpin) m_repeatCountSpin->setEnabled(true);
        break;
    case 2:
        m_settings.repeatMode = RepeatMode::Infinite;
        break;
    }
    
    if (m_repeatCountSpin) {
        m_repeatCountSpin->setEnabled(m_settings.repeatMode == RepeatMode::Count);
    }
    
    emit settingsChanged();
}

void OperationSettingsPage::onRepeatCountChanged(int value)
{
    m_settings.repeatCount = value;
    emit settingsChanged();
}

void OperationSettingsPage::onStartPlayback()
{
    if (m_playlist.isEmpty()) {
        QMessageBox::warning(this, "경고", "플레이리스트가 비어있습니다.");
        return;
    }
    
    if (!m_noFatalError || !m_allAxesAtHome || !m_initComplete) {
        QMessageBox::warning(this, "경고", "시스템이 READY 상태가 아닙니다.");
        return;
    }
    
    startAutomaticPlayback();
}

void OperationSettingsPage::onStopPlayback()
{
    stopAutomaticPlayback();
}

void OperationSettingsPage::onPausePlayback()
{
    if (m_isPlaying) {
        m_isPaused = !m_isPaused;
        if (m_isPaused) {
            m_playbackTimer->stop();
        } else {
            m_playbackTimer->start();
        }
    }
}

void OperationSettingsPage::updatePlaybackStatus()
{
    if (!m_isPlaying || m_isPaused) return;
    
    m_currentMotionElapsed += 0.1; // 100ms
    
    if (m_currentMotionElapsed >= m_currentMotionDuration) {
        // 현재 모션 완료
        playNextMotion();
    } else {
        // 프리뷰 업데이트
        if (m_motionPreview) {
            double totalTime = 0.0;
            for (int i = 0; i < m_currentPlaylistIndex; ++i) {
                totalTime += m_playlist[i].duration + m_settings.motionDelay;
            }
            totalTime += m_currentMotionElapsed;
            m_motionPreview->setCurrentTime(totalTime);
        }
    }
}

void OperationSettingsPage::startAutomaticPlayback()
{
    if (m_playlist.isEmpty()) return;
    
    m_isPlaying = true;
    m_isPaused = false;
    m_currentPlaylistIndex = 0;
    m_currentLoop = 1;
    
    // 반복 횟수 계산
    switch (m_settings.repeatMode) {
    case RepeatMode::Once:
        m_totalLoops = 1;
        break;
    case RepeatMode::Count:
        m_totalLoops = m_settings.repeatCount;
        break;
    case RepeatMode::Infinite:
        m_totalLoops = -1; // 무한
        break;
    }
    
    playNextMotion();
    m_playbackTimer->start();
    
    if (m_playlistStatusLabel) {
        m_playlistStatusLabel->setText("Playlist: Playing");
    }
}

void OperationSettingsPage::stopAutomaticPlayback()
{
    m_isPlaying = false;
    m_isPaused = false;
    m_playbackTimer->stop();
    
    if (m_engine && !m_currentMotionId.isEmpty()) {
        // 현재 재생 중인 모션 정지
        // m_engine->stopPlayback(m_currentMotionId);
    }
    
    m_currentPlaylistIndex = -1;
    m_currentMotionElapsed = 0.0;
    m_currentMotionDuration = 0.0;
    m_currentMotionId.clear();
    
    if (m_playlistStatusLabel) {
        m_playlistStatusLabel->setText("Playlist: Stopped");
    }
    if (m_currentMotionLabel) {
        m_currentMotionLabel->setText("Current Motion: -");
    }
    if (m_loopLabel) {
        m_loopLabel->setText("Loop: 1");
    }
}

void OperationSettingsPage::playNextMotion()
{
    if (!m_sessionMgr || m_playlist.isEmpty()) {
        stopAutomaticPlayback();
        return;
    }
    
    // 현재 모션 정지
    if (m_engine && !m_currentMotionId.isEmpty()) {
        // m_engine->stopPlayback(m_currentMotionId);
    }
    
    // 다음 모션 재생
    if (m_currentPlaylistIndex >= m_playlist.size()) {
        // 플레이리스트 끝
        m_currentLoop++;
        
        // 반복 체크
        if (m_totalLoops > 0 && m_currentLoop > m_totalLoops) {
            stopAutomaticPlayback();
            return;
        }
        
        // 다음 루프 시작
        m_currentPlaylistIndex = 0;
    }
    
    const PlaylistItem &item = m_playlist[m_currentPlaylistIndex];
    MotionData *motion = m_sessionMgr->getMotion(item.motionId);
    
    if (!motion) {
        stopAutomaticPlayback();
        return;
    }
    
    m_currentMotionId = item.motionId;
    m_currentMotionDuration = item.duration;
    m_currentMotionElapsed = 0.0;
    
    // 모션 재생 시작
    if (m_engine) {
        // m_engine->startPlayback(motion->motionId);
    }
    
    // 상태 업데이트
    if (m_currentMotionLabel) {
        m_currentMotionLabel->setText(QString("Current Motion: %1").arg(item.motionName));
    }
    if (m_loopLabel) {
        m_loopLabel->setText(QString("Loop: %1").arg(m_currentLoop));
    }
    
    // 딜레이 후 다음 모션으로
    QTimer::singleShot(static_cast<int>(m_currentMotionDuration * 1000 + m_settings.motionDelay * 1000), 
                      this, [this]() {
        m_currentPlaylistIndex++;
        playNextMotion();
    });
}

void OperationSettingsPage::checkReadyConditions()
{
    // 실제 시스템 상태 확인 (여기서는 예시)
    // 실제로는 EngineClient나 SystemStateManager에서 상태를 가져와야 함
    bool noFatalError = true; // TODO: 실제 에러 상태 확인
    bool allAxesAtHome = true; // TODO: 실제 축 위치 확인
    bool initComplete = false; // TODO: 실제 초기화 상태 확인
    
    if (m_engine) {
        // 엔진에서 상태 가져오기
        // SystemState state = m_engine->getSystemState();
        // initComplete = (state == SystemState::Ready);
    }
    
    updateReadyConditions(noFatalError, allAxesAtHome, initComplete);
}

void OperationSettingsPage::onSystemStateChanged(SystemState state)
{
    bool isReady = (state == SystemState::Ready);
    updateReadyConditions(m_noFatalError, m_allAxesAtHome, isReady);
    
    if (isReady && m_systemStatusLabel) {
        m_systemStatusLabel->setText("System: READY");
        m_systemStatusLabel->setStyleSheet("color: #4CAF50;");
    }
}

void OperationSettingsPage::onPlayPreview()
{
    // 플레이리스트에 데이터가 있는지 확인
    if (m_playlist.isEmpty()) {
        QMessageBox::information(this, "알림", "재생할 데이터가 없습니다. 플레이리스트에 모션을 추가하세요.");
        return;
    }
    
    // 이미 재생 중이면 무시
    if (m_isPlaying) {
        return;
    }
    
    if (!m_sessionMgr) {
        QMessageBox::warning(this, "경고", "세션 관리자가 설정되지 않았습니다.");
        return;
    }
    
    // 플레이리스트의 모든 모션을 하나의 모션으로 합성
    MotionData combinedMotion;
    combinedMotion.motionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    combinedMotion.motionName = "운용 모드 재생";
    combinedMotion.createdAt = QDateTime::currentDateTime();
    combinedMotion.totalDuration = 0.0;
    combinedMotion.speedMultiplier = 1.0;
    
    double currentTime = 0.0;
    for (const auto &item : m_playlist) {
        MotionData *motion = m_sessionMgr->getMotion(item.motionId);
        if (!motion) continue;
        
        // 각 축의 모션 데이터를 시간 오프셋과 함께 추가
        for (auto it = motion->axisMotions.constBegin(); it != motion->axisMotions.constEnd(); ++it) {
            int axisNum = it.key();
            const QVector<EditingPoint> &points = it.value();
            
            QVector<EditingPoint> offsetPoints;
            for (const auto &point : points) {
                EditingPoint offsetPoint = point;
                offsetPoint.absoluteTime += currentTime;
                offsetPoints.append(offsetPoint);
            }
            
            if (!offsetPoints.isEmpty()) {
                // 기존 데이터가 있으면 병합
                if (combinedMotion.axisMotions.contains(axisNum)) {
                    QVector<EditingPoint> &existing = combinedMotion.axisMotions[axisNum];
                    existing.append(offsetPoints);
                    // 시간 순으로 정렬
                    std::sort(existing.begin(), existing.end(),
                             [](const EditingPoint &a, const EditingPoint &b) {
                                 return a.absoluteTime < b.absoluteTime;
                             });
                } else {
                    combinedMotion.axisMotions[axisNum] = offsetPoints;
                }
                combinedMotion.axisEnabled[axisNum] = motion->axisEnabled.value(axisNum, true);
            }
        }
        
        currentTime += item.duration + m_settings.motionDelay;
    }
    
    combinedMotion.totalDuration = currentTime - m_settings.motionDelay; // 마지막 딜레이 제거
    
    if (combinedMotion.axisMotions.isEmpty()) {
        QMessageBox::information(this, "알림", "재생할 데이터가 없습니다.");
        return;
    }
    
    // 세션 관리자에 모션 추가 (임시 모션으로 저장)
    m_sessionMgr->addMotion(combinedMotion);
    
    // 재생 시작
    if (m_engine && m_sessionMgr) {
        m_isPlaying = true;
        m_currentMotionId = combinedMotion.motionId;
        m_playbackElapsed = 0.0;
        m_playbackDuration = combinedMotion.totalDuration;
        m_playBtn->setEnabled(false);
        m_stopBtn->setEnabled(true);
        m_playbackStatusLabel->setText("재생 중...");
        m_playbackStatusLabel->setStyleSheet("color: #2196F3; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // 재생 시작 시 타이머 레이블 초기화
        m_playbackTimerLabel->setText("0:00.0");
        m_playbackTimerLabel->setStyleSheet("color: #2196F3; font-size: 16px; font-family: monospace; padding: 2px;");
        
        // 재생 시작 전 모든 축 초기화
        if (m_axisModel) {
            for (int i = 0; i < m_axisModel->count(); ++i) {
                const auto &axis = m_axisModel->getAxis(i);
                int axisNum = axis.axisNumber;
                
                // 모션에 해당 축 데이터가 있는지 확인
                if (combinedMotion.axisMotions.contains(axisNum) && !combinedMotion.axisMotions[axisNum].isEmpty()) {
                    // 첫 위치 계산
                    const QVector<EditingPoint> &points = combinedMotion.axisMotions[axisNum];
                    double initialPosition = points.first().position;
                    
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
        m_engine->startPlayback(combinedMotion.motionId);
    }
}

void OperationSettingsPage::onStopPreview()
{
    // 재생 중이면 재생 정지
    if (m_isPlaying) {
        m_isPlaying = false;
        m_playbackTimer->stop();
        m_playBtn->setEnabled(!m_playlist.isEmpty());
        m_stopBtn->setEnabled(false);
        m_playbackStatusLabel->setText("재생 정지");
        m_playbackStatusLabel->setStyleSheet("color: #FF9800; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // 재생 정지 시 엔진에 정지 명령
        if (m_engine) {
            m_engine->stopPlayback();
        }
        
        // 총 시간 표시로 복원
        if (m_playbackDuration > 0) {
            int min = static_cast<int>(m_playbackDuration) / 60;
            int sec = static_cast<int>(m_playbackDuration) % 60;
            int tenth = static_cast<int>(m_playbackDuration * 10) % 10;
            m_playbackTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
            m_playbackTimerLabel->setStyleSheet("color: #4CAF50; font-size: 16px; font-family: monospace; padding: 2px;");
        } else {
            m_playbackTimerLabel->setText("0:00.0");
            m_playbackTimerLabel->setStyleSheet("color: #666; font-size: 16px; font-family: monospace; padding: 2px;");
        }
        
        // 시간바 업데이트
        if (m_motionPreview) {
            m_motionPreview->setCurrentTime(m_playbackElapsed);
        }
        
        // 재생 관련 변수 초기화
        m_playbackElapsed = 0.0;
        m_playbackDuration = 0.0;
        m_currentMotionId.clear();
    }
}

void OperationSettingsPage::updatePreviewPlayback()
{
    if (!m_isPlaying) return;
    
    m_playbackElapsed += 0.1; // 100ms
    
    // 타이머 레이블 업데이트
    if (m_playbackTimerLabel) {
        int min = static_cast<int>(m_playbackElapsed) / 60;
        int sec = static_cast<int>(m_playbackElapsed) % 60;
        int tenth = static_cast<int>(m_playbackElapsed * 10) % 10;
        m_playbackTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
    }
    
    // 시간바 업데이트
    if (m_motionPreview) {
        m_motionPreview->setCurrentTime(m_playbackElapsed);
    }
    
    // 재생 완료 체크
    if (m_playbackElapsed >= m_playbackDuration) {
        m_isPlaying = false;
        m_playbackTimer->stop();
        m_playBtn->setEnabled(!m_playlist.isEmpty());
        m_stopBtn->setEnabled(false);
        m_playbackStatusLabel->setText("재생 완료");
        m_playbackStatusLabel->setStyleSheet("color: #4CAF50; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // 재생 정지 시 엔진에 정지 명령
        if (m_engine) {
            m_engine->stopPlayback();
        }
        
        // 재생 관련 변수 초기화
        m_playbackElapsed = 0.0;
        m_playbackDuration = 0.0;
        m_currentMotionId.clear();
    } else {
        // 모션 데이터 가져오기
        MotionData *motion = m_sessionMgr->getMotion(m_currentMotionId);
        if (!motion || !m_axisModel || !m_engine) return;
        
        // 각 축의 현재 시간 위치 계산 및 모터 제어
        for (int i = 0; i < m_axisModel->count(); ++i) {
            const auto &axis = m_axisModel->getAxis(i);
            int axisNum = axis.axisNumber;
            
            // 모션에 해당 축 데이터가 있는지 확인
            if (!motion->axisMotions.contains(axisNum)) {
                continue;
            }
            
            const QVector<EditingPoint> &points = motion->axisMotions[axisNum];
            if (points.isEmpty()) {
                continue;
            }
            
            if (!motion->axisEnabled.value(axisNum, true)) {
                continue;
            }
            
            // 현재 시간의 위치 계산 (보간)
            double targetPosition = MotionData::interpolatePosition(points, m_playbackElapsed);
            
            // 모터 제어
            double velocity = 30.0;  // 기본 속도 (deg/s)
            m_engine->moveAbsolute(axisNum, targetPosition, velocity);
        }
    }
}
