#include "InitializationPage.h"
#include "../../engine/Protocol.h"
#include "../../core/InitOptions.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QJsonArray>
#include <QSpinBox>
#include <QFormLayout>
#include <QMessageBox>
#include <algorithm>

InitializationPage::InitializationPage(EngineClient *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    setupUi();
}

void InitializationPage::setAxisModel(AxisConfigModel *model)
{
    m_model = model;
    refreshAxisList();
}

void InitializationPage::setupUi()
{
    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(12);

    // 좌측: 시퀀스 순서
    auto *leftPanel = new QWidget(this);
    auto *leftLayout = new QVBoxLayout(leftPanel);

    auto *seqLabel = new QLabel("초기화 시퀀스", this);
    seqLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #eee; padding: 4px;");
    leftLayout->addWidget(seqLabel);

    m_sequenceList = new QListWidget(this);
    m_sequenceList->setDragDropMode(QAbstractItemView::InternalMove);
    m_sequenceList->setStyleSheet(
        "QListWidget { background: #252525; color: #ccc; border: 1px solid #444; }"
        "QListWidget::item { padding: 6px; border-bottom: 1px solid #333; }"
        "QListWidget::item:selected { background: #1565C0; }"
    );
    leftLayout->addWidget(m_sequenceList);

    auto *seqBtnLayout = new QHBoxLayout();
    m_moveUpBtn = new QPushButton("위로", this);
    m_moveUpBtn->setStyleSheet("QPushButton { background: #444; color: #ccc; padding: 4px 12px; border-radius: 3px; } QPushButton:hover { background: #555; }");
    connect(m_moveUpBtn, &QPushButton::clicked, this, &InitializationPage::onMoveUp);

    m_moveDownBtn = new QPushButton("아래로", this);
    m_moveDownBtn->setStyleSheet(m_moveUpBtn->styleSheet());
    connect(m_moveDownBtn, &QPushButton::clicked, this, &InitializationPage::onMoveDown);

    seqBtnLayout->addWidget(m_moveUpBtn);
    seqBtnLayout->addWidget(m_moveDownBtn);
    leftLayout->addLayout(seqBtnLayout);

    // 명령 버튼
    auto *cmdGroup = new QGroupBox("초기화 명령", this);
    cmdGroup->setStyleSheet(
        "QGroupBox { color: #ccc; border: 1px solid #555; border-radius: 4px; margin-top: 8px; padding-top: 16px; }"
        "QGroupBox::title { subcontrol-origin: margin; padding: 0 6px; }"
    );
    auto *cmdLayout = new QVBoxLayout(cmdGroup);

    m_initAllBtn = new QPushButton("전체 초기화", this);
    m_initAllBtn->setStyleSheet(
        "QPushButton { background: #1565C0; color: white; font-weight: bold; padding: 10px; border-radius: 4px; font-size: 14px; }"
        "QPushButton:hover { background: #1976D2; }"
    );
    connect(m_initAllBtn, &QPushButton::clicked, this, &InitializationPage::onInitAll);

    m_initSelectedBtn = new QPushButton("선택 축 초기화", this);
    m_initSelectedBtn->setStyleSheet(
        "QPushButton { background: #455A64; color: white; font-weight: bold; padding: 8px; border-radius: 4px; }"
        "QPushButton:hover { background: #607D8B; }"
    );
    connect(m_initSelectedBtn, &QPushButton::clicked, this, &InitializationPage::onInitSelected);

    m_forceInitBtn = new QPushButton("강제 초기화", this);
    m_forceInitBtn->setStyleSheet(
        "QPushButton { background: #7B1FA2; color: white; font-weight: bold; padding: 8px; border-radius: 4px; }"
        "QPushButton:hover { background: #9C27B0; }"
    );
    connect(m_forceInitBtn, &QPushButton::clicked, this, &InitializationPage::onForceInit);

    cmdLayout->addWidget(m_initAllBtn);
    cmdLayout->addWidget(m_initSelectedBtn);
    cmdLayout->addWidget(m_forceInitBtn);
    leftLayout->addWidget(cmdGroup);

    // 초기화 옵션 그룹
    m_optionsGroup = new QGroupBox("초기화 옵션", this);
    m_optionsGroup->setStyleSheet(cmdGroup->styleSheet());
    auto *optionsLayout = new QVBoxLayout(m_optionsGroup);
    
    m_parallelInitCheck = new QCheckBox("모든 축 동시 초기화", this);
    m_parallelInitCheck->setStyleSheet("QCheckBox { color: #ccc; }");
    optionsLayout->addWidget(m_parallelInitCheck);
    
    m_autoRetryCheck = new QCheckBox("실패 시 자동 재시도", this);
    m_autoRetryCheck->setChecked(true);
    m_autoRetryCheck->setStyleSheet("QCheckBox { color: #ccc; }");
    optionsLayout->addWidget(m_autoRetryCheck);
    
    m_skipOnErrorCheck = new QCheckBox("에러 발생 축 건너뛰기", this);
    m_skipOnErrorCheck->setStyleSheet("QCheckBox { color: #ccc; }");
    optionsLayout->addWidget(m_skipOnErrorCheck);
    
    m_skipInitializedCheck = new QCheckBox("이미 초기화된 축 건너뛰기", this);
    m_skipInitializedCheck->setStyleSheet("QCheckBox { color: #ccc; }");
    optionsLayout->addWidget(m_skipInitializedCheck);
    
    m_detailedLogCheck = new QCheckBox("상세 로그 표시", this);
    m_detailedLogCheck->setChecked(true);
    m_detailedLogCheck->setStyleSheet("QCheckBox { color: #ccc; }");
    optionsLayout->addWidget(m_detailedLogCheck);
    
    m_parallelBrakeCheck = new QCheckBox("브레이크 동시 해제", this);
    m_parallelBrakeCheck->setStyleSheet("QCheckBox { color: #ccc; }");
    optionsLayout->addWidget(m_parallelBrakeCheck);
    
    auto *retryLayout = new QHBoxLayout();
    retryLayout->addWidget(new QLabel("최대 재시도:", this));
    m_maxRetrySpin = new QSpinBox(this);
    m_maxRetrySpin->setRange(1, 10);
    m_maxRetrySpin->setValue(3);
    m_maxRetrySpin->setStyleSheet("QSpinBox { background: #333; color: #ccc; border: 1px solid #555; padding: 4px; }");
    retryLayout->addWidget(m_maxRetrySpin);
    retryLayout->addWidget(new QLabel("회", this));
    retryLayout->addStretch();
    optionsLayout->addLayout(retryLayout);
    
    auto *delayLayout = new QHBoxLayout();
    delayLayout->addWidget(new QLabel("재시도 지연:", this));
    m_retryDelaySpin = new QSpinBox(this);
    m_retryDelaySpin->setRange(100, 10000);
    m_retryDelaySpin->setValue(1000);
    m_retryDelaySpin->setSuffix(" ms");
    m_retryDelaySpin->setStyleSheet("QSpinBox { background: #333; color: #ccc; border: 1px solid #555; padding: 4px; }");
    delayLayout->addWidget(m_retryDelaySpin);
    delayLayout->addStretch();
    optionsLayout->addLayout(delayLayout);
    
    leftLayout->addWidget(m_optionsGroup);

    // 우측: 진행 상태
    auto *rightPanel = new QWidget(this);
    auto *rightLayout = new QVBoxLayout(rightPanel);

    auto *statusLabel = new QLabel("초기화 진행 상태", this);
    statusLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #eee; padding: 4px;");
    rightLayout->addWidget(statusLabel);

    // 전체 진행률
    m_overallProgressLabel = new QLabel("전체 진행률: 0%", this);
    m_overallProgressLabel->setStyleSheet("color: #aaa; font-size: 13px; padding: 4px;");
    rightLayout->addWidget(m_overallProgressLabel);

    m_overallProgressBar = new QProgressBar(this);
    m_overallProgressBar->setRange(0, 100);
    m_overallProgressBar->setValue(0);
    m_overallProgressBar->setFixedHeight(24);
    m_overallProgressBar->setStyleSheet(
        "QProgressBar { background: #333; border: 1px solid #555; border-radius: 4px; text-align: center; color: white; }"
        "QProgressBar::chunk { background: #1565C0; border-radius: 3px; }"
    );
    rightLayout->addWidget(m_overallProgressBar);

    // ─── 초기화 단계 개요 테이블 ───
    auto *overviewLabel = new QLabel("초기화 단계 개요", this);
    overviewLabel->setStyleSheet("color: #aaa; font-size: 13px; font-weight: bold; padding: 4px;");
    rightLayout->addWidget(overviewLabel);

    m_overviewTable = new QTableWidget(this);
    m_overviewTable->setRowCount(7);
    m_overviewTable->setColumnCount(1); // 단계 이름만 (축은 동적 추가)
    m_overviewTable->setHorizontalHeaderLabels({"단계"});
    m_overviewTable->verticalHeader()->setVisible(false);
    m_overviewTable->verticalHeader()->setDefaultSectionSize(24);
    m_overviewTable->horizontalHeader()->setDefaultSectionSize(90);
    m_overviewTable->horizontalHeader()->setMinimumSectionSize(70);
    m_overviewTable->horizontalHeader()->setMaximumHeight(28);
    m_overviewTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_overviewTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_overviewTable->setMaximumHeight(220);

    QFont overviewFont = m_overviewTable->font();
    overviewFont.setPointSize(9);
    m_overviewTable->setFont(overviewFont);

    m_overviewTable->setStyleSheet(
        "QTableWidget { background: #1a1a2e; color: #ccc; gridline-color: #333; border: 1px solid #444; font-size: 9pt; }"
        "QTableWidget::item { padding: 2px 4px; }"
        "QHeaderView::section { background: #2a2a3e; color: #aaa; border: 1px solid #444; padding: 2px 4px; font-size: 9pt; font-weight: bold; }"
    );

    // 초기 단계 이름 채우기
    QStringList stepNames = {
        "1. 통신연결 확인", "2. 모터응답 확인", "3. 브레이크 해제",
        "4. 센서 확인", "5. 원점이동", "6. 초기위치 이동", "7. READY"
    };
    for (int r = 0; r < stepNames.size(); ++r) {
        auto *item = new QTableWidgetItem(stepNames[r]);
        item->setForeground(QColor("#bbb"));
        m_overviewTable->setItem(r, 0, item);
    }
    m_overviewTable->setColumnWidth(0, 130);

    rightLayout->addWidget(m_overviewTable);

    // ─── 축별 상태 테이블 ───
    auto *axisStatusLabel = new QLabel("축별 초기화 상태", this);
    axisStatusLabel->setStyleSheet("color: #aaa; font-size: 13px; font-weight: bold; padding: 4px;");
    rightLayout->addWidget(axisStatusLabel);

    m_statusTable = new QTableWidget(this);
    m_statusTable->setColumnCount(6);
    m_statusTable->setHorizontalHeaderLabels({"축", "초기화순서", "단계", "진행률", "상태", "비고"});
    m_statusTable->horizontalHeader()->setStretchLastSection(true);
    m_statusTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_statusTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_statusTable->verticalHeader()->setDefaultSectionSize(24);
    m_statusTable->verticalHeader()->setVisible(false);
    m_statusTable->horizontalHeader()->setMaximumHeight(28);

    QFont statusFont = m_statusTable->font();
    statusFont.setPointSize(9);
    m_statusTable->setFont(statusFont);

    m_statusTable->setStyleSheet(
        "QTableWidget { background: #252525; color: #ccc; gridline-color: #333; border: 1px solid #444; font-size: 9pt; }"
        "QTableWidget::item { padding: 2px 4px; }"
        "QHeaderView::section { background: #333; color: #aaa; border: 1px solid #444; padding: 2px 4px; font-size: 9pt; font-weight: bold; }"
    );
    rightLayout->addWidget(m_statusTable);

    // 로그
    auto *logLabel = new QLabel("초기화 로그", this);
    logLabel->setStyleSheet("color: #aaa; font-size: 13px; padding: 4px;");
    rightLayout->addWidget(logLabel);

    m_logTextEdit = new QTextEdit(this);
    m_logTextEdit->setReadOnly(true);
    m_logTextEdit->setMaximumHeight(150);
    m_logTextEdit->setStyleSheet(
        "QTextEdit { background: #1a1a1a; color: #aaa; border: 1px solid #444; font-family: monospace; font-size: 11px; }"
    );
    rightLayout->addWidget(m_logTextEdit);

    mainLayout->addWidget(leftPanel, 1);
    mainLayout->addWidget(rightPanel, 2);

    setStyleSheet("background-color: #1e1e1e;");
}

