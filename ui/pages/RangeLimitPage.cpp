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
#include <QMouseEvent>
#include <QRadialGradient>
#include <QPainter>

// ═══════════════════════════════════════════════════════════════
//  RangeGaugeWidget 구현
// ═══════════════════════════════════════════════════════════════
RangeGaugeWidget::RangeGaugeWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(20);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void RangeGaugeWidget::setRange(double min, double max)
{
    m_rangeMin = min;
    m_rangeMax = max;
    update();
}

void RangeGaugeWidget::setCurrentPosition(double pos)
{
    m_currentPos = pos;
    update();
}

void RangeGaugeWidget::setInitialPosition(double pos)
{
    m_initialPos = pos;
    update();
}

void RangeGaugeWidget::setLimitMin(double min)
{
    m_limitMin = min;
    update();
}

void RangeGaugeWidget::setLimitMax(double max)
{
    m_limitMax = max;
    update();
}

void RangeGaugeWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    int w = width();
    int h = height();
    int barHeight = 14;
    int barTop = (h - barHeight) / 2;
    int margin = 2;
    int barWidth = w - margin * 2;

    // 배경 (게이지바)
    QRect barRect(margin, barTop, barWidth, barHeight);
    painter.fillRect(barRect, QColor(0x33, 0x33, 0x33));
    painter.setPen(QPen(QColor(0x44, 0x44, 0x44), 1));
    painter.drawRoundedRect(barRect, 7, 7);

    // 범위가 유효한 경우에만 표시
    if (m_limitMax > m_limitMin) {
        // m_limitMin~m_limitMax가 게이지의 중앙 2/3을 차지하도록 스케일 계산
        double limitRange = m_limitMax - m_limitMin;
        double totalRange = limitRange * 1.5;
        double marginValue = limitRange * 0.25;
        double displayMin = m_limitMin - marginValue;
        double displayMax = m_limitMax + marginValue;
        
        // 리미트 Min과 Max 위치 계산
        int limitMinX = xFromValue(m_limitMin);
        int limitMaxX = xFromValue(m_limitMax);
        
        // limitMin~limitMax 사이 초록색 영역 표시 (움직일 수 있는 부분)
        int greenLeft = qMax(margin, limitMinX);
        int greenRight = qMin(margin + barWidth, limitMaxX);
        if (greenRight > greenLeft) {
            QRect greenRect(greenLeft, barTop, greenRight - greenLeft, barHeight);
            QLinearGradient grad(greenRect.left(), 0, greenRect.right(), 0);
            grad.setColorAt(0.0, QColor(0x38, 0x8E, 0x3C));
            grad.setColorAt(1.0, QColor(0x4C, 0xAF, 0x50));
            painter.setBrush(grad);
            painter.setPen(Qt::NoPen);
            painter.drawRoundedRect(greenRect, 6, 6);
        }
        
        // 리미트 Min 표시 (파란 동그라미) - 드래그 가능
        painter.setPen(QPen(QColor(0x42, 0xA5, 0xF5), 2));
        painter.setBrush(QColor(0x42, 0xA5, 0xF5));
        painter.drawEllipse(QPoint(limitMinX, barTop + barHeight / 2), 7, 7);

        // 리미트 Max 표시 (파란 동그라미) - 드래그 가능
        painter.setBrush(QColor(0x42, 0xA5, 0xF5));
        painter.drawEllipse(QPoint(limitMaxX, barTop + barHeight / 2), 7, 7);
        
        // 현재 위치 표시 (빨간 동그라미) - 게이지 밖으로도 표시 가능
        int currentX = xFromValue(m_currentPos);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0xFF, 0x44, 0x44)); // 빨간색
        painter.drawEllipse(QPoint(currentX, barTop + barHeight / 2), 6, 6);

        // 초기 위치 표시 (노란 동그라미) - 게이지 밖으로도 표시 가능
        int initialX = xFromValue(m_initialPos);
        painter.setBrush(QColor(0xFF, 0xCC, 0x00)); // 노란색
        painter.drawEllipse(QPoint(initialX, barTop + barHeight / 2), 5, 5);
    }
}

RangeGaugeWidget::DragHandle RangeGaugeWidget::getHandleAt(const QPoint &pos)
{
    int barHeight = 14;
    int barTop = (height() - barHeight) / 2;
    int handleRadius = 7;
    
    int minX = xFromValue(m_limitMin);
    int maxX = xFromValue(m_limitMax);
    
    QPoint minCenter(minX, barTop + barHeight / 2);
    QPoint maxCenter(maxX, barTop + barHeight / 2);
    
    int minDist = (pos - minCenter).manhattanLength();
    int maxDist = (pos - maxCenter).manhattanLength();
    
    if (minDist < handleRadius * 2) {
        return MinHandle;
    } else if (maxDist < handleRadius * 2) {
        return MaxHandle;
    }
    
    return None;
}

double RangeGaugeWidget::valueFromX(int x)
{
    int w = width();
    int margin = 2;
    int barWidth = w - margin * 2;
    
    if (m_limitMax <= m_limitMin) {
        return m_limitMin;
    }
    
    // m_limitMin~m_limitMax가 게이지의 중앙 2/3을 차지하도록 스케일 계산
    double limitRange = m_limitMax - m_limitMin;
    // limitRange가 2/3을 차지하므로, 전체 범위는 limitRange / (2/3) = limitRange * 1.5
    double totalRange = limitRange * 1.5;
    // 좌우 여백: (totalRange - limitRange) / 2 = limitRange * 0.25
    double marginValue = limitRange * 0.25;
    double displayMin = m_limitMin - marginValue;
    double displayMax = m_limitMax + marginValue;
    
    // X 좌표를 값으로 변환
    double ratio = static_cast<double>(x - margin) / barWidth;
    return displayMin + ratio * (displayMax - displayMin);
}

int RangeGaugeWidget::xFromValue(double value)
{
    int w = width();
    int margin = 2;
    int barWidth = w - margin * 2;
    
    if (m_limitMax <= m_limitMin) {
        return margin;
    }
    
    // m_limitMin~m_limitMax가 게이지의 중앙 2/3을 차지하도록 스케일 계산
    double limitRange = m_limitMax - m_limitMin;
    double totalRange = limitRange * 1.5;
    double marginValue = limitRange * 0.25;
    double displayMin = m_limitMin - marginValue;
    double displayMax = m_limitMax + marginValue;
    
    // 값을 X 좌표로 변환
    double range = displayMax - displayMin;
    if (range <= 0) {
        return margin;
    }
    
    double ratio = (value - displayMin) / range;
    return margin + static_cast<int>(ratio * barWidth);
}

void RangeGaugeWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragHandle = getHandleAt(event->pos());
        m_lastMousePos = event->pos();
        if (m_dragHandle != None) {
            setCursor(Qt::SizeHorCursor);
        }
    }
    QWidget::mousePressEvent(event);
}

void RangeGaugeWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragHandle != None && (event->buttons() & Qt::LeftButton)) {
        int w = width();
        int margin = 2;
        int barWidth = w - margin * 2;
        
        // 마우스 위치를 값으로 변환 (게이지 밖으로도 이동 가능)
        double newValue = valueFromX(event->pos().x());
        
        if (m_dragHandle == MinHandle) {
            m_limitMin = newValue;
            emit limitMinChanged(newValue);
        } else if (m_dragHandle == MaxHandle) {
            m_limitMax = newValue;
            emit limitMaxChanged(newValue);
        }
        
        update();
        m_lastMousePos = event->pos();
    } else {
        DragHandle handle = getHandleAt(event->pos());
        if (handle != None) {
            setCursor(Qt::SizeHorCursor);
        } else {
            setCursor(Qt::ArrowCursor);
        }
    }
    QWidget::mouseMoveEvent(event);
}

void RangeGaugeWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragHandle = None;
        setCursor(Qt::ArrowCursor);
    }
    QWidget::mouseReleaseEvent(event);
}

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

// ═══════════════════════════════════════════════════════════════
//  SensorWidget 구현
// ═══════════════════════════════════════════════════════════════
SensorWidget::SensorWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(20, 20);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void SensorWidget::setSensorActive(bool active)
{
    if (m_isActive != active) {
        m_isActive = active;
        update();
    }
}

void SensorWidget::setSensorEnabled(bool enabled)
{
    if (m_isEnabled != enabled) {
        m_isEnabled = enabled;
        update();
    }
}

void SensorWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    int w = width();
    int h = height();
    int centerX = w / 2;
    int centerY = h / 2;
    int radius = qMin(w, h) / 2 - 2;

    // 배경 원 (어두운 회색)
    painter.setPen(QPen(QColor(0x33, 0x33, 0x33), 1));
    painter.setBrush(QColor(0x22, 0x22, 0x22));
    painter.drawEllipse(centerX - radius, centerY - radius, radius * 2, radius * 2);

    // 센서가 활성화되어 있고 감지되었을 때 LED 효과
    if (m_isEnabled && m_isActive) {
        // 밝은 LED 효과 (빨간색)
        QRadialGradient grad(centerX, centerY, radius);
        grad.setColorAt(0.0, QColor(0xF4, 0x43, 0x36));
        grad.setColorAt(0.5, QColor(0xEF, 0x53, 0x50));
        grad.setColorAt(1.0, QColor(0xC6, 0x28, 0x28));
        painter.setBrush(grad);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(centerX - radius, centerY - radius, radius * 2, radius * 2);

        // 외곽 글로우 효과 (작은 크기에서는 얇게)
        painter.setPen(QPen(QColor(0xE5, 0x73, 0x73), 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(centerX - radius - 1, centerY - radius - 1, (radius + 1) * 2, (radius + 1) * 2);
    } else if (m_isEnabled && !m_isActive) {
        // 센서 활성화되었지만 감지 안 됨 (어두운 회색)
        painter.setPen(QPen(QColor(0x55, 0x55, 0x55), 1));
        painter.setBrush(QColor(0x33, 0x33, 0x33));
        painter.drawEllipse(centerX - radius, centerY - radius, radius * 2, radius * 2);
    } else {
        // 센서 비활성화 (회색)
        painter.setPen(QPen(QColor(0x55, 0x55, 0x55), 1));
        painter.setBrush(QColor(0x33, 0x33, 0x33));
        painter.drawEllipse(centerX - radius, centerY - radius, radius * 2, radius * 2);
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

    // 목표 위치 이동 타이머 초기화
    m_moveToTargetTimer = new QTimer(this);
    m_moveToTargetTimer->setInterval(50); // 50ms마다 업데이트 (20Hz)
    connect(m_moveToTargetTimer, &QTimer::timeout, this, &RangeLimitPage::onMoveToTargetTimer);
    m_isMovingToTarget = false;

    // 왕복테스트 타이머 (목표 도달 확인용, 50ms)
    m_roundTripTimer = new QTimer(this);
    m_roundTripTimer->setInterval(50);
    connect(m_roundTripTimer, &QTimer::timeout, this, &RangeLimitPage::onRoundTripTimer);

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

    // 모든 축에 대해 모터 상태 초기화 (토크 등 전체 축 데이터 업데이트를 위해)
    if (m_model) {
        for (int i = 0; i < m_model->count(); ++i) {
            const auto &axis = m_model->getAxis(i);
            if (!m_motorStates.contains(axis.axisNumber)) {
                MotorState state;
                state.axisNumber = axis.axisNumber;
                state.currentPosition = axis.initialPosition;
                state.currentVelocity = 0.0;
                state.currentTorque = 0.0;
                m_motorStates[axis.axisNumber] = state;
            }
        }
    }

    refreshTable();
}

void RangeLimitPage::updateMotorState(int axisNumber, const MotorState &state)
{
    // 실제 데이터가 오면 시뮬레이션 중단
    if (axisNumber == m_selectedAxis && m_currentJogDirection != JogDirection::None) {
        m_currentJogDirection = JogDirection::None;
        m_jogSimulationTimer->stop();
    }
    
    // 목표 위치 이동 중일 때는 엔진의 위치 업데이트를 무시 (시뮬레이션으로만 제어)
    if (axisNumber == m_selectedAxis && m_isMovingToTarget) {
        // 위치는 시뮬레이션으로만 업데이트하고, 토크 등 다른 정보는 업데이트
        MotorState &currentState = m_motorStates[axisNumber];
        currentState.currentTorque = state.currentTorque;
        currentState.enabled = state.enabled;
        currentState.controlMode = state.controlMode;
        // currentPosition은 시뮬레이션에서만 업데이트
        return;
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
    m_axisTable->horizontalHeader()->setStretchLastSection(false);
    m_axisTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_axisTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_axisTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_axisTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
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
    stateInnerLayout->setSpacing(8);

    // 현재 위치와 현재 토크를 한 줄에 나란히 배치
    auto *statusRow = new QHBoxLayout();
    statusRow->setSpacing(16);
    
    auto *posLabel = new QLabel("현재 위치:", this);
    posLabel->setStyleSheet(labelStyle);
    m_currentPosLabel = new QLabel("--", this);
    m_currentPosLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #4CAF50; padding: 0 8px;");
    m_currentPosLabel->setFixedWidth(150);
    m_currentPosLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    
    auto *torqueLabel = new QLabel("현재 토크:", this);
    torqueLabel->setStyleSheet(labelStyle);
    m_currentTorqueLabel = new QLabel("--", this);
    m_currentTorqueLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #42A5F5; padding: 0 8px;");
    m_currentTorqueLabel->setFixedWidth(130);
    m_currentTorqueLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    
    // 센서 표시 (작은 크기)
    auto *sensorLabel = new QLabel("센서:", this);
    sensorLabel->setStyleSheet(labelStyle);
    m_sensorWidget = new SensorWidget(this);
    m_sensorWidget->setFixedSize(14, 14);  // 글씨 크기(11px)와 비슷하게 조정
    m_sensorLabel = new QLabel("--", this);
    m_sensorLabel->setStyleSheet("color: #999; font-size: 11px; padding-left: 4px;");
    
    statusRow->addWidget(posLabel);
    statusRow->addWidget(m_currentPosLabel);
    statusRow->addSpacing(20);
    statusRow->addWidget(torqueLabel);
    statusRow->addWidget(m_currentTorqueLabel);
    statusRow->addSpacing(20);
    statusRow->addWidget(sensorLabel);
    statusRow->addWidget(m_sensorWidget);
    statusRow->addWidget(m_sensorLabel);
    statusRow->addStretch();

    stateInnerLayout->addLayout(statusRow);

    // 범위 게이지
    auto *barRow = new QHBoxLayout();
    auto *barLabel = new QLabel("범위:", this);
    barLabel->setStyleSheet(labelStyle);
    barLabel->setFixedWidth(40);
    m_rangeGauge = new RangeGaugeWidget(this);
    m_rangeGauge->setFixedHeight(20);
    barRow->addWidget(barLabel);
    barRow->addWidget(m_rangeGauge, 1);
    stateInnerLayout->addLayout(barRow);
    
    // 범위 게이지 드래그 시 스핀박스 업데이트
    connect(m_rangeGauge, &RangeGaugeWidget::limitMinChanged, this, [this](double value) {
        if (m_limitMinSpin) {
            m_limitMinSpin->setValue(value);
        }
    });
    connect(m_rangeGauge, &RangeGaugeWidget::limitMaxChanged, this, [this](double value) {
        if (m_limitMaxSpin) {
            m_limitMaxSpin->setValue(value);
        }
    });

    m_rangeWarningLabel = new QLabel("", this);
    m_rangeWarningLabel->setStyleSheet("color: #FF9800; font-weight: bold; font-size: 12px; padding-left: 44px;");
    m_rangeWarningLabel->setFixedHeight(18);
    stateInnerLayout->addWidget(m_rangeWarningLabel);
    stateInnerLayout->addSpacing(-9);  // 범위 게이지바와 토크 그래프 사이 간격을 1/2로 줄임

    // 토크 실시간 그래프
    auto *torqueGraphLabel = new QLabel("토크 그래프", this);
    torqueGraphLabel->setStyleSheet("color: #999; font-size: 11px; padding-left: 2px;");
    stateInnerLayout->addWidget(torqueGraphLabel);
    stateInnerLayout->addSpacing(-20);  // 라벨과 그래프 사이 간격 줄여서 위로 올리기

    m_torqueGraph = new TorqueGraphWidget(this);
    m_torqueGraph->setFixedHeight(120);
    stateInnerLayout->addWidget(m_torqueGraph);

    rightLayout->addWidget(stateGroup);

    // === 조그운전 그룹 ===
    auto *jogGroup = new QGroupBox("🕹 조그운전", this);
    jogGroup->setStyleSheet(groupStyle);
    auto *jogLayout = new QVBoxLayout(jogGroup);
    jogLayout->setSpacing(8);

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
        "  padding: 6px 12px; border-radius: 4px; font-size: 11px; border: none; }"
        "QPushButton:hover { background: #1565C0; }"
        "QPushButton:pressed { background: #0D47A1; }"
    );
    m_jogCCWBtn->setMinimumHeight(32);

    m_jogStopBtn = new QPushButton("■ 정지", this);
    m_jogStopBtn->setStyleSheet(
        "QPushButton { background: #616161; color: white; font-weight: bold; "
        "  padding: 6px 12px; border-radius: 4px; font-size: 11px; border: none; }"
        "QPushButton:hover { background: #424242; }"
    );
    m_jogStopBtn->setMinimumHeight(32);

    m_jogCWBtn = new QPushButton("CW ▶", this);
    m_jogCWBtn->setStyleSheet(
        "QPushButton { background: #1976D2; color: white; font-weight: bold; "
        "  padding: 6px 12px; border-radius: 4px; font-size: 11px; border: none; }"
        "QPushButton:hover { background: #1565C0; }"
        "QPushButton:pressed { background: #0D47A1; }"
    );
    m_jogCWBtn->setMinimumHeight(32);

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
        spin->setButtonSymbols(QAbstractSpinBox::NoButtons);  // +, - 버튼 제거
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

    // Row 0: zero setting / 초기 위치
    m_zeroSetBtn = new QPushButton("zero setting", this);
    m_zeroSetBtn->setStyleSheet(
        "QPushButton { background: #7B1FA2; color: white; font-weight: bold; "
        "  padding: 8px 16px; border-radius: 4px; font-size: 12px; border: none; }"
        "QPushButton:hover { background: #9C27B0; }"
    );
    m_zeroSetBtn->setMinimumHeight(35);
    rangeGrid->addWidget(makeLabel("zero setting:"), row, 0);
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
    
    // 스핀박스 값 변경 시 게이지 업데이트
    connect(m_limitMinSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double value) {
        if (m_rangeGauge) {
            m_rangeGauge->setLimitMin(value);
        }
    });
    connect(m_limitMaxSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double value) {
        if (m_rangeGauge) {
            m_rangeGauge->setLimitMax(value);
        }
    });

    rightLayout->addWidget(rangeGroup);

    // === 액션 버튼 ===
    auto *actionLayout = new QHBoxLayout();
    actionLayout->setSpacing(10);

    // 왕복테스트 버튼 (적용 버튼 왼쪽에 배치)
    m_roundTripBtn = new QPushButton("⇄ 왕복테스트 시작", this);
    m_roundTripBtn->setStyleSheet(
        "QPushButton { background: #FF6F00; color: white; font-weight: bold; "
        "  padding: 10px 20px; border-radius: 6px; font-size: 13px; border: none; }"
        "QPushButton:hover { background: #FF8F00; }"
        "QPushButton:checked { background: #D32F2F; }"
        "QPushButton:checked:hover { background: #E53935; }"
    );
    m_roundTripBtn->setMinimumHeight(40);
    m_roundTripBtn->setCheckable(true);
    connect(m_roundTripBtn, &QPushButton::clicked, this, &RangeLimitPage::onRoundTripToggle);

    m_applyBtn = new QPushButton("✓ 적용", this);
    m_applyBtn->setStyleSheet(
        "QPushButton { background: #1565C0; color: white; font-weight: bold; "
        "  padding: 10px 20px; border-radius: 6px; font-size: 13px; border: none; }"
        "QPushButton:hover { background: #1976D2; }"
    );
    m_applyBtn->setMinimumHeight(40);
    connect(m_applyBtn, &QPushButton::clicked, this, &RangeLimitPage::onApplyRange);

    actionLayout->addStretch();
    actionLayout->addWidget(m_roundTripBtn);
    actionLayout->addWidget(m_applyBtn);
    rightLayout->addLayout(actionLayout);

    rightLayout->addStretch();

    // =====================================================
    //  메인 레이아웃 조립
    // =====================================================
    leftPanel->setMinimumWidth(280);  // 축 목록 최소 너비
    leftPanel->setMaximumWidth(350);  // 축 목록 최대 너비
    mainLayout->addWidget(leftPanel);
    mainLayout->addWidget(rightPanel, 1);  // 설정 영역 나머지 공간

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

    // 축 변경 시 토크 그래프 초기화 및 경고 플래그 리셋
    m_torqueGraph->clear();
    m_mockTorquePhase = 0.0;
    m_limitWarningAcknowledged = false;
    m_torqueWarningAcknowledged = false;
    m_isLimitExceeded = false;
    m_isTorqueExceeded = false;
    
    // 센서 상태 초기화
    updateSensorState(m_selectedAxis);
    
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
    m_currentPosLabel->setText(QString::number(state.currentPosition, 'f', 2) + " deg");
    m_currentTorqueLabel->setText(QString::number(state.currentTorque, 'f', 3) + " Nm");

    // 레인지 게이지 업데이트
    double min = m_limitMinSpin->value();
    double max = m_limitMaxSpin->value();
    double initialPos = m_initialPosSpin->value();
    
    m_rangeGauge->setRange(min, max);
    m_rangeGauge->setCurrentPosition(state.currentPosition);
    m_rangeGauge->setInitialPosition(initialPos);
    m_rangeGauge->setLimitMin(min);
    m_rangeGauge->setLimitMax(max);

    // 센서 상태 업데이트
    updateSensorState(axisNumber);

    // 리미트 및 토크 체크
    checkLimitAndTorque(axisNumber);
}

