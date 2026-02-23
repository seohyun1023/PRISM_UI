#include "AxisStatusPanel.h"
#include <QFrame>

AxisStatusPanel::AxisStatusPanel(QWidget *parent)
    : QWidget(parent)
    , m_axisModel(nullptr)
{
    setupUi();
}

void AxisStatusPanel::setupUi()
{
    // 부모 위젯 스타일 - 자식에 영향 주지 않도록
    // MainWindow의 전역 스타일을 오버라이드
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
        "padding: 8px; "
        "font-weight: bold; "
        "font-size: 12px; "
        "color: #ffffff; "
        "border-bottom: 1px solid #444;"
        "}"
    );
    m_mainLayout->addWidget(header);

    // 스크롤 영역
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setStyleSheet(
        "QScrollArea { border: none; background-color: #252525; }"
        "QScrollBar:vertical { background: #1e1e1e; width: 8px; }"
        "QScrollBar::handle:vertical { background: #444; min-height: 20px; border-radius: 4px; }"
        "QScrollBar::handle:vertical:hover { background: #555; }"
    );

    m_contentWidget = new QWidget();
    m_contentWidget->setStyleSheet("background-color: #252525;");
    m_contentLayout = new QVBoxLayout(m_contentWidget);
    m_contentLayout->setContentsMargins(4, 4, 4, 4);
    m_contentLayout->setSpacing(3);
    m_contentLayout->addStretch();

    m_scrollArea->setWidget(m_contentWidget);
    m_mainLayout->addWidget(m_scrollArea);
}

void AxisStatusPanel::setAxisModel(AxisConfigModel *model)
{
    m_axisModel = model;
    
    // 기존 위젯 제거
    for (auto *widget : m_axisWidgets.values()) {
        m_contentLayout->removeWidget(widget);
        widget->deleteLater();
    }
    m_axisWidgets.clear();

    if (!m_axisModel) return;

    // 각 축별 위젯 생성
    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        int axisNumber = axis.axisNumber;

        // 축 프레임
        auto *axisFrame = new QFrame(m_contentWidget);
        axisFrame->setStyleSheet(
            "QFrame#axisFrame { "
            "background-color: #2a2a2a; "
            "border: 1px solid #555; "
            "border-radius: 4px; "
            "padding: 6px 8px; "
            "}"
        );
        axisFrame->setObjectName("axisFrame");
        axisFrame->setFixedHeight(32);

        auto *axisLayout = new QHBoxLayout(axisFrame);
        axisLayout->setContentsMargins(6, 4, 6, 4);
        axisLayout->setSpacing(12);

        // 축 이름 (컴팩트하게)
        auto *axisNameLabel = new QLabel(
            QString("#%1 %2").arg(axisNumber).arg(axis.axisName),
            axisFrame
        );
        axisNameLabel->setText(QString("#%1 %2").arg(axisNumber).arg(axis.axisName)); // 명시적으로 텍스트 설정
        axisNameLabel->setStyleSheet(
            "QLabel { "
            "font-weight: bold; "
            "font-size: 13px; "
            "color: #ffffff; "
            "background-color: transparent; "
            "min-width: 70px; "
            "max-width: 70px;"
            "}"
        );
        axisLayout->addWidget(axisNameLabel);

        // 구분선
        auto *sep1 = new QLabel("|", axisFrame);
        sep1->setText("|"); // 명시적으로 텍스트 설정
        sep1->setStyleSheet("QLabel { color: #888888; padding: 0 4px; background-color: transparent; font-size: 12px; }");
        axisLayout->addWidget(sep1);

        // 상태
        auto *statusLabel = new QLabel("상태:", axisFrame);
        statusLabel->setText("상태:"); // 명시적으로 텍스트 설정
        statusLabel->setStyleSheet("QLabel { color: #cccccc; font-size: 12px; min-width: 35px; background-color: transparent; }");
        auto *statusValue = new QLabel("-", axisFrame);
        statusValue->setObjectName(QString("status_%1").arg(axisNumber));
        statusValue->setText("-"); // 명시적으로 텍스트 설정
        statusValue->setStyleSheet("QLabel { color: #dddddd; font-size: 12px; min-width: 55px; background-color: transparent; font-weight: bold; }");
        axisLayout->addWidget(statusLabel);
        axisLayout->addWidget(statusValue);

        // 구분선
        auto *sep2 = new QLabel("|", axisFrame);
        sep2->setText("|"); // 명시적으로 텍스트 설정
        sep2->setStyleSheet("QLabel { color: #888888; padding: 0 4px; background-color: transparent; font-size: 12px; }");
        axisLayout->addWidget(sep2);

        // 위치
        auto *positionLabel = new QLabel("위치:", axisFrame);
        positionLabel->setText("위치:"); // 명시적으로 텍스트 설정
        positionLabel->setStyleSheet("QLabel { color: #cccccc; font-size: 12px; min-width: 35px; background-color: transparent; }");
        auto *positionValue = new QLabel("-", axisFrame);
        positionValue->setObjectName(QString("position_%1").arg(axisNumber));
        positionValue->setText("-"); // 명시적으로 텍스트 설정
        positionValue->setStyleSheet("QLabel { color: #4CAF50; font-family: 'Consolas', 'Courier New', monospace; font-size: 12px; min-width: 65px; background-color: transparent; font-weight: bold; }");
        axisLayout->addWidget(positionLabel);
        axisLayout->addWidget(positionValue);

        // 구분선
        auto *sep3 = new QLabel("|", axisFrame);
        sep3->setText("|"); // 명시적으로 텍스트 설정
        sep3->setStyleSheet("QLabel { color: #888888; padding: 0 4px; background-color: transparent; font-size: 12px; }");
        axisLayout->addWidget(sep3);

        // 토크
        auto *torqueLabel = new QLabel("토크:", axisFrame);
        torqueLabel->setText("토크:"); // 명시적으로 텍스트 설정
        torqueLabel->setStyleSheet("QLabel { color: #cccccc; font-size: 12px; min-width: 35px; background-color: transparent; }");
        auto *torqueValue = new QLabel("-", axisFrame);
        torqueValue->setObjectName(QString("torque_%1").arg(axisNumber));
        torqueValue->setText("-"); // 명시적으로 텍스트 설정
        torqueValue->setStyleSheet("QLabel { color: #2196F3; font-family: 'Consolas', 'Courier New', monospace; font-size: 12px; min-width: 55px; background-color: transparent; font-weight: bold; }");
        axisLayout->addWidget(torqueLabel);
        axisLayout->addWidget(torqueValue);

        axisLayout->addStretch();
        m_contentLayout->insertWidget(m_contentLayout->count() - 1, axisFrame);
        m_axisWidgets[axisNumber] = axisFrame;

        // 초기 상태 표시
        if (m_motorStates.contains(axisNumber)) {
            updateAxisDisplay(axisNumber);
        }
    }
}

