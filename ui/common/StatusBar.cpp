#include "StatusBar.h"

StatusBarWidget::StatusBarWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void StatusBarWidget::setupUi()
{
    setStyleSheet(
        "StatusBarWidget { background-color: transparent; }"
        "StatusBarWidget QLabel { color: #ffffff; }"
    );

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 6, 12, 6);
    layout->setSpacing(12);

    // 연결 상태
    m_connectionIndicator = new QLabel(this);
    m_connectionIndicator->setFixedSize(8, 8);
    m_connectionIndicator->setStyleSheet("background-color: #888; border-radius: 4px;");
    m_connectionLabel = new QLabel("엔진: 미연결", this);
    m_connectionLabel->setStyleSheet("font-size: 10px; color: #ccc;");
    layout->addWidget(m_connectionIndicator);
    layout->addWidget(m_connectionLabel);

    // 구분선
    auto *sep1 = new QLabel("|", this);
    sep1->setStyleSheet("color: #555; font-size: 10px;");
    layout->addWidget(sep1);

    // 시스템 상태
    m_systemStateLabel = new QLabel("상태: Idle", this);
    m_systemStateLabel->setStyleSheet("font-size: 10px; color: #aaa;");
    layout->addWidget(m_systemStateLabel);

    // 구분선
    auto *sep2 = new QLabel("|", this);
    sep2->setStyleSheet("color: #555; font-size: 10px;");
    layout->addWidget(sep2);

    // E-Stop 상태
    m_estopLabel = new QLabel("E-STOP: OFF", this);
    m_estopLabel->setStyleSheet("font-size: 10px; color: #888;");
    layout->addWidget(m_estopLabel);

    // 구분선
    auto *sep3 = new QLabel("|", this);
    sep3->setStyleSheet("color: #555; font-size: 10px;");
    layout->addWidget(sep3);

    // 최근 에러
    m_errorSummaryLabel = new QLabel("에러 없음", this);
    m_errorSummaryLabel->setStyleSheet("font-size: 10px; color: #888;");
    layout->addWidget(m_errorSummaryLabel);

    layout->addStretch();
    setFixedHeight(28);
}

void StatusBarWidget::setConnectionState(ConnectionState state)
{
    m_connectionState = state;
    switch (state) {
    case ConnectionState::Connected:
        m_connectionIndicator->setStyleSheet("background-color: #4CAF50; border-radius: 4px;");
        m_connectionLabel->setText("엔진: 연결됨");
        m_connectionLabel->setStyleSheet("font-size: 10px; color: #4CAF50;");
        break;
    case ConnectionState::Connecting:
        m_connectionIndicator->setStyleSheet("background-color: #FFC107; border-radius: 4px;");
        m_connectionLabel->setText("엔진: 연결 중...");
        m_connectionLabel->setStyleSheet("font-size: 10px; color: #FFC107;");
        break;
    case ConnectionState::Error:
        m_connectionIndicator->setStyleSheet("background-color: #F44336; border-radius: 4px;");
        m_connectionLabel->setText("엔진: 연결 오류");
        m_connectionLabel->setStyleSheet("font-size: 10px; color: #F44336;");
        break;
    default:
        m_connectionIndicator->setStyleSheet("background-color: #888; border-radius: 4px;");
        m_connectionLabel->setText("엔진: 미연결");
        m_connectionLabel->setStyleSheet("font-size: 10px; color: #ccc;");
        break;
    }
}

void StatusBarWidget::setSystemState(SystemState state)
{
    m_systemState = state;
    QString text;
    QString color;
    switch (state) {
    case SystemState::Idle:         text = "Idle";         color = "#aaa"; break;
    case SystemState::Initializing: text = "Initializing"; color = "#FFC107"; break;
    case SystemState::Ready:        text = "Ready";        color = "#4CAF50"; break;
    case SystemState::Recording:    text = "Recording";    color = "#FF5722"; break;
    case SystemState::Playing:      text = "Playing";      color = "#2196F3"; break;
    case SystemState::Error:        text = "Error";        color = "#F44336"; break;
    case SystemState::EStop:        text = "E-STOP";       color = "#F44336"; break;
    }
    m_systemStateLabel->setText(QString("상태: %1").arg(text));
    m_systemStateLabel->setStyleSheet(QString("font-size: 10px; color: %1;").arg(color));
}

void StatusBarWidget::setEStopActive(bool active)
{
    m_estopActive = active;
    if (active) {
        m_estopLabel->setText("E-STOP: ON");
        m_estopLabel->setStyleSheet("font-size: 10px; color: #F44336;");
    } else {
        m_estopLabel->setText("E-STOP: OFF");
        m_estopLabel->setStyleSheet("font-size: 10px; color: #888;");
    }
}

void StatusBarWidget::setLatestError(const QString &errorSummary)
{
    if (errorSummary.isEmpty()) {
        m_errorSummaryLabel->setText("에러 없음");
        m_errorSummaryLabel->setStyleSheet("font-size: 10px; color: #888;");
    } else {
        m_errorSummaryLabel->setText(errorSummary);
        m_errorSummaryLabel->setStyleSheet("font-size: 10px; color: #FF9800;");
    }
}