void RangeLimitPage::onZeroSet()
{
    if (!m_engine || m_selectedAxis < 0) return;
    
    // 엔진에 zero setting 명령 전송 (현재 위치를 0으로 설정)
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
    
    // 조그 속도로 가감속 이동
    startMoveToTarget(targetPos);
}

void RangeLimitPage::onMoveToLimitMin()
{
    if (!m_engine || m_selectedAxis < 0) return;
    double targetPos = m_limitMinSpin->value();
    
    // 조그 속도로 가감속 이동
    startMoveToTarget(targetPos);
}

void RangeLimitPage::onMoveToLimitMax()
{
    if (!m_engine || m_selectedAxis < 0) return;
    double targetPos = m_limitMaxSpin->value();
    
    // 조그 속도로 가감속 이동
    startMoveToTarget(targetPos);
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

            // 엔진 연결 시 자동 전송
            if (m_engine) {
                m_engine->setRange(m_selectedAxis, m_limitMinSpin->value(), m_limitMaxSpin->value());
            }
            break;
        }
    }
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
    emit motorStateChanged(m_selectedAxis, state);
    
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
    emit motorStateChanged(m_selectedAxis, state);
    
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
        m_motorStates[m_selectedAxis].isMoving = false;
        updatePositionDisplay(m_selectedAxis);
        emit motorStateChanged(m_selectedAxis, m_motorStates[m_selectedAxis]);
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
            m_motorStates[m_selectedAxis].isMoving = false;
            updatePositionDisplay(m_selectedAxis);
            emit motorStateChanged(m_selectedAxis, m_motorStates[m_selectedAxis]);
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
            m_motorStates[m_selectedAxis].isMoving = false;
            updatePositionDisplay(m_selectedAxis);
            emit motorStateChanged(m_selectedAxis, m_motorStates[m_selectedAxis]);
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
    
    // 리미트 및 토크 체크 (경고 확인되지 않은 경우에만 정지)
    if (!m_limitWarningAcknowledged || !m_torqueWarningAcknowledged) {
        checkLimitAndTorque(m_selectedAxis);
        
        // 경고가 발생했고 확인되지 않았으면 정지
        if ((m_isLimitExceeded && !m_limitWarningAcknowledged) || 
            (m_isTorqueExceeded && !m_torqueWarningAcknowledged)) {
            // 위치를 리미트 내로 제한
            double minLimit = m_limitMinSpin->value();
            double maxLimit = m_limitMaxSpin->value();
            if (maxLimit > minLimit) {
                state.currentPosition = qBound(minLimit, state.currentPosition, maxLimit);
            }
            state.currentVelocity = 0.0;
            state.isMoving = false;
            m_currentJogDirection = JogDirection::None;
            m_jogSimulationTimer->stop();
            m_lastJogUpdateTime = currentTime;
            updatePositionDisplay(m_selectedAxis);
            return;
        }
    }
    
    // 기존 리미트 체크 (경고 확인 전에만 리미트 체크 수행)
    // 경고 확인 후에는 리미트를 넘어서도 계속 동작 가능
    if (!m_limitWarningAcknowledged) {
        double minLimit = m_limitMinSpin->value();
        double maxLimit = m_limitMaxSpin->value();
        
        if (maxLimit > minLimit) {
            if (state.currentPosition < minLimit && m_currentJogDirection == JogDirection::CCW) {
                // 하한 리미트 값까지는 허용하므로 < minLimit일 때만 정지
                state.currentPosition = minLimit;
                state.currentVelocity = 0.0;
                state.isMoving = false;
                m_currentJogDirection = JogDirection::None;
                m_jogSimulationTimer->stop();
            } else if (state.currentPosition > maxLimit && m_currentJogDirection == JogDirection::CW) {
                // 상한 리미트 값까지는 허용하므로 > maxLimit일 때만 정지
                state.currentPosition = maxLimit;
                state.currentVelocity = 0.0;
                state.isMoving = false;
                m_currentJogDirection = JogDirection::None;
                m_jogSimulationTimer->stop();
            }
        }
    }
    
    m_lastJogUpdateTime = currentTime;
    updatePositionDisplay(m_selectedAxis);
    emit motorStateChanged(m_selectedAxis, state);
    
    // 센서 상태 업데이트
    updateSensorState(m_selectedAxis);
}

