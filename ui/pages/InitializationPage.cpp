#include "InitializationPage.h"
#include "../../engine/Protocol.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QJsonArray>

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

    m_homeReturnBtn = new QPushButton("원점 복귀", this);
    m_homeReturnBtn->setStyleSheet(
        "QPushButton { background: #7B1FA2; color: white; font-weight: bold; padding: 8px; border-radius: 4px; }"
        "QPushButton:hover { background: #9C27B0; }"
    );
    connect(m_homeReturnBtn, &QPushButton::clicked, this, &InitializationPage::onHomeReturn);

    m_limitSearchBtn = new QPushButton("리미트 탐색", this);
    m_limitSearchBtn->setStyleSheet(
        "QPushButton { background: #E65100; color: white; font-weight: bold; padding: 8px; border-radius: 4px; }"
        "QPushButton:hover { background: #F57C00; }"
    );
    connect(m_limitSearchBtn, &QPushButton::clicked, this, &InitializationPage::onLimitSearch);

    cmdLayout->addWidget(m_initAllBtn);
    cmdLayout->addWidget(m_initSelectedBtn);
    cmdLayout->addWidget(m_homeReturnBtn);
    cmdLayout->addWidget(m_limitSearchBtn);
    leftLayout->addWidget(cmdGroup);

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

    // 축별 상태 테이블
    m_statusTable = new QTableWidget(this);
    m_statusTable->setColumnCount(5);
    m_statusTable->setHorizontalHeaderLabels({"축", "단계", "진행률", "상태", "비고"});
    m_statusTable->horizontalHeader()->setStretchLastSection(true);
    m_statusTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_statusTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_statusTable->setStyleSheet(
        "QTableWidget { background: #252525; color: #ccc; gridline-color: #333; border: 1px solid #444; }"
        "QHeaderView::section { background: #333; color: #aaa; border: 1px solid #444; padding: 4px; }"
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

    for (int i = 0; i < m_model->count(); ++i) {
        const auto &axis = m_model->getAxis(i);
        m_sequenceList->addItem(QString("[%1] %2").arg(axis.axisNumber).arg(axis.axisName));

        AxisInitState state;
        state.axisNumber = axis.axisNumber;
        state.axisName = axis.axisName;
        m_initStates[axis.axisNumber] = state;
    }
    updateProgressDisplay();
}

void InitializationPage::setInitProgress(int axisNumber, int step, double progress)
{
    if (m_initStates.contains(axisNumber)) {
        m_initStates[axisNumber].currentStep = step;
        m_initStates[axisNumber].progress = progress;
        m_logTextEdit->append(QString("[축 %1] 단계 %2 - %3%").arg(axisNumber).arg(step).arg(progress, 0, 'f', 1));
    }
    updateProgressDisplay();
}

void InitializationPage::setInitCompleted(int axisNumber)
{
    if (m_initStates.contains(axisNumber)) {
        m_initStates[axisNumber].completed = true;
        m_initStates[axisNumber].progress = 100.0;
        m_logTextEdit->append(QString("<span style='color:#4CAF50'>[축 %1] 초기화 완료</span>").arg(axisNumber));
    }
    updateProgressDisplay();

    if (allInitialized()) {
        emit initializationComplete();
        m_logTextEdit->append("<span style='color:#4CAF50; font-weight:bold;'>모든 축 초기화 완료!</span>");
    }
}

void InitializationPage::setInitFailed(int axisNumber, const QString &reason)
{
    if (m_initStates.contains(axisNumber)) {
        m_initStates[axisNumber].failed = true;
        m_initStates[axisNumber].failReason = reason;
        m_logTextEdit->append(QString("<span style='color:#F44336'>[축 %1] 초기화 실패: %2</span>").arg(axisNumber).arg(reason));
    }
    updateProgressDisplay();
}

bool InitializationPage::allInitialized() const
{
    for (const auto &state : m_initStates) {
        if (!state.completed)
            return false;
    }
    return !m_initStates.isEmpty();
}

