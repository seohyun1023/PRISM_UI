#include "RangeLimitPage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QMessageBox>
#include <QScrollArea>
#include <QFrame>
#include <QDateTime>
#include <QtMath>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QRadioButton>
#include <QButtonGroup>
#include <QLabel>

// ═══════════════════════════════════════════════════════════════
//  TorqueGraphWidget 구현
// ═══════════════════════════════════════════════════════════════
TorqueGraphWidget::TorqueGraphWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(100);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setStyleSheet("background: #1a1a1a; border: 1px solid #444; border-radius: 6px;");
}

void TorqueGraphWidget::addTorqueValue(double torque)
{
    m_torqueHistory.append(torque);
    if (m_torqueHistory.size() > m_maxSamples) {
        m_torqueHistory.removeFirst();
    }

    // Y축 범위 자동 조절
    if (!m_torqueHistory.isEmpty()) {
        double mn = m_torqueHistory[0], mx = m_torqueHistory[0];
        for (double v : m_torqueHistory) {
            if (v < mn) mn = v;
            if (v > mx) mx = v;
        }
        double margin = qMax(0.5, (mx - mn) * 0.2);
        m_minTorque = mn - margin;
        m_maxTorque = mx + margin;
    }
    update();
}

void TorqueGraphWidget::clear()
{
    m_torqueHistory.clear();
    m_minTorque = -5.0;
    m_maxTorque =  5.0;
    update();
}

void TorqueGraphWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    int w = width();
    int h = height();
    int margin = 40;
    int graphW = w - margin - 10;
    int graphH = h - 24;
    int graphTop = 12;

    // 배경
    painter.fillRect(rect(), QColor(0x1a, 0x1a, 0x1a));

    // 그리드 (수평선 5개)
    painter.setPen(QPen(QColor(60, 60, 60), 1, Qt::DotLine));
    for (int i = 0; i <= 4; ++i) {
        int y = graphTop + graphH * i / 4;
        painter.drawLine(margin, y, margin + graphW, y);
    }

    // Y축 라벨
    painter.setPen(QColor(0x88, 0x88, 0x88));
    QFont labelFont;
    labelFont.setPixelSize(9);
    painter.setFont(labelFont);
    for (int i = 0; i <= 4; ++i) {
        int y = graphTop + graphH * i / 4;
        double val = m_maxTorque - (m_maxTorque - m_minTorque) * i / 4.0;
        painter.drawText(0, y - 6, margin - 4, 12, Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(val, 'f', 1));
    }

    // 0선 강조
    double range = m_maxTorque - m_minTorque;
    if (range > 0.001) {
        double zeroRatio = (m_maxTorque - 0.0) / range;
        if (zeroRatio >= 0.0 && zeroRatio <= 1.0) {
            int zeroY = graphTop + static_cast<int>(graphH * zeroRatio);
            painter.setPen(QPen(QColor(80, 80, 80), 1, Qt::DashLine));
            painter.drawLine(margin, zeroY, margin + graphW, zeroY);
        }
    }

    // 데이터 선 그리기
    if (m_torqueHistory.size() >= 2 && range > 0.001) {
        // 그라데이션 채움 영역
        QVector<QPointF> points;
        for (int i = 0; i < m_torqueHistory.size(); ++i) {
            double x = margin + static_cast<double>(graphW) * i / (m_maxSamples - 1);
            double ratio = (m_maxTorque - m_torqueHistory[i]) / range;
            ratio = qBound(0.0, ratio, 1.0);
            double y = graphTop + graphH * ratio;
            points.append(QPointF(x, y));
        }

        // 채움 (반투명)
        if (points.size() >= 2) {
            QPolygonF fillPoly;
            double zeroRatio = qBound(0.0, (m_maxTorque - 0.0) / range, 1.0);
            int baseY = graphTop + static_cast<int>(graphH * zeroRatio);

            fillPoly.append(QPointF(points.first().x(), baseY));
            for (const auto &pt : points) fillPoly.append(pt);
            fillPoly.append(QPointF(points.last().x(), baseY));

            QLinearGradient grad(0, graphTop, 0, graphTop + graphH);
            grad.setColorAt(0.0, QColor(66, 165, 245, 60));
            grad.setColorAt(0.5, QColor(66, 165, 245, 20));
            grad.setColorAt(1.0, QColor(66, 165, 245, 60));
            painter.setBrush(grad);
            painter.setPen(Qt::NoPen);
            painter.drawPolygon(fillPoly);
        }

        // 선
        painter.setPen(QPen(QColor(66, 165, 245), 2));
        painter.setBrush(Qt::NoBrush);
        for (int i = 0; i < points.size() - 1; ++i) {
            painter.drawLine(points[i], points[i + 1]);
        }

        // 마지막 포인트 강조
        if (!points.isEmpty()) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(66, 165, 245));
            painter.drawEllipse(points.last(), 4, 4);
            painter.setBrush(QColor(66, 165, 245, 80));
            painter.drawEllipse(points.last(), 7, 7);
        }
    }

    // 제목
    painter.setPen(QColor(0xaa, 0xaa, 0xaa));
    QFont titleFont;
    titleFont.setPixelSize(10);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.drawText(margin + 4, graphTop + 12, "Torque (Nm)");

    // 현재 값 표시
    if (!m_torqueHistory.isEmpty()) {
        double lastVal = m_torqueHistory.last();
        painter.setPen(QColor(66, 165, 245));
        QFont valFont;
        valFont.setPixelSize(12);
        valFont.setBold(true);
        painter.setFont(valFont);
        QString valText = QString::number(lastVal, 'f', 3) + " Nm";
        painter.drawText(margin + graphW - 80, graphTop + 12, valText);
    }
}

