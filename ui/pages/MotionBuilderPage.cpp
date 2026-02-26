#include "MotionBuilderPage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QJsonDocument>
#include <QUuid>
#include <algorithm>
#include <QGroupBox>
#include <QScrollArea>
#include <QSet>
#include <QSplitter>
#include <QTimer>
#include <QMessageBox>

// --- MotionBuilderPage ---
MotionBuilderPage::MotionBuilderPage(EngineClient *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    setupUi();
    
    // 재생 타이머 초기화
    m_playbackTimer = new QTimer(this);
    m_playbackTimer->setInterval(16);  // 약 60fps
    connect(m_playbackTimer, &QTimer::timeout, this, &MotionBuilderPage::onPlaybackTimer);
    
    // 엔진 연결
    if (m_engine) {
        connect(m_engine, &EngineClient::systemStateChanged, this, &MotionBuilderPage::onSystemStateChanged);
    }
}

void MotionBuilderPage::setAxisModel(AxisConfigModel *model)
{
    m_axisModel = model;
}

void MotionBuilderPage::setSessionManager(SessionManager *sessionMgr)
{
    m_sessionMgr = sessionMgr;
    refreshSessionList();
    refreshGeneratedMotionList();
}

void MotionBuilderPage::updateSessionList()
{
    refreshSessionList();
}