void RangeLimitPage::onMockTorqueTimer()
{
    // Mock 토크 데이터 생성: 기본 사인파 + 노이즈 + 조그 시 추가 토크
    m_mockTorquePhase += 0.05;

    // 전체 축에 대해 토크 값 생성 및 업데이트
    for (auto it = m_motorStates.begin(); it != m_motorStates.end(); ++it) {
        int axisNum = it.key();
        MotorState &state = it.value();

        // 축별로 다른 위상 오프셋을 주어 각 축마다 다른 토크 패턴 생성
        double phaseOffset = axisNum * 1.7;

        // 기본 사인파 (느린 진동)
        double baseTorque = 0.8 * qSin((m_mockTorquePhase + phaseOffset) * 0.7);

        // 고주파 노이즈
        double noise = 0.15 * qSin((m_mockTorquePhase + phaseOffset) * 5.3)
                     + 0.08 * qSin((m_mockTorquePhase + phaseOffset) * 13.7);

        // 랜덤 스파이크 (가끔)
        double spike = 0.0;
        int rnd = static_cast<int>((m_mockTorquePhase + phaseOffset) * 1000) % 100;
        if (rnd < 3) {
            spike = (rnd % 2 == 0 ? 1.0 : -1.0) * 0.5;
        }

        // 조그 운전 시 부하 토크 추가 (현재 선택된 축에만 적용)
        double jogTorque = 0.0;
        if (axisNum == m_selectedAxis) {
            if (m_currentJogDirection == JogDirection::CW) {
                jogTorque = 1.5 + 0.3 * qSin(m_mockTorquePhase * 3.0);
            } else if (m_currentJogDirection == JogDirection::CCW) {
                jogTorque = -1.5 - 0.3 * qSin(m_mockTorquePhase * 3.0);
            }
        }

        double totalTorque = baseTorque + noise + spike + jogTorque;

        // 축의 motorState에 토크값 반영
        state.currentTorque = totalTorque;
        emit motorStateChanged(axisNum, state);
    }

    // 선택된 축의 토크 그래프 및 라벨 업데이트
    if (m_selectedAxis >= 0 && m_motorStates.contains(m_selectedAxis)) {
        double selectedTorque = m_motorStates[m_selectedAxis].currentTorque;
        m_torqueGraph->addTorqueValue(selectedTorque);
        m_currentTorqueLabel->setText(QString::number(selectedTorque, 'f', 3) + " Nm");
        
        // 토크 체크
        checkLimitAndTorque(m_selectedAxis);
    }
}