void InitializationPage::refreshAxisList()
{
    m_sequenceList->clear();
    m_initStates.clear();
    if (!m_model) return;

    // initOrder 기준으로 정렬할 인덱스 목록 생성
    QVector<int> sortedIndices;
    for (int i = 0; i < m_model->count(); ++i) {
        sortedIndices.append(i);
    }
    std::sort(sortedIndices.begin(), sortedIndices.end(), [this](int a, int b) {
        return m_model->getAxis(a).initOrder < m_model->getAxis(b).initOrder;
    });

    for (int idx : sortedIndices) {
        const auto &axis = m_model->getAxis(idx);
        auto *listItem = new QListWidgetItem(QString("[순서:%1] [축%2] %3")
            .arg(axis.initOrder)
            .arg(axis.axisNumber)
            .arg(axis.axisName));
        listItem->setData(Qt::UserRole, axis.axisNumber); // 축 번호를 데이터로 저장
        m_sequenceList->addItem(listItem);

        AxisInitState state;
        state.axisNumber = axis.axisNumber;
        state.axisName = axis.axisName;
        state.initOrder = axis.initOrder;
        state.sensorEnabled = axis.sensorEnabled;
        state.totalSteps = 7;  // 7단계 프로세스
        // 명시적으로 초기화 상태를 대기 상태로 설정
        state.currentStep = 0;
        state.progress = 0.0;
        state.completed = false;
        state.failed = false;
        state.skipped = false;
        state.retryCount = 0;
        state.failReason.clear();
        state.currentStepName.clear();
        m_initStates[axis.axisNumber] = state;
    }
    updateProgressDisplay();
}