void MotionBuilderPage::setupUi()
{
    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(12);

    // ── 좌측: 세션 목록 (녹화 허브와 동일) ──
    auto *leftPanel = new QWidget(this);
    leftPanel->setMaximumWidth(220);
    leftPanel->setMinimumWidth(180);
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(6);

    // 세션 목록
    auto *sessionGroup = new QGroupBox("세션 목록", this);
    sessionGroup->setStyleSheet(
        "QGroupBox { color: #ccc; border: 1px solid #555; border-radius: 4px; margin-top: 8px; padding-top: 16px; }"
        "QGroupBox::title { subcontrol-origin: margin; padding: 0 6px; }"
    );
    auto *sessionLayout = new QVBoxLayout(sessionGroup);
    sessionLayout->setContentsMargins(6, 14, 6, 6);
    sessionLayout->setSpacing(4);

    m_sessionList = new QListWidget(this);
    m_sessionList->setStyleSheet(
        "QListWidget { background: #252525; color: #ccc; border: 1px solid #444; font-size: 11px; }"
        "QListWidget::item { padding: 4px; border-bottom: 1px solid #333; }"
        "QListWidget::item:selected { background: #1565C0; }"
        "QListWidget::item:hover { background: #333; }"
    );
    connect(m_sessionList, &QListWidget::itemDoubleClicked, this, &MotionBuilderPage::onSessionDoubleClicked);
    sessionLayout->addWidget(m_sessionList);

    // 추가 버튼
    m_addSessionBtn = new QPushButton("→ 타임라인에 추가", this);
    m_addSessionBtn->setStyleSheet(
        "QPushButton { background: #20B2AA; color: white; padding: 6px; border-radius: 3px; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background: #2CD4D4; }"
        "QPushButton:disabled { background: #555; color: #888; }"
    );
    connect(m_addSessionBtn, &QPushButton::clicked, this, &MotionBuilderPage::onAddSessionToTimeline);
    sessionLayout->addWidget(m_addSessionBtn);

    leftLayout->addWidget(sessionGroup);
    
    // ── 재생 컨트롤 (녹화허브와 동일한 위치 및 스타일) ──
    auto *previewPlaybackGroup = new QGroupBox("재생 컨트롤", this);
    previewPlaybackGroup->setStyleSheet(sessionGroup->styleSheet());
    auto *previewPlaybackLayout = new QVBoxLayout(previewPlaybackGroup);
    previewPlaybackLayout->setContentsMargins(6, 14, 6, 6);
    previewPlaybackLayout->setSpacing(4);
    
    m_previewStatusLabel = new QLabel("대기 중", this);
    m_previewStatusLabel->setStyleSheet("color: #aaa; font-size: 12px; font-weight: bold; padding: 2px;");
    m_previewTimerLabel = new QLabel("00:00.0", this);
    m_previewTimerLabel->setStyleSheet("color: #666; font-size: 16px; font-family: monospace; padding: 2px;");
    previewPlaybackLayout->addWidget(m_previewStatusLabel);
    previewPlaybackLayout->addWidget(m_previewTimerLabel);
    
    auto *previewPlaybackBtnLayout = new QHBoxLayout();
    previewPlaybackBtnLayout->setSpacing(4);
    
    // PLAY 버튼 (재생)
    m_previewPlayBtn = new QPushButton("PLAY", this);
    m_previewPlayBtn->setStyleSheet(
        "QPushButton { background: #1976D2; color: white; font-weight: bold; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background: #2196F3; }"
        "QPushButton:disabled { background: #333; color: #666; }"
    );
    connect(m_previewPlayBtn, &QPushButton::clicked, this, &MotionBuilderPage::onPlayPreview);
    
    // STOP 버튼 (정지)
    m_previewStopBtn = new QPushButton("STOP", this);
    m_previewStopBtn->setEnabled(false);
    m_previewStopBtn->setStyleSheet(
        "QPushButton { background: #455A64; color: white; font-weight: bold; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background: #607D8B; }"
        "QPushButton:disabled { background: #333; color: #666; }"
    );
    connect(m_previewStopBtn, &QPushButton::clicked, this, &MotionBuilderPage::onStopPlayback);
    
    previewPlaybackBtnLayout->addWidget(m_previewPlayBtn);
    previewPlaybackBtnLayout->addWidget(m_previewStopBtn);
    previewPlaybackLayout->addLayout(previewPlaybackBtnLayout);
    
    leftLayout->addWidget(previewPlaybackGroup);
    leftLayout->addStretch();

    mainLayout->addWidget(leftPanel, 0);

    // ── 우측: 모션 프리뷰 + 하단 분할 영역 ──
    auto *rightPanel = new QWidget(this);
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(8);

    // ── 모션 프리뷰 (녹화 허브와 동일 위치) ──
    m_motionPreview = new MotionPreviewWidget(this);
    m_motionPreview->setStyleSheet("border: 1px solid #444; border-radius: 4px;");
    m_motionPreview->setMinimumHeight(300);
    rightLayout->addWidget(m_motionPreview);

    // 프리뷰 시간 레이블
    m_previewTimeLabel = new QLabel("00:00.000 / 00:00.000", this);
    m_previewTimeLabel->setStyleSheet("color: #aaa; padding: 4px; font-family: monospace;");
    m_previewTimeLabel->setAlignment(Qt::AlignCenter);
    rightLayout->addWidget(m_previewTimeLabel);

    // ── 하단: 좌우 분할 (타임라인 + 모션 저장) ──
    auto *bottomSplitter = new QSplitter(Qt::Horizontal, this);
    bottomSplitter->setStyleSheet("QSplitter::handle { background: #444; }");

    // ── 좌측: 타임라인 - 시간 배치 ──
    auto *timelinePanel = new QWidget(this);
    auto *timelineLayout = new QVBoxLayout(timelinePanel);
    timelineLayout->setContentsMargins(0, 0, 0, 0);
    timelineLayout->setSpacing(6);

    auto *timelineGroup = new QGroupBox("타임라인 - 시간 배치", this);
    timelineGroup->setStyleSheet(
        "QGroupBox { color: #ccc; border: 1px solid #555; border-radius: 4px; margin-top: 8px; padding-top: 16px; }"
        "QGroupBox::title { subcontrol-origin: margin; padding: 0 6px; }"
    );
    auto *timelineGroupLayout = new QVBoxLayout(timelineGroup);
    timelineGroupLayout->setContentsMargins(6, 14, 6, 6);
    timelineGroupLayout->setSpacing(6);

    // 타임라인 테이블
    m_timelineTable = new QTableWidget(this);
    m_timelineTable->setColumnCount(4);
    m_timelineTable->setHorizontalHeaderLabels({"타입", "이름", "시작(s)", "길이(s)"});
    m_timelineTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_timelineTable->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_timelineTable->setStyleSheet(
        "QTableWidget { background: #252525; color: #ccc; gridline-color: #333; border: 1px solid #444; font-size: 11px; }"
        "QHeaderView::section { background: #333; color: #aaa; border: 1px solid #444; padding: 4px; }"
        "QTableWidget::item:selected { background: #1565C0; color: white; }"
    );
    m_timelineTable->horizontalHeader()->setStretchLastSection(true);
    connect(m_timelineTable, &QTableWidget::itemSelectionChanged, this, &MotionBuilderPage::onTimelineItemSelected);
    timelineGroupLayout->addWidget(m_timelineTable);

    // 타임라인 컨트롤 버튼들 (첫 번째 줄)
    auto *timelineBtnLayout1 = new QHBoxLayout();
    m_deleteTimelineBtn = new QPushButton("삭제", this);
    m_deleteTimelineBtn->setStyleSheet(
        "QPushButton { background: #C62828; color: white; padding: 4px 8px; border-radius: 3px; font-size: 11px; }"
        "QPushButton:hover { background: #E53935; }"
    );
    connect(m_deleteTimelineBtn, &QPushButton::clicked, this, &MotionBuilderPage::onDeleteTimelineItem);
    
    m_selectAllTimelineBtn = new QPushButton("전체선택", this);
    m_selectAllTimelineBtn->setStyleSheet(
        "QPushButton { background: #1565C0; color: white; padding: 4px 8px; border-radius: 3px; font-size: 11px; }"
        "QPushButton:hover { background: #1976D2; }"
    );
    connect(m_selectAllTimelineBtn, &QPushButton::clicked, this, &MotionBuilderPage::onSelectAllTimelineItems);
    
    m_deleteAllTimelineBtn = new QPushButton("전체삭제", this);
    m_deleteAllTimelineBtn->setStyleSheet(
        "QPushButton { background: #FF6F00; color: white; padding: 4px 8px; border-radius: 3px; font-size: 11px; }"
        "QPushButton:hover { background: #FF8F00; }"
    );
    connect(m_deleteAllTimelineBtn, &QPushButton::clicked, this, &MotionBuilderPage::onDeleteAllTimelineItems);
    
    timelineBtnLayout1->addWidget(m_deleteTimelineBtn);
    timelineBtnLayout1->addWidget(m_selectAllTimelineBtn);
    timelineBtnLayout1->addWidget(m_deleteAllTimelineBtn);
    timelineGroupLayout->addLayout(timelineBtnLayout1);

    // 위/아래 이동 및 시작 시간 설정
    auto *moveLayout = new QHBoxLayout();
    m_moveUpBtn = new QPushButton("↑", this);
    m_moveUpBtn->setStyleSheet("QPushButton { background: #555; color: white; padding: 4px 8px; border-radius: 3px; font-size: 11px; }");
    connect(m_moveUpBtn, &QPushButton::clicked, this, &MotionBuilderPage::onMoveTimelineItemUp);
    
    m_moveDownBtn = new QPushButton("↓", this);
    m_moveDownBtn->setStyleSheet("QPushButton { background: #555; color: white; padding: 4px 8px; border-radius: 3px; font-size: 11px; }");
    connect(m_moveDownBtn, &QPushButton::clicked, this, &MotionBuilderPage::onMoveTimelineItemDown);
    
    moveLayout->addWidget(m_moveUpBtn);
    moveLayout->addWidget(m_moveDownBtn);
    moveLayout->addStretch();
    
    auto *startTimeLayout = new QHBoxLayout();
    startTimeLayout->addWidget(new QLabel("시작:", this));
    m_startTimeSpin = new QDoubleSpinBox(this);
    m_startTimeSpin->setRange(0.0, 9999.0);
    m_startTimeSpin->setValue(0.0);
    m_startTimeSpin->setDecimals(2);
    m_startTimeSpin->setSuffix(" s");
    m_startTimeSpin->setStyleSheet("QDoubleSpinBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; font-size: 11px; }");
    connect(m_startTimeSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MotionBuilderPage::onStartTimeChanged);
    startTimeLayout->addWidget(m_startTimeSpin);
    
    moveLayout->addLayout(startTimeLayout);
    timelineGroupLayout->addLayout(moveLayout);

    // 병합 및 순차 정렬 버튼
    auto *mergeLayout = new QHBoxLayout();
    m_mergeBtn = new QPushButton("병합 (동시 실행)", this);
    m_mergeBtn->setStyleSheet(
        "QPushButton { background: #9C27B0; color: white; padding: 6px 12px; border-radius: 3px; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background: #AB47BC; }"
    );
    connect(m_mergeBtn, &QPushButton::clicked, this, &MotionBuilderPage::onMergeItems);
    
    m_sequentialSortBtn = new QPushButton("순차 정렬", this);
    m_sequentialSortBtn->setStyleSheet(
        "QPushButton { background: #00BCD4; color: white; padding: 6px 12px; border-radius: 3px; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background: #26C6DA; }"
    );
    connect(m_sequentialSortBtn, &QPushButton::clicked, this, &MotionBuilderPage::onSequentialSort);
    
    mergeLayout->addWidget(m_mergeBtn);
    mergeLayout->addWidget(m_sequentialSortBtn);
    timelineGroupLayout->addLayout(mergeLayout);

    // 총 시간 표시
    m_totalTimeLabel = new QLabel("총 시간: 0.00초", this);
    m_totalTimeLabel->setStyleSheet("color: #aaa; padding: 4px; font-size: 11px;");
    timelineGroupLayout->addWidget(m_totalTimeLabel);

    timelineLayout->addWidget(timelineGroup);
    bottomSplitter->addWidget(timelinePanel);

    // ── 우측: 모션 저장 관련 ──
    auto *motionSavePanel = new QWidget(this);
    auto *motionSaveLayout = new QVBoxLayout(motionSavePanel);
    motionSaveLayout->setContentsMargins(0, 0, 0, 0);
    motionSaveLayout->setSpacing(6);

    // 모션 설정
    auto *motionSettingsGroup = new QGroupBox("모션 설정", this);
    motionSettingsGroup->setStyleSheet(
        "QGroupBox { color: #ccc; border: 1px solid #555; border-radius: 4px; margin-top: 8px; padding-top: 16px; }"
        "QGroupBox::title { subcontrol-origin: margin; padding: 0 6px; }"
    );
    auto *motionSettingsLayout = new QVBoxLayout(motionSettingsGroup);
    motionSettingsLayout->setContentsMargins(6, 14, 6, 6);
    motionSettingsLayout->setSpacing(6);
    
    auto *nameLayout = new QHBoxLayout();
    nameLayout->addWidget(new QLabel("이름:", this));
    m_motionNameEdit = new QLineEdit(this);
    m_motionNameEdit->setPlaceholderText("모션 이름");
    m_motionNameEdit->setStyleSheet("QLineEdit { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; font-size: 11px; }");
    nameLayout->addWidget(m_motionNameEdit);
    motionSettingsLayout->addLayout(nameLayout);
    
    auto *descLayout = new QHBoxLayout();
    descLayout->addWidget(new QLabel("설명:", this));
    m_motionDescEdit = new QLineEdit(this);
    m_motionDescEdit->setPlaceholderText("설명 (선택)");
    m_motionDescEdit->setStyleSheet("QLineEdit { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; font-size: 11px; }");
    descLayout->addWidget(m_motionDescEdit);
    motionSettingsLayout->addLayout(descLayout);
    
    m_repeatPlaybackCheck = new QCheckBox("반복 재생", this);
    m_repeatPlaybackCheck->setStyleSheet("QCheckBox { color: #ccc; font-size: 11px; }");
    motionSettingsLayout->addWidget(m_repeatPlaybackCheck);
    
    m_generateMotionBtn = new QPushButton("모션 생성", this);
    m_generateMotionBtn->setStyleSheet(
        "QPushButton { background: #FF6F00; color: white; font-weight: bold; padding: 8px 16px; border-radius: 4px; font-size: 12px; }"
        "QPushButton:hover { background: #FF8F00; }"
    );
    connect(m_generateMotionBtn, &QPushButton::clicked, this, &MotionBuilderPage::onGenerateMotion);
    motionSettingsLayout->addWidget(m_generateMotionBtn);
    
    motionSaveLayout->addWidget(motionSettingsGroup);

    // 생성된 모션 리스트
    auto *generatedMotionGroup = new QGroupBox("생성된 모션", this);
    generatedMotionGroup->setStyleSheet(motionSettingsGroup->styleSheet());
    auto *generatedMotionLayout = new QVBoxLayout(generatedMotionGroup);
    generatedMotionLayout->setContentsMargins(6, 14, 6, 6);
    generatedMotionLayout->setSpacing(6);
    
    m_generatedMotionList = new QListWidget(this);
    m_generatedMotionList->setStyleSheet(
        "QListWidget { background: #252525; color: #ccc; border: 1px solid #444; font-size: 11px; }"
        "QListWidget::item { padding: 4px; border-bottom: 1px solid #333; }"
        "QListWidget::item:selected { background: #1565C0; color: white; }"
        "QListWidget::item:hover { background: #333; }"
    );
    connect(m_generatedMotionList, &QListWidget::itemSelectionChanged, this, &MotionBuilderPage::onGeneratedMotionSelected);
    generatedMotionLayout->addWidget(m_generatedMotionList);
    
    // 모션 관리 버튼들
    auto *motionBtnLayout = new QHBoxLayout();
    m_deleteMotionBtn = new QPushButton("삭제", this);
    m_deleteMotionBtn->setStyleSheet(
        "QPushButton { background: #C62828; color: white; padding: 4px 8px; border-radius: 3px; font-size: 11px; }"
        "QPushButton:hover { background: #E53935; }"
    );
    connect(m_deleteMotionBtn, &QPushButton::clicked, this, &MotionBuilderPage::onDeleteMotion);
    
    m_duplicateMotionBtn = new QPushButton("복제", this);
    m_duplicateMotionBtn->setStyleSheet(
        "QPushButton { background: #9C27B0; color: white; padding: 4px 8px; border-radius: 3px; font-size: 11px; }"
        "QPushButton:hover { background: #AB47BC; }"
    );
    connect(m_duplicateMotionBtn, &QPushButton::clicked, this, &MotionBuilderPage::onDuplicateMotion);
    
    m_exportMotionBtn = new QPushButton("내보내기", this);
    m_exportMotionBtn->setStyleSheet(
        "QPushButton { background: #20B2AA; color: white; padding: 4px 8px; border-radius: 3px; font-size: 11px; }"
        "QPushButton:hover { background: #2CD4D4; }"
    );
    connect(m_exportMotionBtn, &QPushButton::clicked, this, &MotionBuilderPage::onExportMotion);
    
    motionBtnLayout->addWidget(m_deleteMotionBtn);
    motionBtnLayout->addWidget(m_duplicateMotionBtn);
    motionBtnLayout->addWidget(m_exportMotionBtn);
    generatedMotionLayout->addLayout(motionBtnLayout);
    
    motionSaveLayout->addWidget(generatedMotionGroup);

    // 재생 컨트롤
    auto *playbackGroup = new QGroupBox("재생 컨트롤", this);
    playbackGroup->setStyleSheet(motionSettingsGroup->styleSheet());
    auto *playbackLayout = new QVBoxLayout(playbackGroup);
    playbackLayout->setContentsMargins(6, 14, 6, 6);
    playbackLayout->setSpacing(6);
    
    m_playBtn = new QPushButton("재생", this);
    m_playBtn->setStyleSheet(
        "QPushButton { background: #4CAF50; color: white; font-weight: bold; padding: 8px 16px; border-radius: 4px; font-size: 12px; }"
        "QPushButton:hover { background: #66BB6A; }"
    );
    connect(m_playBtn, &QPushButton::clicked, this, &MotionBuilderPage::onPlayMotion);
    playbackLayout->addWidget(m_playBtn);
    
    m_playbackTimeLabel = new QLabel("00:00.000 / 00:00.000", this);
    m_playbackTimeLabel->setStyleSheet("color: #aaa; padding: 4px; font-family: monospace; font-size: 11px;");
    m_playbackTimeLabel->setAlignment(Qt::AlignCenter);
    playbackLayout->addWidget(m_playbackTimeLabel);
    
    motionSaveLayout->addWidget(playbackGroup);
    motionSaveLayout->addStretch();

    bottomSplitter->addWidget(motionSavePanel);
    bottomSplitter->setStretchFactor(0, 1);  // 타임라인 패널이 더 넓게
    bottomSplitter->setStretchFactor(1, 1);  // 모션 저장 패널

    rightLayout->addWidget(bottomSplitter, 1);
    mainLayout->addWidget(rightPanel, 1);

    setStyleSheet("background-color: #1e1e1e;");
}