void AxisStatusPanel::updateMotorState(int axisNumber, const MotorState &state)
{
    m_motorStates[axisNumber] = state;
    updateAxisDisplay(axisNumber);
}

void AxisStatusPanel::clearStates()
{
    m_motorStates.clear();
    for (auto it = m_axisWidgets.begin(); it != m_axisWidgets.end(); ++it) {
        updateAxisDisplay(it.key());
    }
}

void AxisStatusPanel::updateAxisDisplay(int axisNumber)
{
    if (!m_axisWidgets.contains(axisNumber)) return;

    auto *frame = m_axisWidgets[axisNumber];
    auto *statusLabel = frame->findChild<QLabel*>(QString("status_%1").arg(axisNumber));
    auto *positionLabel = frame->findChild<QLabel*>(QString("position_%1").arg(axisNumber));
    auto *torqueLabel = frame->findChild<QLabel*>(QString("torque_%1").arg(axisNumber));

    if (!statusLabel || !positionLabel || !torqueLabel) return;

    if (m_motorStates.contains(axisNumber)) {
        const auto &state = m_motorStates[axisNumber];
        
        // 상태 업데이트
        QString statusText = getStatusText(state);
        QString statusColor = getStatusColor(state);
        statusLabel->setText(statusText);
        statusLabel->setStyleSheet(QString("QLabel { color: %1; font-weight: bold; font-size: 12px; background-color: transparent; min-width: 55px; }").arg(statusColor));

        // 위치 업데이트
        positionLabel->setText(QString("%1°").arg(state.currentPosition, 0, 'f', 2));
        positionLabel->setStyleSheet("QLabel { color: #4CAF50; font-family: 'Consolas', 'Courier New', monospace; font-size: 12px; background-color: transparent; min-width: 65px; font-weight: bold; }");

        // 토크 업데이트
        torqueLabel->setText(QString("%1 Nm").arg(state.currentTorque, 0, 'f', 2));
        torqueLabel->setStyleSheet("QLabel { color: #2196F3; font-family: 'Consolas', 'Courier New', monospace; font-size: 12px; background-color: transparent; min-width: 55px; font-weight: bold; }");
    } else {
        // 데이터 없음
        statusLabel->setText("-");
        statusLabel->setStyleSheet("QLabel { color: #888888; font-size: 12px; background-color: transparent; min-width: 55px; }");
        positionLabel->setText("-");
        positionLabel->setStyleSheet("QLabel { color: #888888; font-size: 12px; background-color: transparent; min-width: 65px; }");
        torqueLabel->setText("-");
        torqueLabel->setStyleSheet("QLabel { color: #888888; font-size: 12px; background-color: transparent; min-width: 55px; }");
    }
}

QString AxisStatusPanel::getStatusText(const MotorState &state) const
{
    if (!state.enabled) {
        return "비활성";
    }
    if (state.isMoving) {
        return "이동중";
    }
    switch (state.controlMode) {
    case ControlMode::Position:
        return "위치";
    case ControlMode::Velocity:
        return "속도";
    case ControlMode::Torque:
        return "토크";
    case ControlMode::Initialization:
        return "초기화";
    case ControlMode::Idle:
        return "대기";
    default:
        return "알 수 없음";
    }
}

QString AxisStatusPanel::getStatusColor(const MotorState &state) const
{
    if (!state.enabled) {
        return "#888";
    }
    if (state.isMoving) {
        return "#FFC107";
    }
    switch (state.controlMode) {
    case ControlMode::Position:
        return "#4CAF50";
    case ControlMode::Velocity:
        return "#2196F3";
    case ControlMode::Torque:
        return "#FF9800";
    case ControlMode::Initialization:
        return "#FF5722";
    case ControlMode::Idle:
        return "#aaa";
    default:
        return "#888";
    }
}