void InitializationPage::setInitProgress(int axisNumber, int step, double progress)
{
    if (m_initStates.contains(axisNumber)) {
        auto &axisState = m_initStates[axisNumber];
        
        // 재시도 감지: 이전 단계가 더 높았는데 다시 처음(CommunicationCheck)으로 돌아온 경우
        if (step == static_cast<int>(InitStep::CommunicationCheck) && progress < 1.0 &&
            axisState.currentStep > 0 && !axisState.completed) {
            axisState.retryCount++;
            axisState.failed = false;  // 실패 상태 리셋 (재시도 중)
            axisState.skipped = false;
            axisState.failReason.clear();
            m_logTextEdit->append(QString("<span style='color:#FF9800; font-weight:bold;'>[축 %1] ⟳ 재시도 #%2 시작...</span>")
                                 .arg(axisNumber).arg(axisState.retryCount));
        }
        
        axisState.currentStep = step;
        axisState.progress = progress;
        
        // 단계 이름 설정
        InitStep initStep = static_cast<InitStep>(step);
        axisState.currentStepName = InitOptions::initStepToString(initStep);
        
        if (m_currentOptions.showDetailedLog) {
            m_logTextEdit->append(QString("[축 %1] %2 - %3%")
                                  .arg(axisNumber)
                                  .arg(axisState.currentStepName)
                                  .arg(progress, 0, 'f', 1));
        }
    }
    updateProgressDisplay();
}