void MotionBuilderPage::refreshSessionList()
{
    m_sessionList->clear();
    if (!m_sessionMgr) return;

    for (const auto &session : m_sessionMgr->allSessions()) {
        QString modeStr = (session.mode == RecordingMode::MIDI) ? "MIDI" : "P2P";
        QString itemText = QString("[%1] %2 (%3)").arg(modeStr, session.sessionName, session.createdAt.toString("MM/dd hh:mm"));
        m_sessionList->addItem(itemText);
        m_sessionList->item(m_sessionList->count() - 1)->setData(Qt::UserRole, session.sessionId);
    }
}

void MotionBuilderPage::onSessionDoubleClicked(QListWidgetItem *item)
{
    if (!item) return;
    onAddSessionToTimeline();
}

void MotionBuilderPage::onAddSessionToTimeline()
{
    auto *item = m_sessionList->currentItem();
    if (!item || !m_sessionMgr) {
        QMessageBox::information(this, "알림", "세션을 선택하세요.");
        return;
    }

    QString sessionId = item->data(Qt::UserRole).toString();
    auto *session = m_sessionMgr->getSession(sessionId);
    if (!session) return;

    // 기존 항목들의 최대 끝 시간 계산 (자동 순차 배치를 위해)
    double maxEndTime = 0.0;
    for (const auto &existingItem : m_timelineItems) {
        double endTime = existingItem.startTime + existingItem.duration;
        maxEndTime = qMax(maxEndTime, endTime);
    }

    // 타임라인에 추가
    TimelineItem timelineItem;
    timelineItem.sessionId = sessionId;
    timelineItem.name = session->sessionName;
    timelineItem.type = session->mode;
    timelineItem.duration = session->duration;
    timelineItem.startTime = maxEndTime;  // 이전 항목의 끝 시간 이후로 자동 배치

    m_timelineItems.append(timelineItem);
    refreshTimelineTable();
    updateTotalDuration();
    updateMotionPreview();
}