void RangeLimitPage::checkLimitAndTorque(int axisNumber)
{
    if (!m_motorStates.contains(axisNumber)) return;
    
    const auto &state = m_motorStates[axisNumber];
    double minLimit = m_limitMinSpin->value();
    double maxLimit = m_limitMaxSpin->value();
    
    bool wasLimitExceeded = m_isLimitExceeded;
    bool wasTorqueExceeded = m_isTorqueExceeded;
    
    // 리미트 체크
    // 하한/상한 리미트 값까지는 허용, 0.5도 이상 넘어갈 때만 경고
    m_isLimitExceeded = false;
    if (maxLimit > minLimit) {
        if (state.currentPosition < minLimit - 0.5 || state.currentPosition > maxLimit + 0.5) {
            m_isLimitExceeded = true;
        }
    }
    
    // 토크 기준 체크 (AxisConfig에서 허용 토크 퍼센트와 최대 토크 가져오기)
    m_isTorqueExceeded = false;
    double allowedTorquePercent = 100.0;
    double maxTorque = 5.0;  // 기본값
    if (m_model) {
        for (int i = 0; i < m_model->count(); ++i) {
            const auto &axis = m_model->getAxis(i);
            if (axis.axisNumber == axisNumber) {
                allowedTorquePercent = axis.allowedTorquePercent;
                maxTorque = axis.maxTorque;  // 모터 최대 토크 값 사용
                break;
            }
        }
    }
    
    // 토크 기준값 계산 (모터 최대 토크 * 허용 토크 퍼센트)
    // 예: maxTorque = 10.0 Nm, allowedTorquePercent = 50% → 허용 토크 = 5.0 Nm
    double maxTorqueLimit = maxTorque * (allowedTorquePercent / 100.0);
    double absTorque = qAbs(state.currentTorque);
    if (absTorque > maxTorqueLimit) {
        m_isTorqueExceeded = true;
    }
    
    // 경고 메시지 업데이트 및 정지
    QString warningText = "";
    // 리미트 초과가 처음 감지되었을 때만 팝업 표시 (!wasLimitExceeded 조건 추가)
    if (!wasLimitExceeded && m_isLimitExceeded && !m_limitWarningAcknowledged) {
        if (state.currentPosition < minLimit - 0.5) {
            warningText = QString("경고: 하한 리미트를 0.5도 이상 초과했습니다! (현재: %1도, 하한: %2도) 동작이 정지되었습니다.")
                          .arg(state.currentPosition, 0, 'f', 2)
                          .arg(minLimit, 0, 'f', 2);
        } else if (state.currentPosition > maxLimit + 0.5) {
            warningText = QString("경고: 상한 리미트를 0.5도 이상 초과했습니다! (현재: %1도, 상한: %2도) 동작이 정지되었습니다.")
                          .arg(state.currentPosition, 0, 'f', 2)
                          .arg(maxLimit, 0, 'f', 2);
        }
        stopAllMotion(axisNumber);
        
        // 경고 다이얼로그 표시
        QMessageBox msgBox(this);
        msgBox.setWindowTitle("리미트 초과 경고");
        msgBox.setText(warningText);
        msgBox.setInformativeText("경고를 확인하시면 다시 동작할 수 있습니다.");
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setStandardButtons(QMessageBox::Ok);
        msgBox.setStyleSheet(
            "QMessageBox { background: #2b2b2b; color: #eee; }"
            "QMessageBox QLabel { background: transparent; color: #eee; }"
            "QMessageBox QPushButton { background: #1565C0; color: white; padding: 8px 20px; border-radius: 4px; }"
            "QMessageBox QPushButton:hover { background: #1976D2; }"
        );
        msgBox.exec();
        m_limitWarningAcknowledged = true;
        
    } else if (!wasTorqueExceeded && m_isTorqueExceeded && !m_torqueWarningAcknowledged) {
        warningText = QString("경고: 토크 기준 초과! (%1%% 초과, 현재: %2 Nm) 동작이 정지되었습니다.")
                      .arg(allowedTorquePercent, 0, 'f', 1)
                      .arg(absTorque, 0, 'f', 3);
        stopAllMotion(axisNumber);
        
        // 경고 다이얼로그 표시
        QMessageBox msgBox(this);
        msgBox.setWindowTitle("토크 초과 경고");
        msgBox.setText(warningText);
        msgBox.setInformativeText("경고를 확인하시면 다시 동작할 수 있습니다.");
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setStandardButtons(QMessageBox::Ok);
        msgBox.setStyleSheet(
            "QMessageBox { background: #2b2b2b; color: #eee; }"
            "QMessageBox QLabel { background: transparent; color: #eee; }"
            "QMessageBox QPushButton { background: #1565C0; color: white; padding: 8px 20px; border-radius: 4px; }"
            "QMessageBox QPushButton:hover { background: #1976D2; }"
        );
        msgBox.exec();
        m_torqueWarningAcknowledged = true;
        
    } else if (wasLimitExceeded && !m_isLimitExceeded) {
        // 리미트 범위로 돌아옴 - 경고 플래그 리셋
        m_limitWarningAcknowledged = false;
        warningText = "";
    } else if (wasTorqueExceeded && !m_isTorqueExceeded) {
        // 토크 범위로 돌아옴 - 경고 플래그 리셋
        m_torqueWarningAcknowledged = false;
        warningText = "";
    } else if (m_isLimitExceeded && m_limitWarningAcknowledged) {
        // 경고 확인 후에도 리미트 초과 상태 유지
        if (state.currentPosition < minLimit - 0.5) {
            warningText = QString("하한 리미트 0.5도 이상 초과 (경고 확인됨, 현재: %1도)")
                          .arg(state.currentPosition, 0, 'f', 2);
        } else if (state.currentPosition > maxLimit + 0.5) {
            warningText = QString("상한 리미트 0.5도 이상 초과 (경고 확인됨, 현재: %1도)")
                          .arg(state.currentPosition, 0, 'f', 2);
        }
    } else if (m_isTorqueExceeded && m_torqueWarningAcknowledged) {
        // 경고 확인 후에도 토크 초과 상태 유지
        warningText = QString("토크 초과 (경고 확인됨, %1 Nm)")
                      .arg(absTorque, 0, 'f', 3);
    }
    
    m_rangeWarningLabel->setText(warningText);
    if (!warningText.isEmpty()) {
        if (m_isLimitExceeded || m_isTorqueExceeded) {
            m_rangeWarningLabel->setStyleSheet("color: #FF4444; font-weight: bold; font-size: 12px; padding-left: 44px;");
        } else {
            m_rangeWarningLabel->setStyleSheet("color: #FF9800; font-weight: bold; font-size: 12px; padding-left: 44px;");
        }
    } else {
        m_rangeWarningLabel->setStyleSheet("color: #FF9800; font-weight: bold; font-size: 12px; padding-left: 44px;");
    }
}

void RangeLimitPage::stopAllMotion(int axisNumber)
{
    if (!m_engine || axisNumber < 0) return;
    
    // 엔진에 정지 명령 전송
    m_engine->jogStop(axisNumber);
    m_engine->stop(axisNumber);
    
    // 시뮬레이션 정지
    if (m_selectedAxis == axisNumber) {
        m_currentJogDirection = JogDirection::None;
        m_jogSimulationTimer->stop();
        
        if (m_motorStates.contains(axisNumber)) {
            m_motorStates[axisNumber].currentVelocity = 0.0;
            m_motorStates[axisNumber].isMoving = false;
        }
    }
    
    // 목표 위치 이동 정지
    if (m_isMovingToTarget && m_selectedAxis == axisNumber) {
        stopMoveToTarget();
    }
    
    // 왕복테스트 정지
    if (m_isRoundTripRunning && m_selectedAxis == axisNumber) {
        m_isRoundTripRunning = false;
        m_roundTripTimer->stop();
        m_roundTripBtn->setText("⇄ 왕복테스트 시작");
        m_roundTripBtn->setChecked(false);
        m_roundTripBtn->setStyleSheet(
            "QPushButton { background: #FF6F00; color: white; font-weight: bold; "
            "  padding: 10px 20px; border-radius: 6px; font-size: 13px; border: none; }"
            "QPushButton:hover { background: #FF8F00; }"
        );
    }
}