void InitializationPage::setInitCompleted(int axisNumber)
{
    if (m_initStates.contains(axisNumber)) {
        m_initStates[axisNumber].completed = true;
        m_initStates[axisNumber].progress = 100.0;
        m_initStates[axisNumber].failed = false;   // 완료되면 실패 상태 리셋
        m_initStates[axisNumber].skipped = false;   // 완료되면 건너뛰기 상태 리셋
        m_logTextEdit->append(QString("<span style='color:#4CAF50'>[축 %1] ✓ 초기화 완료</span>").arg(axisNumber));
    }
    updateProgressDisplay();

    if (allInitialized()) {
        // 전체 완료 통계
        int completedCount = 0;
        int skippedCount = 0;
        for (const auto &state : m_initStates) {
            if (state.completed) completedCount++;
            if (state.skipped || (state.failed && !state.completed)) skippedCount++;
        }
        
        emit initializationComplete();
        
        if (skippedCount > 0) {
            m_logTextEdit->append(QString("<span style='color:#FF9800; font-weight:bold;'>═══ 초기화 완료 (%1개 성공, %2개 건너뜀) ═══</span>")
                                 .arg(completedCount).arg(skippedCount));
        } else {
            m_logTextEdit->append("<span style='color:#4CAF50; font-weight:bold;'>═══ 모든 축 초기화 완료! ═══</span>");
        }
    }
}

void InitializationPage::setInitFailed(int axisNumber, const QString &reason)
{
    if (m_initStates.contains(axisNumber)) {
        auto &axisState = m_initStates[axisNumber];
        axisState.failed = true;
        axisState.failReason = reason;
        
        if (m_currentOptions.skipOnError) {
            // 에러 건너뛰기 활성화: 실패 축을 건너뛰고 계속 진행
            axisState.skipped = true;
            m_logTextEdit->append(QString("<span style='color:#FF9800; font-weight:bold;'>[축 %1] 초기화 실패 → 건너뛰기: %2</span>")
                                 .arg(axisNumber).arg(reason));
        } else {
            m_logTextEdit->append(QString("<span style='color:#F44336; font-weight:bold;'>[축 %1] 초기화 실패: %2</span>")
                                 .arg(axisNumber).arg(reason));
        }
    }
    updateProgressDisplay();
    
    // skipOnError 활성화 시, 나머지 축이 모두 완료되면 전체 완료 처리
    if (m_currentOptions.skipOnError && allInitialized()) {
        int completedCount = 0;
        int skippedCount = 0;
        for (const auto &state : m_initStates) {
            if (state.completed) completedCount++;
            if (state.skipped || state.failed) skippedCount++;
        }
        emit initializationComplete();
        m_logTextEdit->append(QString("<span style='color:#FF9800; font-weight:bold;'>초기화 완료 (%1개 성공, %2개 건너뜀)</span>")
                             .arg(completedCount).arg(skippedCount));
    }
}

bool InitializationPage::allInitialized() const
{
    for (const auto &state : m_initStates) {
        if (state.completed) continue;  // 완료된 축 OK
        // skipOnError 활성화 시, 실패하거나 건너뛴 축도 완료로 간주
        if (m_currentOptions.skipOnError && (state.failed || state.skipped)) continue;
        return false;  // 아직 완료되지 않은 축이 있음
    }
    return !m_initStates.isEmpty();
}