void MotionBuilderPage::refreshTimelineTable()
{
    m_timelineTable->blockSignals(true);
    m_timelineTable->setRowCount(0);

    for (const auto &item : m_timelineItems) {
        int row = m_timelineTable->rowCount();
        m_timelineTable->insertRow(row);

        QString typeStr = (item.type == RecordingMode::MIDI) ? "MIDI" : "P2P";
        m_timelineTable->setItem(row, 0, new QTableWidgetItem(typeStr));
        m_timelineTable->setItem(row, 1, new QTableWidgetItem(item.name));
        m_timelineTable->setItem(row, 2, new QTableWidgetItem(QString::number(item.startTime, 'f', 2)));
        m_timelineTable->setItem(row, 3, new QTableWidgetItem(QString::number(item.duration, 'f', 2)));

        // itemId를 데이터로 저장
        m_timelineTable->item(row, 0)->setData(Qt::UserRole, item.itemId);
    }

    m_timelineTable->blockSignals(false);
    updateTotalDuration();
}

void MotionBuilderPage::onTimelineItemSelected()
{
    // 선택된 항목이 있으면 시작 시간 스핀박스 업데이트
    QList<QTableWidgetItem*> selected = m_timelineTable->selectedItems();
    if (!selected.isEmpty()) {
        int row = m_timelineTable->row(selected.first());
        if (row >= 0 && row < m_timelineItems.size()) {
            m_startTimeSpin->blockSignals(true);
            m_startTimeSpin->setValue(m_timelineItems[row].startTime);
            m_startTimeSpin->blockSignals(false);
        }
    }
}

void MotionBuilderPage::onDeleteTimelineItem()
{
    QList<QTableWidgetItem*> selected = m_timelineTable->selectedItems();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "알림", "삭제할 항목을 선택하세요.");
        return;
    }

    // 선택된 행들의 itemId 수집
    QSet<QString> itemIdsToDelete;
    for (auto *item : selected) {
        int row = m_timelineTable->row(item);
        if (row >= 0 && row < m_timelineItems.size()) {
            itemIdsToDelete.insert(m_timelineItems[row].itemId);
        }
    }

    // 타임라인 항목에서 제거
    m_timelineItems.erase(
        std::remove_if(m_timelineItems.begin(), m_timelineItems.end(),
            [&itemIdsToDelete](const TimelineItem &item) {
                return itemIdsToDelete.contains(item.itemId);
            }),
        m_timelineItems.end()
    );

    refreshTimelineTable();
    updateTotalDuration();
    updateMotionPreview();
}