void InitializationPage::updateProgressDisplay()
{
    m_statusTable->setRowCount(0);

    int completedCount = 0;
    double totalProgress = 0;

    for (auto it = m_initStates.constBegin(); it != m_initStates.constEnd(); ++it) {
        const auto &state = it.value();
        int row = m_statusTable->rowCount();
        m_statusTable->insertRow(row);

        m_statusTable->setItem(row, 0, new QTableWidgetItem(QString("[%1] %2").arg(state.axisNumber).arg(state.axisName)));
        m_statusTable->setItem(row, 1, new QTableWidgetItem(QString("%1/%2").arg(state.currentStep).arg(state.totalSteps)));
        m_statusTable->setItem(row, 2, new QTableWidgetItem(QString("%1%").arg(state.progress, 0, 'f', 1)));

        QString statusText;
        QColor rowColor;
        if (state.completed) {
            statusText = "완료";
            rowColor = QColor(76, 175, 80, 40);
            completedCount++;
        } else if (state.failed) {
            statusText = "실패";
            rowColor = QColor(244, 67, 54, 40);
        } else if (state.progress > 0) {
            statusText = "진행 중";
            rowColor = QColor(33, 150, 243, 40);
        } else {
            statusText = "대기";
            rowColor = QColor(128, 128, 128, 20);
        }
        m_statusTable->setItem(row, 3, new QTableWidgetItem(statusText));
        m_statusTable->setItem(row, 4, new QTableWidgetItem(state.failed ? state.failReason : ""));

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
}

void InitializationPage::onInitAll()
{
    if (!m_engine || !m_model) return;

    // 시퀀스 순서대로 초기화
    QJsonArray sequence;
    for (int i = 0; i < m_sequenceList->count(); ++i) {
        QString text = m_sequenceList->item(i)->text();
        int start = text.indexOf('[') + 1;
        int end = text.indexOf(']');
        int axisNum = text.mid(start, end - start).toInt();
        sequence.append(axisNum);
    }

    // 상태 초기화
    for (auto &state : m_initStates) {
        state.completed = false;
        state.failed = false;
        state.progress = 0;
        state.currentStep = 0;
        state.failReason.clear();
    }
    m_logTextEdit->clear();
    m_logTextEdit->append("<b>전체 초기화 시작...</b>");

    m_engine->initializeAll(sequence);
    updateProgressDisplay();
}

void InitializationPage::onInitSelected()
{
    if (!m_engine) return;
    auto *item = m_sequenceList->currentItem();
    if (!item) return;

    QString text = item->text();
    int start = text.indexOf('[') + 1;
    int end = text.indexOf(']');
    int axisNum = text.mid(start, end - start).toInt();

    if (m_initStates.contains(axisNum)) {
        m_initStates[axisNum].completed = false;
        m_initStates[axisNum].failed = false;
        m_initStates[axisNum].progress = 0;
    }

    m_logTextEdit->append(QString("<b>축 %1 초기화 시작...</b>").arg(axisNum));
    m_engine->initializeAxis(axisNum);
    updateProgressDisplay();
}

void InitializationPage::onHomeReturn()
{
    if (!m_engine) return;
    auto *item = m_sequenceList->currentItem();
    if (!item) return;

    QString text = item->text();
    int start = text.indexOf('[') + 1;
    int end = text.indexOf(']');
    int axisNum = text.mid(start, end - start).toInt();

    m_logTextEdit->append(QString("축 %1 원점 복귀 명령 전송").arg(axisNum));
    m_engine->homeReturn(axisNum);
}

void InitializationPage::onLimitSearch()
{
    if (!m_engine) return;
    auto *item = m_sequenceList->currentItem();
    if (!item) return;

    QString text = item->text();
    int start = text.indexOf('[') + 1;
    int end = text.indexOf(']');
    int axisNum = text.mid(start, end - start).toInt();

    ProtocolMessage msg;
    msg.type = MessageType::CMD_LIMIT_SEARCH;
    msg.payload["axisNumber"] = axisNum;
    m_engine->sendMessage(msg);
    m_logTextEdit->append(QString("축 %1 리미트 탐색 명령 전송").arg(axisNum));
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