void InitializationPage::updateProgressDisplay()
{
    m_statusTable->setRowCount(0);

    int completedCount = 0;
    double totalProgress = 0;

    // initOrder 순으로 정렬
    QList<int> axisKeys = m_initStates.keys();
    std::sort(axisKeys.begin(), axisKeys.end(), [this](int a, int b) {
        return m_initStates[a].initOrder < m_initStates[b].initOrder;
    });

    for (int axisNum : axisKeys) {
        const auto &state = m_initStates[axisNum];
        int row = m_statusTable->rowCount();
        m_statusTable->insertRow(row);

        m_statusTable->setItem(row, 0, new QTableWidgetItem(QString("[%1] %2").arg(state.axisNumber).arg(state.axisName)));
        m_statusTable->setItem(row, 1, new QTableWidgetItem(QString::number(state.initOrder)));

        // 단계 표시: 통신확인+모터응답 동시 진행 표시
        QString stepText;
        int curStep = state.currentStep;
        if (curStep == static_cast<int>(InitStep::CommunicationCheck) && state.progress > 0 && !state.completed) {
            stepText = QString("통신+모터응답 (동시) (%1/%2)").arg(curStep).arg(state.totalSteps);
        } else if (!state.currentStepName.isEmpty()) {
            stepText = QString("%1 (%2/%3)").arg(state.currentStepName).arg(curStep).arg(state.totalSteps);
        } else {
            stepText = QString("%1/%2").arg(curStep).arg(state.totalSteps);
        }
        m_statusTable->setItem(row, 2, new QTableWidgetItem(stepText));
        m_statusTable->setItem(row, 3, new QTableWidgetItem(QString("%1%").arg(state.progress, 0, 'f', 1)));

        QString statusText;
        QColor rowColor;
        if (state.completed) {
            statusText = "완료";
            rowColor = QColor(76, 175, 80, 40);
            completedCount++;
        } else if (state.skipped) {
            statusText = "건너뜀";
            rowColor = QColor(255, 152, 0, 40);
            completedCount++;  // 건너뛴 축도 전체 진행률에서 완료로 간주
        } else if (state.failed) {
            statusText = "실패";
            rowColor = QColor(244, 67, 54, 40);
        } else if (state.retryCount > 0 && state.progress > 0) {
            statusText = QString("재시도 #%1").arg(state.retryCount);
            rowColor = QColor(255, 152, 0, 30);
        } else if (state.progress > 0) {
            statusText = "진행 중";
            rowColor = QColor(33, 150, 243, 40);
        } else {
            statusText = "대기";
            rowColor = QColor(128, 128, 128, 20);
        }
        m_statusTable->setItem(row, 4, new QTableWidgetItem(statusText));
        
        // 비고: 실패 이유 또는 건너뛰기/재시도 정보
        QString noteText;
        if (state.failed || state.skipped) {
            noteText = state.failReason;
        } else if (state.retryCount > 0) {
            noteText = QString("재시도 %1회").arg(state.retryCount);
        }
        m_statusTable->setItem(row, 5, new QTableWidgetItem(noteText));

        for (int c = 0; c < m_statusTable->columnCount(); ++c) {
            if (auto *item = m_statusTable->item(row, c))
                item->setBackground(rowColor);
        }

        totalProgress += state.progress;
    }

    // 전체 진행률
    int axisCount = m_initStates.size();
    double overall = axisCount > 0 ? totalProgress / axisCount : 0;
    m_overallProgressBar->setValue(static_cast<int>(overall));
    m_overallProgressLabel->setText(QString("전체 진행률: %1% (%2/%3 완료)")
                                       .arg(overall, 0, 'f', 1)
                                       .arg(completedCount)
                                       .arg(axisCount));

    // 개요 테이블 업데이트
    updateOverviewDisplay();
}