void MotionBuilderPage::onSelectAllTimelineItems()
{
    m_timelineTable->selectAll();
}

void MotionBuilderPage::onDeleteAllTimelineItems()
{
    if (m_timelineItems.isEmpty()) return;

    int ret = QMessageBox::question(this, "확인", "모든 타임라인 항목을 삭제하시겠습니까?",
                                     QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        m_timelineItems.clear();
        refreshTimelineTable();
        updateTotalDuration();
        updateMotionPreview();
    }
}

void MotionBuilderPage::onMoveTimelineItemUp()
{
    QList<QTableWidgetItem*> selected = m_timelineTable->selectedItems();
    if (selected.isEmpty()) return;

    int row = m_timelineTable->row(selected.first());
    if (row <= 0) return;

    // 타임라인 항목과 테이블 행 교환
    m_timelineItems.swapItemsAt(row, row - 1);
    refreshTimelineTable();
    
    // 선택 복원
    m_timelineTable->selectRow(row - 1);
}

void MotionBuilderPage::onMoveTimelineItemDown()
{
    QList<QTableWidgetItem*> selected = m_timelineTable->selectedItems();
    if (selected.isEmpty()) return;

    int row = m_timelineTable->row(selected.first());
    if (row < 0 || row >= m_timelineItems.size() - 1) return;

    // 타임라인 항목과 테이블 행 교환
    m_timelineItems.swapItemsAt(row, row + 1);
    refreshTimelineTable();
    
    // 선택 복원
    m_timelineTable->selectRow(row + 1);
}

void MotionBuilderPage::onStartTimeChanged(double time)
{
    QList<QTableWidgetItem*> selected = m_timelineTable->selectedItems();
    if (selected.isEmpty()) return;

    // 선택된 모든 행의 시작 시간 업데이트
    for (auto *item : selected) {
        int row = m_timelineTable->row(item);
        if (row >= 0 && row < m_timelineItems.size()) {
            m_timelineItems[row].startTime = time;
        }
    }

    refreshTimelineTable();
    updateTotalDuration();
    updateMotionPreview();
}

void MotionBuilderPage::onMergeItems()
{
    QList<QTableWidgetItem*> selected = m_timelineTable->selectedItems();
    if (selected.size() < 2) {
        QMessageBox::information(this, "알림", "2개 이상의 항목을 선택하세요.");
        return;
    }

    // 선택한 항목들을 같은 시작 시간으로 설정
    double mergeStartTime = m_startTimeSpin->value();
    QSet<int> selectedRows;
    for (auto *item : selected) {
        int row = m_timelineTable->row(item);
        if (row >= 0) {
            selectedRows.insert(row);
        }
    }

    for (int row : selectedRows) {
        if (row < m_timelineItems.size()) {
            m_timelineItems[row].startTime = mergeStartTime;
        }
    }

    refreshTimelineTable();
    updateTotalDuration();
    updateMotionPreview();
}

void MotionBuilderPage::onSequentialSort()
{
    QList<QTableWidgetItem*> selected = m_timelineTable->selectedItems();
    if (selected.size() < 2) {
        QMessageBox::information(this, "알림", "2개 이상의 항목을 선택하세요.");
        return;
    }

    // 선택한 행들 수집
    QVector<int> selectedRows;
    for (auto *item : selected) {
        int row = m_timelineTable->row(item);
        if (row >= 0 && row < m_timelineItems.size()) {
            selectedRows.append(row);
        }
    }
    
    // 중복 제거
    std::sort(selectedRows.begin(), selectedRows.end());
    selectedRows.erase(std::unique(selectedRows.begin(), selectedRows.end()), selectedRows.end());

    // 선택한 항목들을 현재 startTime 기준으로 정렬 (가장 이른 시간부터)
    std::sort(selectedRows.begin(), selectedRows.end(),
              [this](int a, int b) {
                  if (a >= m_timelineItems.size() || b >= m_timelineItems.size()) return a < b;
                  return m_timelineItems[a].startTime < m_timelineItems[b].startTime;
              });

    // 선택한 항목들 중 가장 이른 startTime을 기준으로 순차 배치
    // 또는 m_startTimeSpin->value()가 더 이르면 그것을 사용
    double baseStartTime = m_startTimeSpin->value();
    if (!selectedRows.isEmpty() && selectedRows[0] < m_timelineItems.size()) {
        double earliestTime = m_timelineItems[selectedRows[0]].startTime;
        if (earliestTime < baseStartTime) {
            baseStartTime = earliestTime;
        }
    }

    // 선택한 항목들을 순차적으로 배치
    double currentStart = baseStartTime;
    for (int row : selectedRows) {
        if (row < m_timelineItems.size()) {
            m_timelineItems[row].startTime = currentStart;
            currentStart += m_timelineItems[row].duration;
        }
    }

    refreshTimelineTable();
    updateTotalDuration();
    updateMotionPreview();
}

void MotionBuilderPage::updateTotalDuration()
{
    double maxEndTime = 0.0;
    for (const auto &item : m_timelineItems) {
        double endTime = item.startTime + item.duration;
        maxEndTime = qMax(maxEndTime, endTime);
    }

    m_totalTimeLabel->setText(QString("총 시간: %1초").arg(maxEndTime, 0, 'f', 2));
    
    // 프리뷰 시간 레이블 업데이트
    QString timeStr = QString("00:00.000 / %1").arg(formatTime(maxEndTime));
    m_previewTimeLabel->setText(timeStr);
    m_playbackTimeLabel->setText(timeStr);
    
    // 좌측하단 재생 컨트롤의 시간 레이블 업데이트
    if (maxEndTime > 0) {
        int min = static_cast<int>(maxEndTime) / 60;
        int sec = static_cast<int>(maxEndTime) % 60;
        int tenth = static_cast<int>(maxEndTime * 10) % 10;
        m_previewTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
        m_previewTimerLabel->setStyleSheet("color: #4CAF50; font-size: 16px; font-family: monospace; padding: 2px;");
        
        // 재생 버튼 활성화 (타임라인에 데이터가 있으면)
        if (!m_isPlaying) {
            m_previewPlayBtn->setEnabled(true);
        }
    } else {
        m_previewTimerLabel->setText("0:00.0");
        m_previewTimerLabel->setStyleSheet("color: #666; font-size: 16px; font-family: monospace; padding: 2px;");
        if (!m_isPlaying) {
            m_previewPlayBtn->setEnabled(false);
        }
    }
}

