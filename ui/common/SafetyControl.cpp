#include "SafetyControl.h"
#include <QMessageBox>

SafetyControlWidget::SafetyControlWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void SafetyControlWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(8);

    // 긴급 정지 버튼 (큰 빨간 버튼)
    m_estopButton = new QPushButton("E-STOP", this);
    m_estopButton->setFixedSize(80, 80);
    m_estopButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #D32F2F;"
        "  color: white;"
        "  font-size: 14px;"
        "  font-weight: bold;"
        "  border: 3px solid #B71C1C;"
        "  border-radius: 40px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #F44336;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #B71C1C;"
        "}"
    );
    connect(m_estopButton, &QPushButton::clicked, this, [this]() {
        emit emergencyStopClicked();
    });

    // 정지 버튼
    m_stopButton = new QPushButton("정지", this);
    m_stopButton->setFixedSize(80, 36);
    m_stopButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #FF9800;"
        "  color: white;"
        "  font-weight: bold;"
        "  border: 1px solid #F57C00;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover { background-color: #FFA726; }"
        "QPushButton:pressed { background-color: #F57C00; }"
    );
    connect(m_stopButton, &QPushButton::clicked, this, &SafetyControlWidget::stopClicked);

    // 모터 비활성 버튼
    m_disableButton = new QPushButton("모터 OFF", this);
    m_disableButton->setFixedSize(80, 36);
    m_disableButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #607D8B;"
        "  color: white;"
        "  font-weight: bold;"
        "  border: 1px solid #455A64;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover { background-color: #78909C; }"
        "QPushButton:pressed { background-color: #455A64; }"
    );
    connect(m_disableButton, &QPushButton::clicked, this, &SafetyControlWidget::disableAllMotorsClicked);

    // HOME 버튼 (초기 위치로 이동)
    m_homeButton = new QPushButton("HOME", this);
    m_homeButton->setFixedSize(80, 36);
    m_homeButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #4CAF50;"
        "  color: white;"
        "  font-weight: bold;"
        "  border: 1px solid #388E3C;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover { background-color: #66BB6A; }"
        "QPushButton:pressed { background-color: #388E3C; }"
    );
    connect(m_homeButton, &QPushButton::clicked, this, &SafetyControlWidget::homeClicked);

    layout->addWidget(m_estopButton, 0, Qt::AlignCenter);
    layout->addWidget(m_stopButton, 0, Qt::AlignCenter);
    layout->addWidget(m_disableButton, 0, Qt::AlignCenter);
    layout->addWidget(m_homeButton, 0, Qt::AlignCenter);
    layout->addStretch();

    setFixedWidth(96);
    setStyleSheet("background-color: #1e1e1e; border-left: 1px solid #444;");
}

void SafetyControlWidget::setLocked(bool locked)
{
    m_locked = locked;
    // E-Stop은 항상 활성화, 나머지는 잠금 상태에 따라
    m_stopButton->setEnabled(!locked);
    m_disableButton->setEnabled(!locked);
    m_homeButton->setEnabled(!locked);
}

bool SafetyControlWidget::isLocked() const
{
    return m_locked;
}