void InitializationPage::updateOverviewDisplay()
{
    if (!m_overviewTable || m_initStates.isEmpty()) return;

    // initOrder 순으로 정렬된 축 목록
    QList<int> axisNumbers = m_initStates.keys();
    std::sort(axisNumbers.begin(), axisNumbers.end(), [this](int a, int b) {
        return m_initStates[a].initOrder < m_initStates[b].initOrder;
    });

    int axisCount = axisNumbers.size();
    m_overviewTable->setColumnCount(1 + axisCount);

    QStringList headers;
    headers << "단계";
    for (int axisNum : axisNumbers) {
        const auto &state = m_initStates[axisNum];
        headers << QString("%1\n(순서:%2)").arg(state.axisName).arg(state.initOrder);
    }
    m_overviewTable->setHorizontalHeaderLabels(headers);
    m_overviewTable->setColumnWidth(0, 130);
    for (int c = 1; c <= axisCount; ++c) {
        m_overviewTable->setColumnWidth(c, 80);
    }

    // 7개 초기화 단계 정의 (강제 초기화는 별도 기능으로 단계 개요에 포함하지 않음)
    struct StepDef {
        InitStep step;
        QString name;
    };
    QList<StepDef> stepDefs = {
        {InitStep::CommunicationCheck, "1. 통신연결 확인"},
        {InitStep::MotorResponseCheck, "2. 모터응답 확인"},
        {InitStep::BrakeRelease,       "3. 브레이크 해제"},
        {InitStep::SensorCheck,        "4. 센서 확인"},
        {InitStep::Homing,             "5. 원점이동"},
        {InitStep::MoveToInitial,      "6. 초기위치 이동"},
        {InitStep::Ready,              "7. READY"}
    };

    m_overviewTable->setRowCount(stepDefs.size());

    for (int row = 0; row < stepDefs.size(); ++row) {
        const auto &sd = stepDefs[row];
        int sdNum = static_cast<int>(sd.step);

        // 첫 번째 열: 단계 이름
        auto *nameItem = new QTableWidgetItem(sd.name);
        nameItem->setForeground(QColor("#bbb"));
        nameItem->setBackground(QColor(26, 26, 46));
        m_overviewTable->setItem(row, 0, nameItem);

        // 각 축의 해당 단계 상태
        for (int col = 0; col < axisCount; ++col) {
            int axisNum = axisNumbers[col];
            const auto &state = m_initStates[axisNum];
            int curStepNum = state.currentStep;

            QString statusText;
            QColor bgColor;
            QColor textColor;

            // 센서 미사용 시 센서확인/원점이동 건너뜀
            bool isSkipped = (!state.sensorEnabled &&
                              (sd.step == InitStep::SensorCheck || sd.step == InitStep::Homing));

            if (state.skipped && !state.completed) {
                // 에러로 건너뛴 축
                statusText = QString::fromUtf8("⊘");
                bgColor = QColor(255, 152, 0, 50);
                textColor = QColor(255, 152, 0);
            } else if (state.completed) {
                if (isSkipped) {
                    statusText = "-";
                    bgColor = QColor(40, 40, 50);
                    textColor = QColor(80, 80, 100);
                } else {
                    statusText = QString::fromUtf8("✓");
                    bgColor = QColor(76, 175, 80, 50);
                    textColor = QColor(76, 175, 80);
                }
            } else if (isSkipped) {
                statusText = "-";
                bgColor = QColor(40, 40, 50);
                textColor = QColor(80, 80, 100);
            } else if (state.failed && curStepNum == sdNum) {
                statusText = QString::fromUtf8("✗");
                bgColor = QColor(244, 67, 54, 50);
                textColor = QColor(244, 67, 54);
            } else {
                // 통신확인 + 모터응답확인은 동시 진행
                bool isParallelStep = (sd.step == InitStep::CommunicationCheck ||
                                       sd.step == InitStep::MotorResponseCheck);

                if (isParallelStep) {
                    // 두 단계가 동시 진행: BrakeRelease 이상이면 완료, CommunicationCheck 진행 중이면 둘 다 진행중
                    if (curStepNum >= static_cast<int>(InitStep::BrakeRelease)) {
                        statusText = QString::fromUtf8("✓");
                        bgColor = QColor(76, 175, 80, 50);
                        textColor = QColor(76, 175, 80);
                    } else if (curStepNum >= static_cast<int>(InitStep::CommunicationCheck) && state.progress > 0) {
                        statusText = QString::fromUtf8("◉");
                        bgColor = QColor(33, 150, 243, 50);
                        textColor = QColor(33, 150, 243);
                    } else {
                        statusText = QString::fromUtf8("○");
                        bgColor = QColor(40, 40, 50);
                        textColor = QColor(100, 100, 120);
                    }
                } else {
                    if (curStepNum > sdNum) {
                        statusText = QString::fromUtf8("✓");
                        bgColor = QColor(76, 175, 80, 50);
                        textColor = QColor(76, 175, 80);
                    } else if (curStepNum == sdNum && state.progress > 0) {
                        statusText = QString::fromUtf8("◉");
                        bgColor = QColor(33, 150, 243, 50);
                        textColor = QColor(33, 150, 243);
                    } else {
                        statusText = QString::fromUtf8("○");
                        bgColor = QColor(40, 40, 50);
                        textColor = QColor(100, 100, 120);
                    }
                }
            }

            auto *item = new QTableWidgetItem(statusText);
            item->setBackground(bgColor);
            item->setForeground(textColor);
            item->setTextAlignment(Qt::AlignCenter);
            QFont f = item->font();
            f.setPointSize(11);
            item->setFont(f);
            m_overviewTable->setItem(row, 1 + col, item);
        }
    }
}