RangeLimitPage::RangeLimitPage(EngineClient *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    // 조그 시뮬레이션 타이머 초기화
    m_jogSimulationTimer = new QTimer(this);
    m_jogSimulationTimer->setInterval(100); // 100ms마다 업데이트 (10Hz)
    connect(m_jogSimulationTimer, &QTimer::timeout, this, &RangeLimitPage::onJogSimulationTimer);

    // Mock 토크 데이터 타이머 (50ms = 20Hz)
    m_mockTorqueTimer = new QTimer(this);
    m_mockTorqueTimer->setInterval(50);
    connect(m_mockTorqueTimer, &QTimer::timeout, this, &RangeLimitPage::onMockTorqueTimer);
    m_mockTorqueTimer->start();
    
    setupUi();
}

void RangeLimitPage::setAxisModel(AxisConfigModel *model)
{
    m_model = model;
    refreshTable();
}

void RangeLimitPage::updateMotorState(int axisNumber, const MotorState &state)
{
    // 실제 데이터가 오면 시뮬레이션 중단
    if (axisNumber == m_selectedAxis && m_currentJogDirection != JogDirection::None) {
        m_currentJogDirection = JogDirection::None;
        m_jogSimulationTimer->stop();
    }
    
    m_motorStates[axisNumber] = state;
    if (axisNumber == m_selectedAxis) {
        updatePositionDisplay(axisNumber);
    }
}

