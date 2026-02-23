#include "AxisStatusPanel.h"

AxisStatusPanel::AxisStatusPanel(QWidget *parent)
    : QWidget(parent)
    , m_axisModel(nullptr)
    , m_updateTimer(new QTimer(this))
{
    setupUi();

    connect(m_updateTimer, &QTimer::timeout, this, &AxisStatusPanel::onUpdateTimer);
    m_updateTimer->setInterval(100);
    m_updateTimer->start();
}

void AxisStatusPanel::setupUi()
{
    setStyleSheet(
        "AxisStatusPanel { background-color: #252525; }"
        "AxisStatusPanel QLabel { color: #ffffff; }"
    );

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    // 헤더
    auto *header = new QLabel("축 상태", this);
    header->setStyleSheet(
        "QLabel { "
        "background-color: #1e1e1e; "
        "padding: 5px 6px; "
        "font-weight: bold; "
        "font-size: 11px; "
        "color: #ffffff; "
        "border-bottom: 1px solid #444;"
        "}"
    );
    m_mainLayout->addWidget(header);

    // 컨텐츠 영역
    m_contentWidget = new QWidget(this);
    m_contentWidget->setStyleSheet("background-color: #252525;");
    m_gridLayout = new QGridLayout(m_contentWidget);
    m_gridLayout->setContentsMargins(4, 4, 4, 4);
    m_gridLayout->setHorizontalSpacing(6);
    m_gridLayout->setVerticalSpacing(3);

    m_mainLayout->addWidget(m_contentWidget);
    m_mainLayout->addStretch();
}

void AxisStatusPanel::setAxisModel(AxisConfigModel *model)
{
    m_axisModel = model;
    rebuildAxisWidgets();
}

void AxisStatusPanel::rebuildAxisWidgets()
{
    // 기존 위젯 모두 제거
    m_axisLabels.clear();
    QLayoutItem *item;
    while ((item = m_gridLayout->takeAt(0)) != nullptr) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    if (!m_axisModel || m_axisModel->count() == 0) return;

    // 컬럼 헤더: 축 | 위치 | 토크
    auto makeHeader = [this](const QString &text) {
        auto *lbl = new QLabel(text, m_contentWidget);
        lbl->setStyleSheet(
            "QLabel { color: #999999; font-size: 9px; background-color: transparent; padding: 1px 0px; }"
        );
        return lbl;
    };

    m_gridLayout->addWidget(makeHeader("축"), 0, 0);
    m_gridLayout->addWidget(makeHeader("위치"), 0, 1);
    m_gridLayout->addWidget(makeHeader("토크"), 0, 2);

    // 구분선
    auto *headerLine = new QWidget(m_contentWidget);
    headerLine->setFixedHeight(1);
    headerLine->setStyleSheet("background-color: #444;");
    m_gridLayout->addWidget(headerLine, 1, 0, 1, 3);

    // 각 축별 행 생성
    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        int axisNumber = axis.axisNumber;
        int row = i + 2; // 헤더 + 구분선 이후

        // 축 이름
        auto *nameLabel = new QLabel(
            QString("#%1 %2").arg(axisNumber).arg(axis.axisName),
            m_contentWidget
        );
        nameLabel->setStyleSheet(
            "QLabel { font-weight: bold; font-size: 10px; color: #ffffff; background-color: transparent; padding: 2px 0px; }"
        );
        m_gridLayout->addWidget(nameLabel, row, 0);

        // 위치 값
        auto *posValue = new QLabel("-", m_contentWidget);
        posValue->setStyleSheet(
            "QLabel { color: #4CAF50; font-family: 'Consolas','Courier New',monospace; font-size: 10px; "
            "background-color: transparent; font-weight: bold; padding: 2px 0px; }"
        );
        m_gridLayout->addWidget(posValue, row, 1);

        // 토크 값
        auto *torqueValue = new QLabel("-", m_contentWidget);
        torqueValue->setStyleSheet(
            "QLabel { color: #2196F3; font-family: 'Consolas','Courier New',monospace; font-size: 10px; "
            "background-color: transparent; font-weight: bold; padding: 2px 0px; }"
        );
        m_gridLayout->addWidget(torqueValue, row, 2);

        m_axisLabels[axisNumber] = { posValue, torqueValue };

        // 초기 상태 표시
        if (m_motorStates.contains(axisNumber)) {
            updateAxisDisplay(axisNumber);
        }
    }

    // 컬럼 stretch
    m_gridLayout->setColumnStretch(0, 2);
    m_gridLayout->setColumnStretch(1, 2);
    m_gridLayout->setColumnStretch(2, 2);
}

void AxisStatusPanel::updateMotorState(int axisNumber, const MotorState &state)
{
    m_motorStates[axisNumber] = state;
    updateAxisDisplay(axisNumber);
}

void AxisStatusPanel::clearStates()
{
    m_motorStates.clear();
    updateAllAxisDisplays();
}

void AxisStatusPanel::updateAxisDisplay(int axisNumber)
{
    if (!m_axisLabels.contains(axisNumber)) return;

    auto &labels = m_axisLabels[axisNumber];

    if (m_motorStates.contains(axisNumber)) {
        const auto &state = m_motorStates[axisNumber];

        labels.posValue->setText(QString("%1°").arg(state.currentPosition, 0, 'f', 2));
        labels.posValue->setStyleSheet(
            "QLabel { color: #4CAF50; font-family: 'Consolas','Courier New',monospace; font-size: 10px; "
            "background-color: transparent; font-weight: bold; padding: 2px 0px; }"
        );

        labels.torqueValue->setText(QString("%1Nm").arg(state.currentTorque, 0, 'f', 2));
        labels.torqueValue->setStyleSheet(
            "QLabel { color: #2196F3; font-family: 'Consolas','Courier New',monospace; font-size: 10px; "
            "background-color: transparent; font-weight: bold; padding: 2px 0px; }"
        );
    } else {
        labels.posValue->setText("-");
        labels.posValue->setStyleSheet(
            "QLabel { color: #888888; font-size: 10px; background-color: transparent; padding: 2px 0px; }"
        );
        labels.torqueValue->setText("-");
        labels.torqueValue->setStyleSheet(
            "QLabel { color: #888888; font-size: 10px; background-color: transparent; padding: 2px 0px; }"
        );
    }
}

void AxisStatusPanel::updateAllAxisDisplays()
{
    for (auto it = m_axisLabels.begin(); it != m_axisLabels.end(); ++it) {
        updateAxisDisplay(it.key());
    }
}

void AxisStatusPanel::onUpdateTimer()
{
    updateAllAxisDisplays();
}