QString MotionBuilderPage::formatTime(double seconds)
{
    int totalMs = static_cast<int>(seconds * 1000);
    int minutes = totalMs / 60000;
    int secs = (totalMs % 60000) / 1000;
    int ms = totalMs % 1000;
    return QString("%1:%2.%3").arg(minutes, 2, 10, QChar('0'))
                              .arg(secs, 2, 10, QChar('0'))
                              .arg(ms, 3, 10, QChar('0'));
}

MotionData MotionBuilderPage::buildMotionFromTimeline()
{
    MotionData motion;
    motion.motionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    motion.motionName = m_motionNameEdit->text().trimmed();
    motion.createdAt = QDateTime::currentDateTime();
    motion.speedMultiplier = 1.0;

    // 타임라인 항목들을 시간 순으로 정렬
    QVector<TimelineItem> sortedItems = m_timelineItems;
    std::sort(sortedItems.begin(), sortedItems.end(),
              [](const TimelineItem &a, const TimelineItem &b) {
                  return a.startTime < b.startTime;
              });

    // 각 타임라인 항목의 세션 데이터를 모션에 병합
    for (const auto &item : sortedItems) {
        if (!m_sessionMgr) continue;

        auto *session = m_sessionMgr->getSession(item.sessionId);
        if (!session) continue;

        // 세션 데이터를 시간 오프셋을 적용하여 모션에 추가
        if (item.type == RecordingMode::P2P) {
            for (auto it = session->p2pData.constBegin(); it != session->p2pData.constEnd(); ++it) {
                int axisNum = it.key();
                QVector<EditingPoint> offsetPoints;

                for (const auto &pt : it.value()) {
                    EditingPoint offsetPt = pt;
                    offsetPt.absoluteTime += item.startTime; // 시작 시간 오프셋 적용
                    offsetPoints.append(offsetPt);
                }

                // 기존 포인트와 병합
                if (motion.axisMotions.contains(axisNum)) {
                    motion.axisMotions[axisNum].append(offsetPoints);
                    // 시간 순으로 정렬
                    std::sort(motion.axisMotions[axisNum].begin(), motion.axisMotions[axisNum].end(),
                              [](const EditingPoint &a, const EditingPoint &b) {
                                  return a.absoluteTime < b.absoluteTime;
                              });
                } else {
                    motion.axisMotions[axisNum] = offsetPoints;
                }

                motion.axisEnabled[axisNum] = session->axisEnabled.value(axisNum, true);
            }
        } else if (item.type == RecordingMode::MIDI) {
            // MIDI 데이터를 EditingPoint로 변환
            for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
                int axisNum = it.key();
                QVector<EditingPoint> offsetPoints;

                for (const auto &sample : it.value()) {
                    EditingPoint pt;
                    pt.absoluteTime = sample.timestamp + item.startTime;
                    pt.position = sample.analogValue;
                    pt.torque = 0.0;
                    offsetPoints.append(pt);
                }

                if (motion.axisMotions.contains(axisNum)) {
                    motion.axisMotions[axisNum].append(offsetPoints);
                    std::sort(motion.axisMotions[axisNum].begin(), motion.axisMotions[axisNum].end(),
                              [](const EditingPoint &a, const EditingPoint &b) {
                                  return a.absoluteTime < b.absoluteTime;
                              });
                } else {
                    motion.axisMotions[axisNum] = offsetPoints;
                }

                motion.axisEnabled[axisNum] = session->axisEnabled.value(axisNum, true);
            }
        }
    }

    // 총 시간 계산
    double maxTime = 0.0;
    for (const auto &pts : motion.axisMotions) {
        for (const auto &pt : pts) {
            maxTime = qMax(maxTime, pt.absoluteTime);
        }
    }
    motion.totalDuration = maxTime;

    return motion;
}

void MotionBuilderPage::onGenerateMotion()
{
    QString name = m_motionNameEdit->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "경고", "모션 이름을 입력하세요.");
        return;
    }

    if (m_timelineItems.isEmpty()) {
        QMessageBox::warning(this, "경고", "타임라인에 항목을 추가하세요.");
        return;
    }

    MotionData motion = buildMotionFromTimeline();
    motion.motionName = name;

    if (m_sessionMgr) {
        m_sessionMgr->addMotion(motion);
    }

    refreshGeneratedMotionList();
    emit motionCreated(motion.motionId);
    QMessageBox::information(this, "완료", "모션이 생성되었습니다.");
}

void MotionBuilderPage::refreshGeneratedMotionList()
{
    m_generatedMotionList->clear();
    if (!m_sessionMgr) return;

    for (const auto &motion : m_sessionMgr->allMotions()) {
        m_generatedMotionList->addItem(motion.motionName);
        m_generatedMotionList->item(m_generatedMotionList->count() - 1)->setData(Qt::UserRole, motion.motionId);
    }
}

void MotionBuilderPage::onGeneratedMotionSelected()
{
    // 선택된 모션 정보 표시 등
}

void MotionBuilderPage::onDeleteMotion()
{
    auto *item = m_generatedMotionList->currentItem();
    if (!item || !m_sessionMgr) {
        QMessageBox::information(this, "알림", "삭제할 모션을 선택하세요.");
        return;
    }

    QString motionId = item->data(Qt::UserRole).toString();
    m_sessionMgr->removeMotion(motionId);
    refreshGeneratedMotionList();
}

void MotionBuilderPage::onDuplicateMotion()
{
    auto *item = m_generatedMotionList->currentItem();
    if (!item || !m_sessionMgr) {
        QMessageBox::information(this, "알림", "복제할 모션을 선택하세요.");
        return;
    }

    QString motionId = item->data(Qt::UserRole).toString();
    auto *motion = m_sessionMgr->getMotion(motionId);
    if (!motion) return;

    MotionData newMotion = *motion;
    newMotion.motionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    newMotion.motionName = motion->motionName + " (복사)";
    newMotion.createdAt = QDateTime::currentDateTime();

    m_sessionMgr->addMotion(newMotion);
    refreshGeneratedMotionList();
}