void RangeLimitPage::setupUi()
{
    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(16);

    // --- 공통 스타일 ---
    QString groupStyle =
        "QGroupBox { color: #ccc; border: 1px solid #444; border-radius: 6px; "
        "  margin-top: 12px; padding: 20px 12px 12px 12px; font-size: 13px; font-weight: bold; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 8px; }";
    QString spinStyle =
        "QDoubleSpinBox { background: #2a2a2a; color: #eee; border: 1px solid #555; "
        "  padding: 6px 8px; border-radius: 4px; min-width: 100px; font-size: 13px; }";
    QString btnSmallStyle =
        "QPushButton { background: #3a3a3a; color: #bbb; border: 1px solid #555; "
        "  padding: 6px 12px; border-radius: 4px; font-size: 12px; }"
        "QPushButton:hover { background: #505050; color: #fff; }";
    QString labelStyle = "color: #999; font-size: 12px;";
    QString valueLabelStyle = "color: #eee; font-size: 12px;";

    // =====================================================
    //  좌측 패널: 축 테이블
    // =====================================================
    auto *leftPanel = new QWidget(this);
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(8);

    auto *listLabel = new QLabel("축 목록", this);
    listLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #ddd; padding: 2px 0;");
    leftLayout->addWidget(listLabel);

    m_axisTable = new QTableWidget(this);
    m_axisTable->setColumnCount(4);
    m_axisTable->setHorizontalHeaderLabels({"#", "이름", "Min", "Max"});
    m_axisTable->horizontalHeader()->setStretchLastSection(true);
    m_axisTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_axisTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_axisTable->verticalHeader()->setVisible(false);
    m_axisTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_axisTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_axisTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_axisTable->setAlternatingRowColors(true);
    m_axisTable->setStyleSheet(
        "QTableWidget { background: #222; color: #ccc; gridline-color: #333; "
        "  border: 1px solid #444; border-radius: 4px; font-size: 12px; }"
        "QTableWidget::item { padding: 4px; }"
        "QTableWidget::item:selected { background: #1565C0; color: #fff; }"
        "QTableWidget::item:alternate { background: #282828; }"
        "QHeaderView::section { background: #2a2a2a; color: #aaa; border: none; "
        "  border-bottom: 2px solid #444; padding: 6px 4px; font-weight: bold; font-size: 11px; }"
    );
    connect(m_axisTable, &QTableWidget::cellClicked, this, &RangeLimitPage::onAxisSelected);
    leftLayout->addWidget(m_axisTable, 1);

    // =====================================================
    //  우측 패널
    // =====================================================
    auto *rightPanel = new QWidget(this);
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(12);

    // --- 선택 축 헤더 ---
    m_selectedAxisLabel = new QLabel("축을 선택하세요", this);
    m_selectedAxisLabel->setStyleSheet(
        "font-size: 16px; font-weight: bold; color: #fff; "
        "padding: 8px 12px; background: #2a2a2a; border-radius: 6px; border-left: 4px solid #1565C0;");
    rightLayout->addWidget(m_selectedAxisLabel);

    // === 현재 상태 그룹 ===
    auto *stateGroup = new QGroupBox("실시간 상태", this);
    stateGroup->setStyleSheet(groupStyle);
    auto *stateInnerLayout = new QVBoxLayout(stateGroup);
    stateInnerLayout->setSpacing(10);

    // 위치/속도 카드 가로 배치
    auto *cardsLayout = new QHBoxLayout();
    cardsLayout->setSpacing(12);

    // 위치 카드
    auto *posCard = new QWidget(this);
    posCard->setStyleSheet("background: #252525; border: 1px solid #444; border-radius: 6px; padding: 8px;");
    auto *posCardLayout = new QVBoxLayout(posCard);
    posCardLayout->setContentsMargins(12, 8, 12, 8);
    auto *posTitle = new QLabel("현재 위치", this);
    posTitle->setStyleSheet(labelStyle);
    posTitle->setAlignment(Qt::AlignCenter);
    m_currentPosLabel = new QLabel("--", this);
    m_currentPosLabel->setStyleSheet("font-size: 28px; font-weight: bold; color: #4CAF50; padding: 4px 0;");
    m_currentPosLabel->setAlignment(Qt::AlignCenter);
    posCardLayout->addWidget(posTitle);
    posCardLayout->addWidget(m_currentPosLabel);
    cardsLayout->addWidget(posCard, 1);

    // 토크 카드
    auto *torqueCard = new QWidget(this);
    torqueCard->setStyleSheet("background: #252525; border: 1px solid #444; border-radius: 6px; padding: 8px;");
    auto *torqueCardLayout = new QVBoxLayout(torqueCard);
    torqueCardLayout->setContentsMargins(12, 8, 12, 8);
    auto *torqueTitle = new QLabel("현재 토크", this);
    torqueTitle->setStyleSheet(labelStyle);
    torqueTitle->setAlignment(Qt::AlignCenter);
    m_currentTorqueLabel = new QLabel("--", this);
    m_currentTorqueLabel->setStyleSheet("font-size: 28px; font-weight: bold; color: #42A5F5; padding: 4px 0;");
    m_currentTorqueLabel->setAlignment(Qt::AlignCenter);
    torqueCardLayout->addWidget(torqueTitle);
    torqueCardLayout->addWidget(m_currentTorqueLabel);
    cardsLayout->addWidget(torqueCard, 1);

    stateInnerLayout->addLayout(cardsLayout);

    // 범위 바
    auto *barRow = new QHBoxLayout();
    auto *barLabel = new QLabel("범위:", this);
    barLabel->setStyleSheet(labelStyle);
    barLabel->setFixedWidth(40);
    m_rangeBar = new QProgressBar(this);
    m_rangeBar->setRange(0, 100);
    m_rangeBar->setValue(50);
    m_rangeBar->setTextVisible(false);
    m_rangeBar->setFixedHeight(14);
    m_rangeBar->setStyleSheet(
        "QProgressBar { background: #333; border: 1px solid #444; border-radius: 7px; }"
        "QProgressBar::chunk { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
        "  stop:0 #388E3C, stop:1 #4CAF50); border-radius: 6px; }"
    );
    barRow->addWidget(barLabel);
    barRow->addWidget(m_rangeBar, 1);
    stateInnerLayout->addLayout(barRow);

    m_rangeWarningLabel = new QLabel("", this);
    m_rangeWarningLabel->setStyleSheet("color: #FF9800; font-weight: bold; font-size: 12px; padding-left: 44px;");
    m_rangeWarningLabel->setFixedHeight(18);
    stateInnerLayout->addWidget(m_rangeWarningLabel);

    // 토크 실시간 그래프
    auto *torqueGraphLabel = new QLabel("토크 그래프", this);
    torqueGraphLabel->setStyleSheet("color: #999; font-size: 11px; padding-left: 2px;");
    stateInnerLayout->addWidget(torqueGraphLabel);

    m_torqueGraph = new TorqueGraphWidget(this);
    m_torqueGraph->setFixedHeight(120);
    stateInnerLayout->addWidget(m_torqueGraph);

    rightLayout->addWidget(stateGroup);

    // === 조그운전 그룹 ===
    auto *jogGroup = new QGroupBox("조그운전", this);
    jogGroup->setStyleSheet(groupStyle);
    auto *jogLayout = new QVBoxLayout(jogGroup);
    jogLayout->setSpacing(10);

    // 조그 속도 설정
    auto *jogVelLayout = new QHBoxLayout();
    auto *jogVelLabel = new QLabel("조그 속도:", this);
    jogVelLabel->setStyleSheet(valueLabelStyle);
    jogVelLabel->setFixedWidth(80);
    m_jogVelocitySpin = new QDoubleSpinBox(this);
    m_jogVelocitySpin->setRange(0.1, 1000.0);
    m_jogVelocitySpin->setValue(10.0);
    m_jogVelocitySpin->setDecimals(2);
    m_jogVelocitySpin->setSuffix(" deg/s");
    m_jogVelocitySpin->setStyleSheet(spinStyle);
    jogVelLayout->addWidget(jogVelLabel);
    jogVelLayout->addWidget(m_jogVelocitySpin);
    jogVelLayout->addStretch();
    jogLayout->addLayout(jogVelLayout);

    // 조그 버튼들
    auto *jogBtnLayout = new QHBoxLayout();
    jogBtnLayout->setSpacing(10);

    m_jogCCWBtn = new QPushButton("◀ CCW", this);
    m_jogCCWBtn->setStyleSheet(
        "QPushButton { background: #1976D2; color: white; font-weight: bold; "
        "  padding: 12px 24px; border-radius: 6px; font-size: 14px; border: none; }"
        "QPushButton:hover { background: #1565C0; }"
        "QPushButton:pressed { background: #0D47A1; }"
    );
    m_jogCCWBtn->setMinimumHeight(45);

    m_jogStopBtn = new QPushButton("■ 정지", this);
    m_jogStopBtn->setStyleSheet(
        "QPushButton { background: #616161; color: white; font-weight: bold; "
        "  padding: 12px 24px; border-radius: 6px; font-size: 14px; border: none; }"
        "QPushButton:hover { background: #424242; }"
    );
    m_jogStopBtn->setMinimumHeight(45);

    m_jogCWBtn = new QPushButton("CW ▶", this);
    m_jogCWBtn->setStyleSheet(
        "QPushButton { background: #1976D2; color: white; font-weight: bold; "
        "  padding: 12px 24px; border-radius: 6px; font-size: 14px; border: none; }"
        "QPushButton:hover { background: #1565C0; }"
        "QPushButton:pressed { background: #0D47A1; }"
    );
    m_jogCWBtn->setMinimumHeight(45);

    jogBtnLayout->addWidget(m_jogCCWBtn);
    jogBtnLayout->addWidget(m_jogStopBtn);
    jogBtnLayout->addWidget(m_jogCWBtn);
    jogLayout->addLayout(jogBtnLayout);

    // 조그운전 연결
    connect(m_jogCWBtn, &QPushButton::pressed, this, &RangeLimitPage::onJogCW);
    connect(m_jogCWBtn, &QPushButton::released, this, &RangeLimitPage::onJogCWReleased);
    connect(m_jogCCWBtn, &QPushButton::pressed, this, &RangeLimitPage::onJogCCW);
    connect(m_jogCCWBtn, &QPushButton::released, this, &RangeLimitPage::onJogCCWReleased);
    connect(m_jogStopBtn, &QPushButton::clicked, this, &RangeLimitPage::onJogStop);

    // 초기 상태: 축이 선택되지 않았으므로 조그운전 비활성화
    m_jogCWBtn->setEnabled(false);
    m_jogCCWBtn->setEnabled(false);
    m_jogStopBtn->setEnabled(false);
    m_jogVelocitySpin->setEnabled(false);

    rightLayout->addWidget(jogGroup);

    // === 레인지 설정 그룹 ===
    auto *rangeGroup = new QGroupBox("레인지 설정", this);
    rangeGroup->setStyleSheet(groupStyle);
    auto *rangeGrid = new QGridLayout(rangeGroup);
    rangeGrid->setHorizontalSpacing(16);
    rangeGrid->setVerticalSpacing(10);

    // 헬퍼: 스핀박스 + 이동 버튼 + 저장 버튼 위젯 생성
    auto createSpinWithTwoButtons = [&](QDoubleSpinBox *&spin, QPushButton *&moveBtn, QPushButton *&saveBtn) -> QWidget* {
        auto *container = new QWidget(this);
        auto *h = new QHBoxLayout(container);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(3);
        spin = new QDoubleSpinBox(this);
        spin->setRange(-999999, 999999);
        spin->setDecimals(3);
        spin->setSuffix(" deg");
        spin->setStyleSheet(spinStyle);
        moveBtn = new QPushButton("이동", this);
        moveBtn->setFixedWidth(46);
        moveBtn->setStyleSheet(
            "QPushButton { background: #1565C0; color: white; border: 1px solid #1976D2; "
            "  padding: 5px 4px; border-radius: 4px; font-size: 11px; }"
            "QPushButton:hover { background: #1976D2; }"
        );
        saveBtn = new QPushButton("저장", this);
        saveBtn->setFixedWidth(46);
        saveBtn->setStyleSheet(
            "QPushButton { background: #2E7D32; color: white; border: 1px solid #4CAF50; "
            "  padding: 5px 4px; border-radius: 4px; font-size: 11px; }"
            "QPushButton:hover { background: #388E3C; }"
        );
        h->addWidget(spin, 1);
        h->addWidget(moveBtn);
        h->addWidget(saveBtn);
        return container;
    };

    // 라벨 헬퍼 (컴팩트)
    auto makeLabel = [&](const QString &text) -> QLabel* {
        auto *lbl = new QLabel(text, this);
        lbl->setStyleSheet(valueLabelStyle + " padding: 0 2px;");
        lbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        lbl->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        return lbl;
    };

    int row = 0;

    // Row 0: 제로셋 / 초기 위치
    m_zeroSetBtn = new QPushButton("제로셋", this);
    m_zeroSetBtn->setStyleSheet(
        "QPushButton { background: #7B1FA2; color: white; font-weight: bold; "
        "  padding: 8px 16px; border-radius: 4px; font-size: 12px; border: none; }"
        "QPushButton:hover { background: #9C27B0; }"
    );
    m_zeroSetBtn->setMinimumHeight(35);
    rangeGrid->addWidget(makeLabel("제로셋:"), row, 0);
    rangeGrid->addWidget(m_zeroSetBtn, row, 1);
    rangeGrid->addWidget(makeLabel("초기위치:"), row, 2);
    rangeGrid->addWidget(createSpinWithTwoButtons(m_initialPosSpin, m_moveInitPosBtn, m_saveInitPosBtn), row, 3);
    row++;

    // 구분선
    auto *sep1 = new QFrame(this);
    sep1->setFrameShape(QFrame::HLine);
    sep1->setStyleSheet("color: #3a3a3a;");
    rangeGrid->addWidget(sep1, row, 0, 1, 4);
    row++;

    // Row 2: 리미트 Min / Max
    rangeGrid->addWidget(makeLabel("Min:"), row, 0);
    rangeGrid->addWidget(createSpinWithTwoButtons(m_limitMinSpin, m_moveLimitMinBtn, m_saveLimitMinBtn), row, 1);
    rangeGrid->addWidget(makeLabel("Max:"), row, 2);
    rangeGrid->addWidget(createSpinWithTwoButtons(m_limitMaxSpin, m_moveLimitMaxBtn, m_saveLimitMaxBtn), row, 3);

    // 그리드 열 비율 (라벨 열을 최소화)
    rangeGrid->setColumnStretch(0, 0);
    rangeGrid->setColumnStretch(1, 1);
    rangeGrid->setColumnStretch(2, 0);
    rangeGrid->setColumnStretch(3, 1);

    connect(m_zeroSetBtn, &QPushButton::clicked, this, &RangeLimitPage::onZeroSet);

    // 이동 버튼: 저장된 위치로 모터 이동
    connect(m_moveInitPosBtn, &QPushButton::clicked, this, &RangeLimitPage::onMoveToInitialPosition);
    connect(m_moveLimitMinBtn, &QPushButton::clicked, this, &RangeLimitPage::onMoveToLimitMin);
    connect(m_moveLimitMaxBtn, &QPushButton::clicked, this, &RangeLimitPage::onMoveToLimitMax);

    // 저장 버튼: 팝업에서 입력값/현재위치 선택하여 저장
    connect(m_saveInitPosBtn, &QPushButton::clicked, this, &RangeLimitPage::onSaveInitialPosition);
    connect(m_saveLimitMinBtn, &QPushButton::clicked, this, &RangeLimitPage::onSaveLimitMin);
    connect(m_saveLimitMaxBtn, &QPushButton::clicked, this, &RangeLimitPage::onSaveLimitMax);

    rightLayout->addWidget(rangeGroup);

    // === 액션 버튼 ===
    auto *actionLayout = new QHBoxLayout();
    actionLayout->setSpacing(10);

    m_applyBtn = new QPushButton("✓ 적용", this);
    m_applyBtn->setStyleSheet(
        "QPushButton { background: #1565C0; color: white; font-weight: bold; "
        "  padding: 10px 20px; border-radius: 6px; font-size: 13px; border: none; }"
        "QPushButton:hover { background: #1976D2; }"
    );
    m_applyBtn->setMinimumHeight(40);
    connect(m_applyBtn, &QPushButton::clicked, this, &RangeLimitPage::onApplyRange);

    m_sendBtn = new QPushButton("▶ 엔진 전송", this);
    m_sendBtn->setStyleSheet(
        "QPushButton { background: #E65100; color: white; font-weight: bold; "
        "  padding: 10px 20px; border-radius: 6px; font-size: 13px; border: none; }"
        "QPushButton:hover { background: #F57C00; }"
    );
    m_sendBtn->setMinimumHeight(40);
    connect(m_sendBtn, &QPushButton::clicked, this, &RangeLimitPage::onSendRange);

    actionLayout->addStretch();
    actionLayout->addWidget(m_applyBtn);
    actionLayout->addWidget(m_sendBtn);
    rightLayout->addLayout(actionLayout);

    rightLayout->addStretch();

    // =====================================================
    //  메인 레이아웃 조립
    // =====================================================
    mainLayout->addWidget(leftPanel, 3);   // 축 테이블 30%
    mainLayout->addWidget(rightPanel, 7);  // 설정 영역 70%

    setStyleSheet("background-color: #1e1e1e;");
}