void InitializationPage::onInitAll()
{
    if (!m_engine || !m_model) {
        m_logTextEdit->append("<span style='color:#F44336'>오류: 엔진 또는 모델이 설정되지 않았습니다.</span>");
        return;
    }

    // 초기화 옵션 먼저 가져오기
    InitOptions options = getInitOptions();
    m_currentOptions = options;

    // 시퀀스 순서대로 초기화
    QJsonArray sequence;
    for (int i = 0; i < m_sequenceList->count(); ++i) {
        int axisNum = m_sequenceList->item(i)->data(Qt::UserRole).toInt();
        sequence.append(axisNum);
    }

    if (sequence.isEmpty()) {
        m_logTextEdit->append("<span style='color:#F44336'>오류: 초기화할 축이 없습니다. 축 정보를 먼저 입력하세요.</span>");
        return;
    }

    // === 이미 초기화된 축 건너뛰기 ===
    if (options.skipIfAlreadyInitialized) {
        QJsonArray filtered;
        for (int i = 0; i < sequence.size(); ++i) {
            int axisNum = sequence[i].toInt();
            if (m_initStates.contains(axisNum) && m_initStates[axisNum].completed) {
                m_logTextEdit->append(QString("<span style='color:#FF9800'>[축 %1] 이미 초기화됨 — 건너뛰기</span>").arg(axisNum));
                continue;
            }
            filtered.append(axisNum);
        }
        sequence = filtered;
        if (sequence.isEmpty()) {
            m_logTextEdit->append("<span style='color:#4CAF50; font-weight:bold;'>모든 축이 이미 초기화되어 있습니다.</span>");
            return;
        }
    }

    // 시퀀스에 포함된 축의 상태만 초기화
    for (int i = 0; i < sequence.size(); ++i) {
        int axisNum = sequence[i].toInt();
        if (m_initStates.contains(axisNum)) {
            auto &state = m_initStates[axisNum];
            state.completed = false;
            state.failed = false;
            state.skipped = false;
            state.retryCount = 0;
            state.progress = 0;
            state.currentStep = 0;
            state.failReason.clear();
            state.currentStepName.clear();
        }
    }

    m_logTextEdit->clear();
    m_logTextEdit->append("<b>═══ 전체 초기화 시작 ═══</b>");
    
    // 활성화된 옵션 표시
    if (options.mode == InitMode::Parallel) {
        m_logTextEdit->append("<span style='color:#42A5F5'>▶ 모드: 모든 축 동시 초기화 (순서 무시)</span>");
    } else {
        m_logTextEdit->append("<span style='color:#aaa'>▶ 모드: 순차 초기화 (initOrder 기반)</span>");
    }
    if (options.skipOnError) {
        m_logTextEdit->append("<span style='color:#FF9800'>▶ 옵션: 에러 발생 축 건너뛰기 활성화</span>");
    }
    if (options.enableRetry) {
        m_logTextEdit->append(QString("<span style='color:#42A5F5'>▶ 옵션: 자동 재시도 (최대 %1회, 지연 %2ms)</span>")
                             .arg(options.maxRetryCount).arg(options.retryDelayMs));
    }
    if (options.skipIfAlreadyInitialized) {
        m_logTextEdit->append("<span style='color:#FF9800'>▶ 옵션: 이미 초기화된 축 건너뛰기 활성화</span>");
    }
    if (options.parallelBrakeRelease) {
        m_logTextEdit->append("<span style='color:#42A5F5'>▶ 옵션: 브레이크 동시 해제 활성화</span>");
    }
    if (options.showDetailedLog) {
        m_logTextEdit->append("<span style='color:#aaa'>▶ 옵션: 상세 로그 표시 활성화</span>");
    }
    
    // 초기화 대상 축 목록 표시
    QStringList axisNames;
    for (int i = 0; i < sequence.size(); ++i) {
        int axisNum = sequence[i].toInt();
        if (m_initStates.contains(axisNum)) {
            axisNames.append(QString("축%1(%2)").arg(axisNum).arg(m_initStates[axisNum].axisName));
        }
    }
    m_logTextEdit->append(QString("<span style='color:#ccc'>대상 축: %1</span>").arg(axisNames.join(", ")));
    m_logTextEdit->append("─────────────────────────────");
    
    m_engine->initializeAll(sequence, options);
    updateProgressDisplay();
}

void InitializationPage::onInitSelected()
{
    if (!m_engine) return;
    auto *item = m_sequenceList->currentItem();
    if (!item) return;

    int axisNum = item->data(Qt::UserRole).toInt();

    if (m_initStates.contains(axisNum)) {
        m_initStates[axisNum].completed = false;
        m_initStates[axisNum].failed = false;
        m_initStates[axisNum].progress = 0;
    }

    m_logTextEdit->append(QString("<b>축 %1 초기화 시작...</b>").arg(axisNum));
    
    // 초기화 옵션 가져오기
    InitOptions options = getInitOptions();
    m_currentOptions = options;
    
    m_engine->initializeAxis(axisNum, options);
    updateProgressDisplay();
}