void MotionBuilderPage::onExportMotion()
{
    auto *item = m_generatedMotionList->currentItem();
    if (!item || !m_sessionMgr) {
        QMessageBox::information(this, "알림", "내보낼 모션을 선택하세요.");
        return;
    }

    QString motionId = item->data(Qt::UserRole).toString();
    auto *motion = m_sessionMgr->getMotion(motionId);
    if (!motion) return;

    QString savePath = QFileDialog::getSaveFileName(this, "모션 내보내기", motion->motionName + ".json", "JSON (*.json)");
    if (!savePath.isEmpty()) {
        QFile file(savePath);
        if (file.open(QIODevice::WriteOnly)) {
            QJsonDocument doc(motion->toJson());
            file.write(doc.toJson(QJsonDocument::Indented));
            file.close();
            QMessageBox::information(this, "완료", "모션이 내보내졌습니다.");
        }
    }
}

void MotionBuilderPage::onPlayMotion()
{
    auto *item = m_generatedMotionList->currentItem();
    if (!item || !m_sessionMgr) {
        QMessageBox::information(this, "알림", "재생할 모션을 선택하세요.");
        return;
    }

    QString motionId = item->data(Qt::UserRole).toString();
    auto *motion = m_sessionMgr->getMotion(motionId);
    if (!motion) return;

    // 엔진에 재생 요청 (실제 구현은 엔진 연결 시)
    QMessageBox::information(this, "재생", "재생 기능은 엔진 연결 시 활성화됩니다.");
}