void RangeLimitPage::refreshTable()
{
    m_axisTable->setRowCount(0);
    if (!m_model) return;

    for (int i = 0; i < m_model->count(); ++i) {
        const auto &axis = m_model->getAxis(i);
        int row = m_axisTable->rowCount();
        m_axisTable->insertRow(row);
        m_axisTable->setItem(row, 0, new QTableWidgetItem(QString::number(axis.axisNumber)));
        m_axisTable->setItem(row, 1, new QTableWidgetItem(axis.axisName));
        m_axisTable->setItem(row, 2, new QTableWidgetItem(QString::number(axis.limitMin, 'f', 2)));
        m_axisTable->setItem(row, 3, new QTableWidgetItem(QString::number(axis.limitMax, 'f', 2)));

        // 레인지 설정 여부에 따른 배경색
        QColor bg = axis.rangeConfigured ? QColor(76, 175, 80, 30) : QColor(255, 152, 0, 30);
        for (int c = 0; c < m_axisTable->columnCount(); ++c) {
            if (auto *item = m_axisTable->item(row, c))
                item->setBackground(bg);
        }
    }
}

void RangeLimitPage::onAxisSelected(int row, int col)
{
    Q_UNUSED(col);
    if (!m_model || row < 0 || row >= m_model->count()) return;

    m_selectedAxis = m_model->getAxis(row).axisNumber;
    const auto &axis = m_model->getAxis(row);

    // 선택 축 헤더 업데이트
    m_selectedAxisLabel->setText(
        QString("축 #%1 — %2").arg(axis.axisNumber).arg(axis.axisName));

    m_limitMinSpin->setValue(axis.limitMin);
    m_limitMaxSpin->setValue(axis.limitMax);
    m_initialPosSpin->setValue(axis.initialPosition);
    
    // 모터 상태가 없으면 초기 위치로 초기화
    if (!m_motorStates.contains(m_selectedAxis)) {
        MotorState state;
        state.axisNumber = m_selectedAxis;
        state.currentPosition = axis.initialPosition;
        state.currentVelocity = 0.0;
        m_motorStates[m_selectedAxis] = state;
    }

    // 축 변경 시 토크 그래프 초기화
    m_torqueGraph->clear();
    m_mockTorquePhase = 0.0;
    
    updatePositionDisplay(m_selectedAxis);
    
    // 조그운전 버튼 활성화/비활성화
    bool enabled = (m_selectedAxis >= 0);
    m_jogCWBtn->setEnabled(enabled);
    m_jogCCWBtn->setEnabled(enabled);
    m_jogStopBtn->setEnabled(enabled);
    m_jogVelocitySpin->setEnabled(enabled);
}