void InitializationPage::onForceInit()
{
    if (!m_engine) return;

    auto *item = m_sequenceList->currentItem();
    bool isAllAxes = (item == nullptr);

    // 강제초기화 대상 축 목록 구성
    QList<int> targetAxes;
    if (isAllAxes) {
        // 축 선택 없음 → 전체 축 대상
        for (int i = 0; i < m_sequenceList->count(); ++i) {
            targetAxes.append(m_sequenceList->item(i)->data(Qt::UserRole).toInt());
        }
        if (targetAxes.isEmpty()) return;
    } else {
        targetAxes.append(item->data(Qt::UserRole).toInt());
    }

    // 경고 팝업 표시
    QString targetText = isAllAxes
        ? QString("전체 %1개 축").arg(targetAxes.size())
        : QString("축 %1").arg(targetAxes.first());

    QMessageBox warningBox(this);
    warningBox.setWindowTitle("강제 초기화 경고");
    warningBox.setIcon(QMessageBox::Warning);
    warningBox.setText(QString("<b>%1에 대해 강제 초기화를 수행합니다.</b>").arg(targetText));
    warningBox.setInformativeText(
        "강제 초기화는 정상적인 초기화 과정(통신 확인, 센서 확인, 원점이동 등)을 "
        "거치지 않고 현재 위치를 기준으로 즉시 초기화 완료 상태로 전환합니다.\n\n"
        "⚠ 이후 동작 명령 시 기계가 예기치 않게 움직일 수 있습니다.\n"
        "주변 안전을 반드시 확인하십시오.\n\n"
        "계속 진행하시겠습니까?"
    );
    warningBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    warningBox.setDefaultButton(QMessageBox::No);
    warningBox.setStyleSheet(
        "QMessageBox { background: #2b2b2b; color: #eee; }"
        "QMessageBox QLabel { background: transparent; color: #eee; }"
        "QMessageBox QPushButton { padding: 8px 20px; border-radius: 4px; font-weight: bold; }"
        "QMessageBox QPushButton[text=\"&Yes\"] { background: #C62828; color: white; }"
        "QMessageBox QPushButton[text=\"&Yes\"]:hover { background: #E53935; }"
        "QMessageBox QPushButton[text=\"&No\"] { background: #455A64; color: white; }"
        "QMessageBox QPushButton[text=\"&No\"]:hover { background: #607D8B; }"
    );
    warningBox.button(QMessageBox::Yes)->setText("강제 초기화 진행");
    warningBox.button(QMessageBox::No)->setText("취소");

    if (warningBox.exec() != QMessageBox::Yes) return;

    // 강제 초기화 실행
    for (int axisNum : targetAxes) {
        if (m_initStates.contains(axisNum)) {
            m_initStates[axisNum].completed = false;
            m_initStates[axisNum].failed = false;
            m_initStates[axisNum].progress = 0;
            m_initStates[axisNum].currentStep = static_cast<int>(InitStep::Ready);
        }

        m_logTextEdit->append(QString("<b>축 %1 강제 초기화 시작...</b>").arg(axisNum));
        m_engine->forceInitializeAxis(axisNum);
    }

    if (isAllAxes) {
        m_logTextEdit->append(QString("<span style='color:#FF9800; font-weight:bold;'>전체 %1개 축 강제 초기화 완료</span>").arg(targetAxes.size()));
    }
    updateProgressDisplay();
}

void InitializationPage::onMoveUp()
{
    int row = m_sequenceList->currentRow();
    if (row > 0) {
        auto *item = m_sequenceList->takeItem(row);
        m_sequenceList->insertItem(row - 1, item);
        m_sequenceList->setCurrentRow(row - 1);
    }
}

void InitializationPage::onMoveDown()
{
    int row = m_sequenceList->currentRow();
    if (row >= 0 && row < m_sequenceList->count() - 1) {
        auto *item = m_sequenceList->takeItem(row);
        m_sequenceList->insertItem(row + 1, item);
        m_sequenceList->setCurrentRow(row + 1);
    }
}

InitOptions InitializationPage::getInitOptions() const
{
    InitOptions options;
    
    // UI에서 옵션 읽기
    if (m_parallelInitCheck) {
        options.mode = m_parallelInitCheck->isChecked() ? InitMode::Parallel : InitMode::Sequential;
    }
    
    if (m_autoRetryCheck) {
        options.enableRetry = m_autoRetryCheck->isChecked();
    }
    
    if (m_skipOnErrorCheck) {
        options.skipOnError = m_skipOnErrorCheck->isChecked();
    }
    
    if (m_skipInitializedCheck) {
        options.skipIfAlreadyInitialized = m_skipInitializedCheck->isChecked();
    }
    
    if (m_detailedLogCheck) {
        options.showDetailedLog = m_detailedLogCheck->isChecked();
    }
    
    if (m_parallelBrakeCheck) {
        options.parallelBrakeRelease = m_parallelBrakeCheck->isChecked();
    }
    
    if (m_maxRetrySpin) {
        options.maxRetryCount = m_maxRetrySpin->value();
    }
    
    if (m_retryDelaySpin) {
        options.retryDelayMs = m_retryDelaySpin->value();
    }
    
    return options;
}