void MotionBuilderPage::onPlayPreview()
{
    // 타임라인에 데이터가 있는지 확인
    if (m_timelineItems.isEmpty()) {
        QMessageBox::information(this, "알림", "재생할 데이터가 없습니다. 타임라인에 세션을 추가하세요.");
        return;
    }
    
    // 타임라인 데이터를 모션으로 변환
    MotionData motion = buildMotionFromTimeline();
    
    if (motion.axisMotions.isEmpty()) {
        QMessageBox::information(this, "알림", "재생할 데이터가 없습니다.");
        return;
    }
    
    // 세션 관리자에 모션 추가 (임시 모션으로 저장)
    if (m_sessionMgr) {
        m_sessionMgr->addMotion(motion);
    }
    
    // 재생 시작
    if (m_engine && m_sessionMgr) {
        m_isPlaying = true;
        m_currentMotionId = motion.motionId;
        m_playbackElapsed = 0.0;
        m_playbackDuration = motion.totalDuration;
        m_previewPlayBtn->setEnabled(false);
        m_previewStopBtn->setEnabled(true);
        m_previewStatusLabel->setText("재생 중...");
        m_previewStatusLabel->setStyleSheet("color: #2196F3; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // 재생 시작 시 타이머 레이블 초기화
        m_previewTimerLabel->setText("0:00.0");
        m_previewTimerLabel->setStyleSheet("color: #2196F3; font-size: 16px; font-family: monospace; padding: 2px;");
        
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
                    state.currentVelocity = 30.0;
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
        
        // 재생 시작 직후 모든 축의 초기 위치를 UI에 즉시 반영
        // 타이머 시작 후 약간의 지연을 두어 상태가 확실히 업데이트되도록 함
        QTimer::singleShot(50, this, [this, motion]() {
            if (m_axisModel) {
                for (int i = 0; i < m_axisModel->count(); ++i) {
                    const auto &axis = m_axisModel->getAxis(i);
                    int axisNum = axis.axisNumber;
                    
                    // 모션에 해당 축 데이터가 있는지 확인
                    if (motion.axisMotions.contains(axisNum) && !motion.axisMotions[axisNum].isEmpty()) {
                        if (m_motorStates.contains(axisNum)) {
                            // 모터 상태 변경 시그널 발생 (UI 업데이트 보장)
                            emit motorStateChanged(axisNum, m_motorStates[axisNum]);
                        }
                    }
                }
            }
        });
        
        // 시간바 초기화
        if (m_motionPreview) {
            m_motionPreview->setCurrentTime(0.0);
        }
        
        // 엔진에 재생 요청
        m_engine->startPlayback(motion.motionId);
    }
}

void MotionBuilderPage::onStopPlayback()
{
    // 재생 중이면 재생 정지
    if (m_isPlaying) {
        m_isPlaying = false;
        m_playbackTimer->stop();
        m_previewPlayBtn->setEnabled(true);
        m_previewStopBtn->setEnabled(false);
        m_previewStatusLabel->setText("재생 정지");
        m_previewStatusLabel->setStyleSheet("color: #FF9800; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // 재생 정지 시 엔진에 정지 명령
        if (m_engine) {
            m_engine->stopPlayback();
        }
        
        // 총 시간 표시로 복원
        if (m_playbackDuration > 0) {
            int min = static_cast<int>(m_playbackDuration) / 60;
            int sec = static_cast<int>(m_playbackDuration) % 60;
            int tenth = static_cast<int>(m_playbackDuration * 10) % 10;
            m_previewTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
            m_previewTimerLabel->setStyleSheet("color: #4CAF50; font-size: 16px; font-family: monospace; padding: 2px;");
        } else {
            m_previewTimerLabel->setText("0:00.0");
            m_previewTimerLabel->setStyleSheet("color: #666; font-size: 16px; font-family: monospace; padding: 2px;");
        }
        
        // 시간바 업데이트
        if (m_motionPreview) {
            m_motionPreview->setCurrentTime(m_playbackElapsed);
        }
    }
}

void MotionBuilderPage::onPlaybackTimer()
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
    m_previewTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
    m_previewTimerLabel->setStyleSheet("color: #2196F3; font-size: 16px; font-family: monospace; padding: 2px;");
    
    // 재생 완료 체크
    if (m_playbackElapsed >= m_playbackDuration) {
        m_playbackElapsed = m_playbackDuration;
        m_isPlaying = false;
        m_playbackTimer->stop();
        m_previewPlayBtn->setEnabled(true);
        m_previewStopBtn->setEnabled(false);
        m_previewStatusLabel->setText("재생 완료");
        m_previewStatusLabel->setStyleSheet("color: #4CAF50; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // 재생 완료 시 총 시간 표시로 복원
        if (m_playbackDuration > 0) {
            int min = static_cast<int>(m_playbackDuration) / 60;
            int sec = static_cast<int>(m_playbackDuration) % 60;
            int tenth = static_cast<int>(m_playbackDuration * 10) % 10;
            m_previewTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
            m_previewTimerLabel->setStyleSheet("color: #4CAF50; font-size: 16px; font-family: monospace; padding: 2px;");
        }
        
        // 재생 완료 시 시간바를 마지막 위치로 이동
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
        state.currentVelocity = 30.0;  // 기본 속도
        m_motorStates[axisNum] = state;
        
        // 모터 제어 (항상 실행)
        double velocity = 30.0;  // 기본 속도 (deg/s)
        m_engine->moveAbsolute(axisNum, targetPosition, velocity);
        
        // 모터 상태 변경 시그널 발생 (타이머 샘플링 주기마다 업데이트)
        emit motorStateChanged(axisNum, state);
    }
}

void MotionBuilderPage::onSystemStateChanged(SystemState state)
{
    // 재생 중이었는데 Ready 상태로 변경되면 재생 완료로 간주
    if (m_isPlaying && state == SystemState::Ready) {
        m_isPlaying = false;
        m_playbackTimer->stop();
        m_previewPlayBtn->setEnabled(true);
        m_previewStopBtn->setEnabled(false);
        m_previewStatusLabel->setText("재생 완료");
        m_previewStatusLabel->setStyleSheet("color: #4CAF50; font-size: 14px; font-weight: bold; padding: 4px;");
        
        // 재생 완료 시 총 시간 표시로 복원
        if (m_playbackDuration > 0) {
            int min = static_cast<int>(m_playbackDuration) / 60;
            int sec = static_cast<int>(m_playbackDuration) % 60;
            int tenth = static_cast<int>(m_playbackDuration * 10) % 10;
            m_previewTimerLabel->setText(QString("%1:%2.%3").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0')).arg(tenth));
            m_previewTimerLabel->setStyleSheet("color: #4CAF50; font-size: 16px; font-family: monospace; padding: 2px;");
        }
        
        // 재생 완료 시 시간바를 마지막 위치로 이동
        if (m_motionPreview) {
            m_motionPreview->setCurrentTime(m_playbackDuration);
        }
    }
}

void MotionBuilderPage::updateMotionPreview()
{
    if (!m_motionPreview || !m_axisModel) return;

    m_motionPreview->clearAll();

    // 타임라인 항목들을 시간 순으로 정렬
    QVector<TimelineItem> sortedItems = m_timelineItems;
    std::sort(sortedItems.begin(), sortedItems.end(),
              [](const TimelineItem &a, const TimelineItem &b) {
                  return a.startTime < b.startTime;
              });

    // 축별로 모든 타임라인 항목의 포인트를 수집
    QMap<int, QVector<QPair<double, double>>> axisPoints;  // 축별 포인트 수집
    QMap<int, QVector<QPair<double, double>>> axisOriginalPoints;  // P2P 원본 포인트
    QMap<int, QString> axisNames;  // 축 이름
    QMap<int, bool> axisIsP2P;  // P2P 데이터인지 여부

    // 각 타임라인 항목의 데이터를 수집
    for (const auto &item : sortedItems) {
        if (!m_sessionMgr) continue;

        auto *session = m_sessionMgr->getSession(item.sessionId);
        if (!session) continue;

        if (item.type == RecordingMode::P2P) {
            for (auto it = session->p2pData.constBegin(); it != session->p2pData.constEnd(); ++it) {
                int axisNum = it.key();
                QString axisName = m_axisModel ? QString("축 %1").arg(axisNum) : QString("Axis %1").arg(axisNum);
                
                if (!axisNames.contains(axisNum)) {
                    axisNames[axisNum] = axisName;
                    axisIsP2P[axisNum] = true;
                }
                
                // 포인트 수집 (시간 오프셋 적용)
                for (const auto &pt : it.value()) {
                    axisPoints[axisNum].append(qMakePair(pt.absoluteTime + item.startTime, pt.position));
                }
                
                // 원본 포인트 수집 (P2P의 경우)
                if (session->originalP2PData.contains(axisNum)) {
                    for (const auto &pt : session->originalP2PData[axisNum]) {
                        axisOriginalPoints[axisNum].append(qMakePair(pt.absoluteTime + item.startTime, pt.position));
                    }
                }
            }
        } else if (item.type == RecordingMode::MIDI) {
            for (auto it = session->midiData.constBegin(); it != session->midiData.constEnd(); ++it) {
                int axisNum = it.key();
                QString axisName = m_axisModel ? QString("축 %1").arg(axisNum) : QString("Axis %1").arg(axisNum);
                
                if (!axisNames.contains(axisNum)) {
                    axisNames[axisNum] = axisName;
                    axisIsP2P[axisNum] = false;
                }
                
                // 포인트 수집 (시간 오프셋 적용)
                for (const auto &sample : it.value()) {
                    axisPoints[axisNum].append(qMakePair(sample.timestamp + item.startTime, sample.analogValue));
                }
            }
        }
    }

    // 수집한 데이터를 시간 순으로 정렬하고 프리뷰에 설정
    for (auto it = axisPoints.constBegin(); it != axisPoints.constEnd(); ++it) {
        int axisNum = it.key();
        QVector<QPair<double, double>> sortedPoints = it.value();
        
        // 시간 순으로 정렬
        std::sort(sortedPoints.begin(), sortedPoints.end(),
                  [](const QPair<double, double> &a, const QPair<double, double> &b) {
                      return a.first < b.first;
                  });
        
        QString axisName = axisNames.value(axisNum, QString("Axis %1").arg(axisNum));
        
        if (axisIsP2P.value(axisNum, false)) {
            // P2P 데이터
            QVector<QPair<double, double>> sortedOriginalPoints = axisOriginalPoints.value(axisNum);
            std::sort(sortedOriginalPoints.begin(), sortedOriginalPoints.end(),
                      [](const QPair<double, double> &a, const QPair<double, double> &b) {
                          return a.first < b.first;
                      });
            m_motionPreview->setP2PData(axisNum, axisName, sortedPoints, sortedOriginalPoints);
        } else {
            // MIDI 데이터
            m_motionPreview->setSessionData(axisNum, axisName, sortedPoints);
        }
    }

    // 총 시간 설정
    double maxEndTime = 0.0;
    for (const auto &item : m_timelineItems) {
        double endTime = item.startTime + item.duration;
        maxEndTime = qMax(maxEndTime, endTime);
    }
    m_motionPreview->setVisibleDuration(qMax(maxEndTime, 10.0));
}