void RangeLimitPage::updatePositionDisplay(int axisNumber)
{
    if (!m_motorStates.contains(axisNumber)) {
        m_currentPosLabel->setText("--");
        m_currentTorqueLabel->setText("--");
        return;
    }

    const auto &state = m_motorStates[axisNumber];
    m_currentPosLabel->setText(QString::number(state.currentPosition, 'f', 3) + " deg");
    m_currentTorqueLabel->setText(QString::number(state.currentTorque, 'f', 3) + " Nm");

    // 레인지 바 업데이트
    double min = m_limitMinSpin->value();
    double max = m_limitMaxSpin->value();
    if (max > min) {
        double ratio = (state.currentPosition - min) / (max - min) * 100.0;
        m_rangeBar->setValue(qBound(0, static_cast<int>(ratio), 100));

        // 리미트 접근 경고
        double margin = (max - min) * 0.1;
        if (state.currentPosition <= min + margin) {
            m_rangeWarningLabel->setText("경고: 하한 리미트 접근 중!");
            m_rangeBar->setStyleSheet(
                "QProgressBar { background: #333; border: 1px solid #555; border-radius: 3px; }"
                "QProgressBar::chunk { background: #FF9800; border-radius: 2px; }"
            );
        } else if (state.currentPosition >= max - margin) {
            m_rangeWarningLabel->setText("경고: 상한 리미트 접근 중!");
            m_rangeBar->setStyleSheet(
                "QProgressBar { background: #333; border: 1px solid #555; border-radius: 3px; }"
                "QProgressBar::chunk { background: #FF9800; border-radius: 2px; }"
            );
        } else {
            m_rangeWarningLabel->setText("");
            m_rangeBar->setStyleSheet(
                "QProgressBar { background: #333; border: 1px solid #555; border-radius: 3px; }"
                "QProgressBar::chunk { background: #4CAF50; border-radius: 2px; }"
            );
        }
    } else {
        m_rangeBar->setValue(50);
        m_rangeWarningLabel->setText("");
        m_rangeBar->setStyleSheet(
            "QProgressBar { background: #333; border: 1px solid #555; border-radius: 3px; }"
            "QProgressBar::chunk { background: #4CAF50; border-radius: 2px; }"
        );
    }
}