void RangeLimitPage::startMoveToTarget(double targetPos)
{
    if (!m_engine || m_selectedAxis < 0) return;
    
    // 기존 목표 이동 중이면 정지
    if (m_isMovingToTarget) {
        stopMoveToTarget();
    }
    
    // 기존 조그 이동 정지
    if (m_currentJogDirection != JogDirection::None) {
        m_engine->jogStop(m_selectedAxis);
        m_currentJogDirection = JogDirection::None;
        m_jogSimulationTimer->stop();
    }
    
    // 모터 상태 초기화
    if (!m_motorStates.contains(m_selectedAxis)) {
        MotorState state;
        state.axisNumber = m_selectedAxis;
        state.currentPosition = 0.0;
        state.currentVelocity = 0.0;
        m_motorStates[m_selectedAxis] = state;
    }
    
    double startPos = m_motorStates[m_selectedAxis].currentPosition;
    m_startPosition = startPos;
    m_targetPosition = targetPos;
    m_totalDistance = qAbs(m_targetPosition - m_startPosition);
    
    // 거리가 너무 작으면 즉시 도달
    if (m_totalDistance < 0.01) {
        m_motorStates[m_selectedAxis].currentPosition = m_targetPosition;
        m_motorStates[m_selectedAxis].currentVelocity = 0.0;
        m_motorStates[m_selectedAxis].isMoving = false;
        updatePositionDisplay(m_selectedAxis);
        emit motorStateChanged(m_selectedAxis, m_motorStates[m_selectedAxis]);
        return;
    }
    
    // 조그 속도 가져오기
    m_maxVelocity = m_jogVelocitySpin->value(); // deg/s
    
    // 가속도/감속도 설정 (조그 속도의 3배 → 빠른 가감속)
    m_acceleration = m_maxVelocity * 3.0;  // deg/s²
    m_deceleration = m_maxVelocity * 3.0;  // deg/s²
    
    // 초기 상태 설정
    m_currentVelocity = 0.0;
    qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
    m_moveStartTime = currentTime;
    m_lastMoveUpdateTime = currentTime;
    m_isMovingToTarget = true;
    
    // 타이머 시작 (시뮬레이션으로만 위치 추적)
    m_moveToTargetTimer->start();
    
    // 모터 상태 업데이트
    m_motorStates[m_selectedAxis].isMoving = true;
    updatePositionDisplay(m_selectedAxis);
    emit motorStateChanged(m_selectedAxis, m_motorStates[m_selectedAxis]);
}

void RangeLimitPage::stopMoveToTarget()
{
    if (!m_isMovingToTarget) return;
    
    m_isMovingToTarget = false;
    m_currentVelocity = 0.0;
    m_moveToTargetTimer->stop();
    
    if (m_selectedAxis >= 0 && m_motorStates.contains(m_selectedAxis)) {
        MotorState &state = m_motorStates[m_selectedAxis];
        state.currentVelocity = 0.0;
        state.isMoving = false;
        updatePositionDisplay(m_selectedAxis);
        emit motorStateChanged(m_selectedAxis, state);
    }
}

void RangeLimitPage::onMoveToTargetTimer()
{
    if (!m_isMovingToTarget || m_selectedAxis < 0) {
        m_moveToTargetTimer->stop();
        return;
    }
    
    if (!m_motorStates.contains(m_selectedAxis)) {
        stopMoveToTarget();
        return;
    }
    
    MotorState &state = m_motorStates[m_selectedAxis];
    qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
    qint64 deltaTime = currentTime - m_lastMoveUpdateTime;
    
    // deltaTime이 0 이하이거나 너무 크면 재설정
    if (deltaTime <= 0 || deltaTime > 1000) {
        m_lastMoveUpdateTime = currentTime;
        return;
    }
    
    double dt = deltaTime / 1000.0; // 초 단위
    
    // 이동 방향 결정
    double direction = (m_targetPosition > m_startPosition) ? 1.0 : -1.0;
    
    // 현재 위치와 남은 거리
    double currentPos = state.currentPosition;
    double remainingDistance = qAbs(m_targetPosition - currentPos);
    
    // 목표 위치에 도달했는지 확인
    if (remainingDistance < 0.05) {
        state.currentPosition = m_targetPosition;
        state.currentVelocity = 0.0;
        state.isMoving = false;
        m_isMovingToTarget = false;
        m_moveToTargetTimer->stop();
        updatePositionDisplay(m_selectedAxis);
        emit motorStateChanged(m_selectedAxis, state);
        return;
    }
    
    // 현재 속도에서 정지까지 필요한 감속 거리: v²/(2a)
    double decelDistNeeded = (m_currentVelocity * m_currentVelocity) / (2.0 * m_deceleration);
    
    // 속도 프로파일 계산 (시간 기반 가감속)
    if (remainingDistance <= decelDistNeeded + 0.1) {
        // 감속 구간: 속도 감소
        m_currentVelocity -= m_deceleration * dt;
        if (m_currentVelocity < 0.5) m_currentVelocity = 0.5; // 최소 속도 보장 (정지하지 않도록)
    } else if (m_currentVelocity < m_maxVelocity) {
        // 가속 구간: 속도 증가
        m_currentVelocity += m_acceleration * dt;
        if (m_currentVelocity > m_maxVelocity) m_currentVelocity = m_maxVelocity;
    } else {
        // 등속 구간
        m_currentVelocity = m_maxVelocity;
    }
    
    // 위치 업데이트
    double deltaPosition = m_currentVelocity * dt * direction;
    state.currentPosition += deltaPosition;
    state.currentVelocity = m_currentVelocity * direction;
    
    // 목표 위치를 넘지 않도록 제한
    if (direction > 0 && state.currentPosition >= m_targetPosition) {
        state.currentPosition = m_targetPosition;
        state.currentVelocity = 0.0;
        state.isMoving = false;
        m_isMovingToTarget = false;
        m_moveToTargetTimer->stop();
        updatePositionDisplay(m_selectedAxis);
        emit motorStateChanged(m_selectedAxis, state);
        return;
    } else if (direction < 0 && state.currentPosition <= m_targetPosition) {
        state.currentPosition = m_targetPosition;
        state.currentVelocity = 0.0;
        state.isMoving = false;
        m_isMovingToTarget = false;
        m_moveToTargetTimer->stop();
        updatePositionDisplay(m_selectedAxis);
        emit motorStateChanged(m_selectedAxis, state);
        return;
    }
    
    // 리미트 및 토크 체크
    checkLimitAndTorque(m_selectedAxis);
    
    // 경고가 발생했고 확인되지 않았으면 정지
    if ((m_isLimitExceeded && !m_limitWarningAcknowledged) || 
        (m_isTorqueExceeded && !m_torqueWarningAcknowledged)) {
        stopMoveToTarget();
        return;
    }
    
    // 마지막 업데이트 시간 갱신
    m_lastMoveUpdateTime = currentTime;
    
    // UI 업데이트
    state.isMoving = true;
    updatePositionDisplay(m_selectedAxis);
    emit motorStateChanged(m_selectedAxis, state);
    
    // 센서 상태 업데이트
    updateSensorState(m_selectedAxis);
}