void RangeLimitPage::onZeroSet()
{
    if (!m_engine || m_selectedAxis < 0) return;
    
    // 엔진에 제로셋 명령 전송 (현재 위치를 0으로 설정)
    m_engine->zeroSet(m_selectedAxis);
    
    // UI에서 즉시 현재 위치를 0으로 표시
    if (m_motorStates.contains(m_selectedAxis)) {
        m_motorStates[m_selectedAxis].currentPosition = 0.0;
        updatePositionDisplay(m_selectedAxis);
    }
}

// 팝업 다이얼로그: 입력값 또는 현재위치 선택 (큰 버튼 방식)
class SaveValueDialog : public QDialog
{
public:
    enum SaveOption {
        InputValue,
        CurrentPosition,
        Cancelled
    };

    explicit SaveValueDialog(double inputValue, double currentPos, QWidget *parent = nullptr)
        : QDialog(parent), m_selectedOption(Cancelled)
    {
        setWindowTitle("값 저장");
        setModal(true);
        setFixedSize(320, 200);
        setStyleSheet(
            "QDialog { background: #2b2b2b; border: 2px solid #555; border-radius: 8px; }"
        );

        auto *layout = new QVBoxLayout(this);
        layout->setSpacing(12);
        layout->setContentsMargins(20, 16, 20, 16);

        auto *titleLabel = new QLabel("저장할 값을 선택하세요", this);
        titleLabel->setStyleSheet("color: #eee; font-size: 14px; font-weight: bold;");
        titleLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(titleLabel);

        // 입력값 버튼
        auto *inputBtn = new QPushButton(this);
        inputBtn->setText(QString("📝  입력값\n%1 deg").arg(inputValue, 0, 'f', 3));
        inputBtn->setMinimumHeight(52);
        inputBtn->setStyleSheet(
            "QPushButton { background: #2E7D32; color: white; font-size: 13px; font-weight: bold; "
            "  border: 2px solid #4CAF50; border-radius: 8px; padding: 8px; text-align: center; }"
            "QPushButton:hover { background: #388E3C; border-color: #66BB6A; }"
            "QPushButton:pressed { background: #1B5E20; }"
        );
        connect(inputBtn, &QPushButton::clicked, this, [this]() {
            m_selectedOption = InputValue;
            accept();
        });
        layout->addWidget(inputBtn);

        // 현재위치 버튼
        auto *currentBtn = new QPushButton(this);
        currentBtn->setText(QString("📍  현재위치\n%1 deg").arg(currentPos, 0, 'f', 3));
        currentBtn->setMinimumHeight(52);
        currentBtn->setStyleSheet(
            "QPushButton { background: #1565C0; color: white; font-size: 13px; font-weight: bold; "
            "  border: 2px solid #1976D2; border-radius: 8px; padding: 8px; text-align: center; }"
            "QPushButton:hover { background: #1976D2; border-color: #42A5F5; }"
            "QPushButton:pressed { background: #0D47A1; }"
        );
        connect(currentBtn, &QPushButton::clicked, this, [this]() {
            m_selectedOption = CurrentPosition;
            accept();
        });
        layout->addWidget(currentBtn);
    }

    SaveOption selectedOption() const { return m_selectedOption; }

private:
    SaveOption m_selectedOption;
};

// 이동 버튼 핸들러
void RangeLimitPage::onMoveToInitialPosition()
{
    if (!m_engine || m_selectedAxis < 0) return;
    double targetPos = m_initialPosSpin->value();
    double velocity = 100.0; // 기본 속도
    m_engine->moveAbsolute(m_selectedAxis, targetPos, velocity);
    
    // UI에서 즉시 위치 업데이트 (시뮬레이션)
    if (!m_motorStates.contains(m_selectedAxis)) {
        MotorState state;
        state.axisNumber = m_selectedAxis;
        m_motorStates[m_selectedAxis] = state;
    }
    m_motorStates[m_selectedAxis].currentPosition = targetPos;
    m_motorStates[m_selectedAxis].currentVelocity = 0.0;
    m_motorStates[m_selectedAxis].isMoving = false;
    updatePositionDisplay(m_selectedAxis);
}

void RangeLimitPage::onMoveToLimitMin()
{
    if (!m_engine || m_selectedAxis < 0) return;
    double targetPos = m_limitMinSpin->value();
    double velocity = 100.0; // 기본 속도
    m_engine->moveAbsolute(m_selectedAxis, targetPos, velocity);
    
    // UI에서 즉시 위치 업데이트 (시뮬레이션)
    if (!m_motorStates.contains(m_selectedAxis)) {
        MotorState state;
        state.axisNumber = m_selectedAxis;
        m_motorStates[m_selectedAxis] = state;
    }
    m_motorStates[m_selectedAxis].currentPosition = targetPos;
    m_motorStates[m_selectedAxis].currentVelocity = 0.0;
    m_motorStates[m_selectedAxis].isMoving = false;
    updatePositionDisplay(m_selectedAxis);
}

void RangeLimitPage::onMoveToLimitMax()
{
    if (!m_engine || m_selectedAxis < 0) return;
    double targetPos = m_limitMaxSpin->value();
    double velocity = 100.0; // 기본 속도
    m_engine->moveAbsolute(m_selectedAxis, targetPos, velocity);
    
    // UI에서 즉시 위치 업데이트 (시뮬레이션)
    if (!m_motorStates.contains(m_selectedAxis)) {
        MotorState state;
        state.axisNumber = m_selectedAxis;
        m_motorStates[m_selectedAxis] = state;
    }
    m_motorStates[m_selectedAxis].currentPosition = targetPos;
    m_motorStates[m_selectedAxis].currentVelocity = 0.0;
    m_motorStates[m_selectedAxis].isMoving = false;
    updatePositionDisplay(m_selectedAxis);
}

// 저장 버튼 핸들러
void RangeLimitPage::onSaveInitialPosition()
{
    if (m_selectedAxis < 0) return;
    double inputVal = m_initialPosSpin->value();
    double currentPos = m_motorStates.contains(m_selectedAxis)
                        ? m_motorStates[m_selectedAxis].currentPosition : 0.0;

    SaveValueDialog dialog(inputVal, currentPos, this);
    if (dialog.exec() == QDialog::Accepted) {
        if (dialog.selectedOption() == SaveValueDialog::CurrentPosition) {
            m_initialPosSpin->setValue(currentPos);
        }
        // InputValue → 스핀박스 값 그대로 유지
    }
}

void RangeLimitPage::onSaveLimitMin()
{
    if (m_selectedAxis < 0) return;
    double inputVal = m_limitMinSpin->value();
    double currentPos = m_motorStates.contains(m_selectedAxis)
                        ? m_motorStates[m_selectedAxis].currentPosition : 0.0;

    SaveValueDialog dialog(inputVal, currentPos, this);
    if (dialog.exec() == QDialog::Accepted) {
        if (dialog.selectedOption() == SaveValueDialog::CurrentPosition) {
            m_limitMinSpin->setValue(currentPos);
        }
    }
}

void RangeLimitPage::onSaveLimitMax()
{
    if (m_selectedAxis < 0) return;
    double inputVal = m_limitMaxSpin->value();
    double currentPos = m_motorStates.contains(m_selectedAxis)
                        ? m_motorStates[m_selectedAxis].currentPosition : 0.0;

    SaveValueDialog dialog(inputVal, currentPos, this);
    if (dialog.exec() == QDialog::Accepted) {
        if (dialog.selectedOption() == SaveValueDialog::CurrentPosition) {
            m_limitMaxSpin->setValue(currentPos);
        }
    }
}

void RangeLimitPage::onApplyRange()
{
    if (!m_model || m_selectedAxis < 0) return;

    for (int i = 0; i < m_model->count(); ++i) {
        if (m_model->getAxis(i).axisNumber == m_selectedAxis) {
            AxisConfig axis = m_model->getAxis(i);
            axis.limitMin = m_limitMinSpin->value();
            axis.limitMax = m_limitMaxSpin->value();
            axis.initialPosition = m_initialPosSpin->value();
            axis.rangeConfigured = true;
            m_model->updateAxis(i, axis);
            refreshTable();
            emit rangeConfigured(m_selectedAxis);
            break;
        }
    }
}

void RangeLimitPage::onSendRange()
{
    if (!m_engine || m_selectedAxis < 0) return;
    m_engine->setRange(m_selectedAxis, m_limitMinSpin->value(), m_limitMaxSpin->value());
}

void RangeLimitPage::onJogCW()
{
    if (!m_engine || m_selectedAxis < 0) return;
    double velocity = m_jogVelocitySpin->value();
    m_engine->jogCW(m_selectedAxis, velocity);
    
    // 시뮬레이션 시작
    m_currentJogDirection = JogDirection::CW;
    m_lastJogUpdateTime = QDateTime::currentMSecsSinceEpoch();
    
    // 모터 상태가 없으면 초기화
    if (!m_motorStates.contains(m_selectedAxis)) {
        MotorState state;
        state.axisNumber = m_selectedAxis;
        // 현재 위치가 표시되어 있으면 그 값을 사용, 없으면 초기 위치 사용
        QString posText = m_currentPosLabel->text();
        double initialPos = (posText == "--" || posText.isEmpty()) ? m_initialPosSpin->value() : posText.toDouble();
        state.currentPosition = initialPos;
        state.currentVelocity = 0.0;
        m_motorStates[m_selectedAxis] = state;
    }
    
    // 즉시 속도 설정 및 표시 업데이트
    MotorState &state = m_motorStates[m_selectedAxis];
    state.currentVelocity = velocity;
    state.isMoving = true;
    updatePositionDisplay(m_selectedAxis);
    
    m_jogSimulationTimer->start();
}

void RangeLimitPage::onJogCCW()
{
    if (!m_engine || m_selectedAxis < 0) return;
    double velocity = m_jogVelocitySpin->value();
    m_engine->jogCCW(m_selectedAxis, velocity);
    
    // 시뮬레이션 시작
    m_currentJogDirection = JogDirection::CCW;
    m_lastJogUpdateTime = QDateTime::currentMSecsSinceEpoch();
    
    // 모터 상태가 없으면 초기화
    if (!m_motorStates.contains(m_selectedAxis)) {
        MotorState state;
        state.axisNumber = m_selectedAxis;
        // 현재 위치가 표시되어 있으면 그 값을 사용, 없으면 초기 위치 사용
        QString posText = m_currentPosLabel->text();
        double initialPos = (posText == "--" || posText.isEmpty()) ? m_initialPosSpin->value() : posText.toDouble();
        state.currentPosition = initialPos;
        state.currentVelocity = 0.0;
        m_motorStates[m_selectedAxis] = state;
    }
    
    // 즉시 속도 설정 및 표시 업데이트
    MotorState &state = m_motorStates[m_selectedAxis];
    state.currentVelocity = velocity;
    state.isMoving = true;
    updatePositionDisplay(m_selectedAxis);
    
    m_jogSimulationTimer->start();
}