// =====================================================
//  왕복테스트 기능
// =====================================================
void RangeLimitPage::onRoundTripToggle()
{
    if (m_isRoundTripRunning) {
        // === 왕복테스트 종료 ===
        m_isRoundTripRunning = false;
        m_roundTripTimer->stop();

        // 현재 진행 중인 이동도 정지
        if (m_isMovingToTarget) {
            stopMoveToTarget();
        }
        if (m_currentJogDirection != JogDirection::None) {
            onJogStop();
        }

        // 버튼 텍스트/스타일 복원
        m_roundTripBtn->setText("⇄ 왕복테스트 시작");
        m_roundTripBtn->setChecked(false);
        m_roundTripBtn->setStyleSheet(
            "QPushButton { background: #FF6F00; color: white; font-weight: bold; "
            "  padding: 10px 20px; border-radius: 6px; font-size: 13px; border: none; }"
            "QPushButton:hover { background: #FF8F00; }"
        );
    } else {
        // === 왕복테스트 시작 ===
        if (m_selectedAxis < 0) return;

        double limitMin = m_limitMinSpin->value();
        double limitMax = m_limitMaxSpin->value();

        // MIN == MAX이면 의미 없음
        if (qAbs(limitMax - limitMin) < 0.01) return;

        m_isRoundTripRunning = true;

        // 버튼 텍스트/스타일 변경
        m_roundTripBtn->setText("■ 왕복테스트 종료");
        m_roundTripBtn->setChecked(true);
        m_roundTripBtn->setStyleSheet(
            "QPushButton { background: #D32F2F; color: white; font-weight: bold; "
            "  padding: 10px 20px; border-radius: 6px; font-size: 13px; border: none; }"
            "QPushButton:hover { background: #E53935; }"
        );

        // 현재 위치에서 MIN 방향으로 먼저 이동
        m_roundTripPhase = RoundTripPhase::ToMin;
        startRoundTripLeg();

        // 모니터링 타이머 시작 (목표 도달 감지용)
        m_roundTripTimer->start();
    }
}

void RangeLimitPage::startRoundTripLeg()
{
    if (!m_isRoundTripRunning || m_selectedAxis < 0) return;

    double target = 0.0;
    if (m_roundTripPhase == RoundTripPhase::ToMin) {
        target = m_limitMinSpin->value();
    } else {
        target = m_limitMaxSpin->value();
    }

    // startMoveToTarget 내부에서 조그속도를 사용하여 가감속 이동
    startMoveToTarget(target);
}

void RangeLimitPage::onRoundTripTimer()
{
    if (!m_isRoundTripRunning) {
        m_roundTripTimer->stop();
        return;
    }

    // 목표 위치 이동이 완료되었는지 확인
    if (!m_isMovingToTarget) {
        // 방향 전환
        if (m_roundTripPhase == RoundTripPhase::ToMin) {
            m_roundTripPhase = RoundTripPhase::ToMax;
        } else {
            m_roundTripPhase = RoundTripPhase::ToMin;
        }

        // 다음 구간 이동 시작
        startRoundTripLeg();
    }
}

void RangeLimitPage::updateSensorState(int axisNumber)
{
    if (!m_model || axisNumber < 0 || !m_sensorWidget) return;

    // 해당 축의 센서 설정 확인
    bool sensorEnabled = false;
    SensorDirection sensorDirection = SensorDirection::CW;
    
    for (int i = 0; i < m_model->count(); ++i) {
        const auto &axis = m_model->getAxis(i);
        if (axis.axisNumber == axisNumber) {
            sensorEnabled = axis.sensorEnabled;
            sensorDirection = axis.sensorDirection;
            break;
        }
    }

    // 센서 위젯 활성화 상태 업데이트
    m_sensorWidget->setSensorEnabled(sensorEnabled);

    if (!sensorEnabled) {
        m_sensorLabel->setText("비활성화");
        m_sensorLabel->setStyleSheet("color: #999; font-size: 12px; padding-left: 8px;");
        return;
    }

    // 모터 위치 기반 센서 감지 시뮬레이션
    // 센서는 0도 위치에 있다고 가정 (실제로는 설정 가능하게 할 수 있음)
    double sensorPosition = 0.0;
    double detectionTolerance = 2.0; // 센서 감지 허용 오차 (도)

    if (!m_motorStates.contains(axisNumber)) {
        m_sensorWidget->setSensorActive(false);
        m_sensorLabel->setText("대기 중");
        m_sensorLabel->setStyleSheet("color: #999; font-size: 12px; padding-left: 8px;");
        return;
    }

    const auto &state = m_motorStates[axisNumber];
    double currentPos = state.currentPosition;
    double distance = qAbs(currentPos - sensorPosition);

    // 센서 감지 여부 확인
    bool isDetected = (distance <= detectionTolerance);

    // 센서 위젯 상태 업데이트
    m_sensorWidget->setSensorActive(isDetected);

    // 라벨 업데이트
    if (isDetected) {
        m_sensorLabel->setText("감지");
        m_sensorLabel->setStyleSheet("color: #F44336; font-size: 11px; font-weight: bold; padding-left: 4px;");
    } else if (sensorEnabled) {
        m_sensorLabel->setText("대기");
        m_sensorLabel->setStyleSheet("color: #999; font-size: 11px; padding-left: 4px;");
    } else {
        m_sensorLabel->setText("--");
        m_sensorLabel->setStyleSheet("color: #999; font-size: 11px; padding-left: 4px;");
    }
}