void RangeLimitPage::onJogStop()
{
    if (!m_engine || m_selectedAxis < 0) return;
    m_engine->jogStop(m_selectedAxis);
    
    // 시뮬레이션 정지
    m_currentJogDirection = JogDirection::None;
    m_jogSimulationTimer->stop();
    
    // 속도를 0으로 설정
    if (m_motorStates.contains(m_selectedAxis)) {
        m_motorStates[m_selectedAxis].currentVelocity = 0.0;
        updatePositionDisplay(m_selectedAxis);
    }
}

void RangeLimitPage::onJogCWReleased()
{
    if (!m_engine || m_selectedAxis < 0) return;
    m_engine->jogStop(m_selectedAxis);
    
    // 시뮬레이션 정지
    if (m_currentJogDirection == JogDirection::CW) {
        m_currentJogDirection = JogDirection::None;
        m_jogSimulationTimer->stop();
        
        // 속도를 0으로 설정
        if (m_motorStates.contains(m_selectedAxis)) {
            m_motorStates[m_selectedAxis].currentVelocity = 0.0;
            updatePositionDisplay(m_selectedAxis);
        }
    }
}

void RangeLimitPage::onJogCCWReleased()
{
    if (!m_engine || m_selectedAxis < 0) return;
    m_engine->jogStop(m_selectedAxis);
    
    // 시뮬레이션 정지
    if (m_currentJogDirection == JogDirection::CCW) {
        m_currentJogDirection = JogDirection::None;
        m_jogSimulationTimer->stop();
        
        // 속도를 0으로 설정
        if (m_motorStates.contains(m_selectedAxis)) {
            m_motorStates[m_selectedAxis].currentVelocity = 0.0;
            updatePositionDisplay(m_selectedAxis);
        }
    }
}

void RangeLimitPage::onJogSimulationTimer()
{
    if (m_selectedAxis < 0 || m_currentJogDirection == JogDirection::None) {
        m_jogSimulationTimer->stop();
        return;
    }
    
    if (!m_motorStates.contains(m_selectedAxis)) {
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
    
    double velocity = m_jogVelocitySpin->value(); // mm/s
    double deltaTimeSeconds = deltaTime / 1000.0; // 초 단위로 변환
    double deltaPosition = velocity * deltaTimeSeconds; // 이동 거리 (mm)
    
    MotorState &state = m_motorStates[m_selectedAxis];
    
    // 방향에 따라 위치 업데이트
    if (m_currentJogDirection == JogDirection::CW) {
        state.currentPosition += deltaPosition;
    } else if (m_currentJogDirection == JogDirection::CCW) {
        state.currentPosition -= deltaPosition;
    }
    
    state.currentVelocity = velocity;
    state.isMoving = true;
    
    // 리미트 체크
    double minLimit = m_limitMinSpin->value();
    double maxLimit = m_limitMaxSpin->value();
    
    if (maxLimit > minLimit) {
        if (state.currentPosition <= minLimit && m_currentJogDirection == JogDirection::CCW) {
            state.currentPosition = minLimit;
            state.currentVelocity = 0.0;
            state.isMoving = false;
            m_currentJogDirection = JogDirection::None;
            m_jogSimulationTimer->stop();
        } else if (state.currentPosition >= maxLimit && m_currentJogDirection == JogDirection::CW) {
            state.currentPosition = maxLimit;
            state.currentVelocity = 0.0;
            state.isMoving = false;
            m_currentJogDirection = JogDirection::None;
            m_jogSimulationTimer->stop();
        }
    }
    
    m_lastJogUpdateTime = currentTime;
    updatePositionDisplay(m_selectedAxis);
}

void RangeLimitPage::onMockTorqueTimer()
{
    // Mock 토크 데이터 생성: 기본 사인파 + 노이즈 + 조그 시 추가 토크
    m_mockTorquePhase += 0.05;

    // 기본 사인파 (느린 진동)
    double baseTorque = 0.8 * qSin(m_mockTorquePhase * 0.7);

    // 고주파 노이즈
    double noise = 0.15 * qSin(m_mockTorquePhase * 5.3)
                 + 0.08 * qSin(m_mockTorquePhase * 13.7);

    // 랜덤 스파이크 (가끔)
    double spike = 0.0;
    int rnd = static_cast<int>(m_mockTorquePhase * 1000) % 100;
    if (rnd < 3) {
        spike = (rnd % 2 == 0 ? 1.0 : -1.0) * 0.5;
    }

    // 조그 운전 시 부하 토크 추가
    double jogTorque = 0.0;
    if (m_currentJogDirection == JogDirection::CW) {
        jogTorque = 1.5 + 0.3 * qSin(m_mockTorquePhase * 3.0);
    } else if (m_currentJogDirection == JogDirection::CCW) {
        jogTorque = -1.5 - 0.3 * qSin(m_mockTorquePhase * 3.0);
    }

    double totalTorque = baseTorque + noise + spike + jogTorque;

    // 토크 그래프에 값 추가
    m_torqueGraph->addTorqueValue(totalTorque);

    // 선택된 축의 motorState 에도 토크값 반영
    if (m_selectedAxis >= 0 && m_motorStates.contains(m_selectedAxis)) {
        m_motorStates[m_selectedAxis].currentTorque = totalTorque;
        m_currentTorqueLabel->setText(QString::number(totalTorque, 'f', 3) + " Nm");
    }
}
