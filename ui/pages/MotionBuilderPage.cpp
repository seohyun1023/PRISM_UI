#include "MotionBuilderPage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QPainter>
#include <QMouseEvent>
#include <QMessageBox>
#include <QLineEdit>
#include <QFileDialog>
#include <QFile>
#include <QJsonDocument>
#include <QUuid>
#include <algorithm>

// --- TimelineWidget ---
TimelineWidget::TimelineWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(200);
    setStyleSheet("background: #1a1a1a; border: 1px solid #444;");
}

void TimelineWidget::setPoints(const QVector<EditingPoint> &points)
{
    m_points = points;
    update();
}

void TimelineWidget::setDuration(double duration)
{
    m_duration = qMax(duration, 1.0);
    update();
}

void TimelineWidget::setCurrentTime(double time)
{
    m_currentTime = time;
    update();
}

void TimelineWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    int w = width();
    int h = height();
    int margin = 30;
    int graphHeight = (h - 2 * margin) / 2;  // 위치와 토크 각각 절반 높이

    // 배경
    painter.fillRect(rect(), QColor(26, 26, 26));

    // 위치 그래프 영역 배경
    painter.fillRect(margin, margin, w - 2 * margin, graphHeight, QColor(30, 30, 30));
    
    // 토크 그래프 영역 배경
    painter.fillRect(margin, margin + graphHeight, w - 2 * margin, graphHeight, QColor(30, 30, 30));

    // 그리드
    painter.setPen(QColor(60, 60, 60));
    for (int i = 0; i <= 10; ++i) {
        int x = margin + (w - 2 * margin) * i / 10;
        painter.drawLine(x, margin, x, h - margin);
        painter.setPen(QColor(120, 120, 120));
        painter.drawText(x - 15, h - 5, QString::number(m_duration * i / 10, 'f', 1));
        painter.setPen(QColor(60, 60, 60));
    }

    // 위치/토크 구분선
    painter.setPen(QPen(QColor(80, 80, 80), 2));
    painter.drawLine(margin, margin + graphHeight, w - margin, margin + graphHeight);

    if (m_points.isEmpty()) return;

    // 위치 범위 계산
    double minPos = m_points.first().position;
    double maxPos = m_points.first().position;
    for (const auto &pt : m_points) {
        minPos = qMin(minPos, pt.position);
        maxPos = qMax(maxPos, pt.position);
    }
    if (qFuzzyCompare(minPos, maxPos)) {
        minPos -= 1.0;
        maxPos += 1.0;
    }

    // 토크 범위 계산
    double minTorque = m_points.first().torque;
    double maxTorque = m_points.first().torque;
    for (const auto &pt : m_points) {
        minTorque = qMin(minTorque, pt.torque);
        maxTorque = qMax(maxTorque, pt.torque);
    }
    // 토크 범위가 없거나 너무 작으면 기본 범위 설정
    if (qAbs(maxTorque - minTorque) < 0.001) {
        minTorque = -10.0;
        maxTorque = 10.0;
    }

    auto timeToX = [&](double t) -> int { 
        if (m_duration <= 0.001) return margin;
        return static_cast<int>(margin + (w - 2 * margin) * qBound(0.0, t / m_duration, 1.0)); 
    };
    auto posToY = [&](double p) -> int { 
        double range = maxPos - minPos;
        double ratio = range > 0.001 ? ((p - minPos) / range) : 0.5;
        ratio = qBound(0.0, ratio, 1.0);
        return static_cast<int>(margin + graphHeight - graphHeight * ratio); 
    };
    auto torqueToY = [&](double t) -> int { 
        double range = maxTorque - minTorque;
        double ratio = range > 0.001 ? ((t - minTorque) / range) : 0.5;
        ratio = qBound(0.0, ratio, 1.0);
        // 토크 영역: margin + graphHeight (상단) ~ margin + graphHeight + graphHeight (하단)
        // ratio 0 (minTorque) -> 하단, ratio 1 (maxTorque) -> 상단
        return static_cast<int>(margin + graphHeight + graphHeight * (1.0 - ratio)); 
    };

    // 위치 선 그리기
    painter.setPen(QPen(QColor(33, 150, 243), 2));
    for (int i = 0; i < m_points.size() - 1; ++i) {
        int x1 = timeToX(m_points[i].absoluteTime);
        int y1 = posToY(m_points[i].position);
        int x2 = timeToX(m_points[i + 1].absoluteTime);
        int y2 = posToY(m_points[i + 1].position);
        painter.drawLine(x1, y1, x2, y2);
    }

    // 토크 0선 그리기 (하단 영역 중앙)
    int torqueAreaTop = margin + graphHeight;
    int torqueAreaBottom = margin + graphHeight + graphHeight;
    int torqueZeroY = torqueToY(0.0);
    painter.setPen(QPen(QColor(100, 100, 100), 1, Qt::DashLine));
    painter.drawLine(margin, torqueZeroY, w - margin, torqueZeroY);

    // 토크 선 그리기 (하단 영역)
    painter.setPen(QPen(QColor(255, 152, 0), 3));
    for (int i = 0; i < m_points.size() - 1; ++i) {
        int x1 = timeToX(m_points[i].absoluteTime);
        int y1 = torqueToY(m_points[i].torque);
        int x2 = timeToX(m_points[i + 1].absoluteTime);
        int y2 = torqueToY(m_points[i + 1].torque);
        painter.drawLine(x1, y1, x2, y2);
    }

    // 위치 포인트 그리기
    for (const auto &pt : m_points) {
        int x = timeToX(pt.absoluteTime);
        int y = posToY(pt.position);
        painter.setBrush(QColor(33, 150, 243));
        painter.setPen(QPen(Qt::white, 1));
        painter.drawEllipse(QPoint(x, y), 5, 5);
    }

    // 토크 포인트 그리기 (하단 영역)
    for (const auto &pt : m_points) {
        int x = timeToX(pt.absoluteTime);
        int y = torqueToY(pt.torque);
        painter.setBrush(QColor(255, 152, 0));
        painter.setPen(QPen(Qt::white, 2));
        painter.drawEllipse(QPoint(x, y), 6, 6);
    }

    // 레이블 표시
    painter.setPen(QColor(200, 200, 200));
    painter.setFont(QFont("Arial", 9));
    painter.drawText(margin + 5, margin + 15, "위치");
    painter.drawText(margin + 5, margin + graphHeight + 15, "토크");

    // 현재 시간 표시
    painter.setPen(QPen(QColor(244, 67, 54), 2, Qt::DashLine));
    int cx = timeToX(m_currentTime);
    painter.drawLine(cx, margin, cx, h - margin);
}

void TimelineWidget::mousePressEvent(QMouseEvent *event)
{
    int margin = 30;
    int w = width();
    double ratio = static_cast<double>(event->pos().x() - margin) / (w - 2 * margin);
    ratio = qBound(0.0, ratio, 1.0);
    emit timeClicked(ratio * m_duration);
}

// --- MotionBuilderPage ---
MotionBuilderPage::MotionBuilderPage(EngineClient *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    setupUi();
}

void MotionBuilderPage::setAxisModel(AxisConfigModel *model)
{
    m_axisModel = model;
    m_axisCombo->clear();
    if (model) {
        for (int i = 0; i < model->count(); ++i) {
            const auto &axis = model->getAxis(i);
            m_axisCombo->addItem(QString("[%1] %2").arg(axis.axisNumber).arg(axis.axisName), axis.axisNumber);
        }
    }
    refreshAxisEnableList();
}

void MotionBuilderPage::setSessionManager(SessionManager *sessionMgr)
{
    m_sessionMgr = sessionMgr;
    refreshSessionList();
}

void MotionBuilderPage::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(8);

    // 상단: 세션/축 선택
    auto *topLayout = new QHBoxLayout();

    auto *sessionLabel = new QLabel("세션:", this);
    sessionLabel->setStyleSheet("color: #ccc;");
    m_sessionCombo = new QComboBox(this);
    m_sessionCombo->setStyleSheet("QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; min-width: 200px; }");
    connect(m_sessionCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { onSessionSelected(); });

    auto *axisLabel = new QLabel("축:", this);
    axisLabel->setStyleSheet("color: #ccc;");
    m_axisCombo = new QComboBox(this);
    m_axisCombo->setStyleSheet("QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; }");
    connect(m_axisCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MotionBuilderPage::onAxisSelected);

    m_speedSpin = new QDoubleSpinBox(this);
    m_speedSpin->setRange(0.1, 10.0);
    m_speedSpin->setValue(1.0);
    m_speedSpin->setSingleStep(0.1);
    m_speedSpin->setPrefix("속도 x");
    m_speedSpin->setStyleSheet("QDoubleSpinBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; }");
    connect(m_speedSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MotionBuilderPage::onSpeedChanged);

    topLayout->addWidget(sessionLabel);
    topLayout->addWidget(m_sessionCombo);
    topLayout->addWidget(axisLabel);
    topLayout->addWidget(m_axisCombo);
    topLayout->addStretch();
    topLayout->addWidget(m_speedSpin);
    mainLayout->addLayout(topLayout);

    // 중간: 타임라인 + 포인트 편집
    auto *midLayout = new QHBoxLayout();

    // 타임라인
    auto *timelinePanel = new QWidget(this);
    auto *timelineLayout = new QVBoxLayout(timelinePanel);
    timelineLayout->setContentsMargins(0, 0, 0, 0);

    m_timeline = new TimelineWidget(this);
    timelineLayout->addWidget(m_timeline);

    auto *sliderLayout = new QHBoxLayout();
    m_timeSlider = new QSlider(Qt::Horizontal, this);
    m_timeSlider->setRange(0, 1000);
    m_timeSlider->setStyleSheet("QSlider::groove:horizontal { background: #333; height: 6px; border-radius: 3px; }"
                                 "QSlider::handle:horizontal { background: #2196F3; width: 14px; margin: -4px 0; border-radius: 7px; }");
    connect(m_timeSlider, &QSlider::valueChanged, this, [this](int val) {
        double time = val / 1000.0 * m_workingMotion.totalDuration;
        m_timeline->setCurrentTime(time);
        m_timeLabel->setText(QString("%1 s").arg(time, 0, 'f', 2));
    });
    m_timeLabel = new QLabel("0.00 s", this);
    m_timeLabel->setStyleSheet("color: #aaa;");
    sliderLayout->addWidget(m_timeSlider);
    sliderLayout->addWidget(m_timeLabel);
    timelineLayout->addLayout(sliderLayout);

    // 포인트 테이블
    auto *pointPanel = new QWidget(this);
    auto *pointLayout = new QVBoxLayout(pointPanel);
    pointLayout->setContentsMargins(0, 0, 0, 0);

    auto *ptLabel = new QLabel("포인트 편집", this);
    ptLabel->setStyleSheet("font-size: 13px; font-weight: bold; color: #eee;");
    pointLayout->addWidget(ptLabel);

    m_pointTable = new QTableWidget(this);
    m_pointTable->setColumnCount(3);
    m_pointTable->setHorizontalHeaderLabels({"시간 (초)", "위치", "토크"});
    m_pointTable->horizontalHeader()->setStretchLastSection(true);
    m_pointTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pointTable->setStyleSheet(
        "QTableWidget { background: #252525; color: #ccc; gridline-color: #333; border: 1px solid #444; }"
        "QHeaderView::section { background: #333; color: #aaa; border: 1px solid #444; padding: 4px; }"
    );
    connect(m_pointTable, &QTableWidget::cellChanged, this, &MotionBuilderPage::onPointEdited);
    pointLayout->addWidget(m_pointTable);

    auto *ptBtnLayout = new QHBoxLayout();
    m_addPointBtn = new QPushButton("+ 추가", this);
    m_addPointBtn->setStyleSheet("QPushButton { background: #388E3C; color: white; padding: 4px 8px; border-radius: 3px; } QPushButton:hover { background: #43A047; }");
    connect(m_addPointBtn, &QPushButton::clicked, this, &MotionBuilderPage::onAddPoint);
    m_removePointBtn = new QPushButton("- 삭제", this);
    m_removePointBtn->setStyleSheet("QPushButton { background: #C62828; color: white; padding: 4px 8px; border-radius: 3px; } QPushButton:hover { background: #E53935; }");
    connect(m_removePointBtn, &QPushButton::clicked, this, &MotionBuilderPage::onRemovePoint);
    ptBtnLayout->addWidget(m_addPointBtn);
    ptBtnLayout->addWidget(m_removePointBtn);
    ptBtnLayout->addStretch();
    pointLayout->addLayout(ptBtnLayout);

    midLayout->addWidget(timelinePanel, 2);
    midLayout->addWidget(pointPanel, 1);
    mainLayout->addLayout(midLayout);

    // 하단: 축 활성화 + 내보내기
    auto *bottomLayout = new QHBoxLayout();

    m_axisEnableGroup = new QGroupBox("축별 사용 여부", this);
    m_axisEnableGroup->setStyleSheet(
        "QGroupBox { color: #ccc; border: 1px solid #555; border-radius: 4px; margin-top: 8px; padding-top: 16px; }"
        "QGroupBox::title { subcontrol-origin: margin; padding: 0 6px; }"
    );
    new QHBoxLayout(m_axisEnableGroup);
    bottomLayout->addWidget(m_axisEnableGroup);

    auto *exportPanel = new QWidget(this);
    auto *exportLayout = new QVBoxLayout(exportPanel);
    exportLayout->setContentsMargins(0, 0, 0, 0);

    auto *nameLayout = new QHBoxLayout();
    nameLayout->addWidget(new QLabel("모션 이름:", this));
    m_motionNameEdit = new QLineEdit(this);
    m_motionNameEdit->setPlaceholderText("모션 이름 입력");
    m_motionNameEdit->setStyleSheet("QLineEdit { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }");
    nameLayout->addWidget(m_motionNameEdit);
    exportLayout->addLayout(nameLayout);

    auto *exportBtnLayout = new QHBoxLayout();
    m_previewBtn = new QPushButton("미리보기", this);
    m_previewBtn->setStyleSheet(
        "QPushButton { background: #1565C0; color: white; font-weight: bold; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background: #1976D2; }"
    );
    connect(m_previewBtn, &QPushButton::clicked, this, &MotionBuilderPage::onPreview);

    m_exportBtn = new QPushButton("모션 생성", this);
    m_exportBtn->setStyleSheet(
        "QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background: #43A047; }"
    );
    connect(m_exportBtn, &QPushButton::clicked, this, &MotionBuilderPage::onExportMotion);

    exportBtnLayout->addStretch();
    exportBtnLayout->addWidget(m_previewBtn);
    exportBtnLayout->addWidget(m_exportBtn);
    exportLayout->addLayout(exportBtnLayout);
    bottomLayout->addWidget(exportPanel);

    mainLayout->addLayout(bottomLayout);

    setStyleSheet("background-color: #1e1e1e;");
}

void MotionBuilderPage::refreshSessionList()
{
    m_sessionCombo->clear();
    if (!m_sessionMgr) return;

    for (const auto &session : m_sessionMgr->allSessions()) {
        QString modeStr = (session.mode == RecordingMode::MIDI) ? "MIDI" : "P2P";
        m_sessionCombo->addItem(QString("[%1] %2").arg(modeStr, session.sessionName), session.sessionId);
    }
}

void MotionBuilderPage::onSessionSelected()
{
    if (!m_sessionMgr) return;
    m_currentSessionId = m_sessionCombo->currentData().toString();

    auto *session = m_sessionMgr->getSession(m_currentSessionId);
    if (!session) return;

    // 세션 데이터를 작업 모션에 복사
    m_workingMotion = MotionData();
    m_workingMotion.sourceSessionId = m_currentSessionId;
    m_workingMotion.totalDuration = session->duration;

    for (auto it = session->p2pData.constBegin(); it != session->p2pData.constEnd(); ++it) {
        m_workingMotion.axisMotions[it.key()] = it.value();
    }
    for (auto it = session->axisEnabled.constBegin(); it != session->axisEnabled.constEnd(); ++it) {
        m_workingMotion.axisEnabled[it.key()] = it.value();
    }

    refreshAxisEnableList();
    refreshPointTable();
    updateTimeline();
}

void MotionBuilderPage::onAxisSelected(int index)
{
    Q_UNUSED(index);
    m_currentAxisNum = m_axisCombo->currentData().toInt();
    refreshPointTable();
    updateTimeline();
}

void MotionBuilderPage::onPointEdited(int row, int col)
{
    if (m_currentAxisNum < 0 || !m_workingMotion.axisMotions.contains(m_currentAxisNum)) return;

    auto &points = m_workingMotion.axisMotions[m_currentAxisNum];
    if (row >= points.size()) return;

    auto *item = m_pointTable->item(row, col);
    if (!item) return;

    bool ok;
    double val = item->text().toDouble(&ok);
    if (!ok) return;

    if (col == 0) points[row].absoluteTime = val;
    else if (col == 1) points[row].position = val;
    else if (col == 2) points[row].torque = val;

    // 시간 순 정렬
    std::sort(points.begin(), points.end(),
              [](const EditingPoint &a, const EditingPoint &b) { return a.absoluteTime < b.absoluteTime; });

    updateTimeline();
}

void MotionBuilderPage::onAddPoint()
{
    if (m_currentAxisNum < 0) return;

    EditingPoint pt;
    auto &points = m_workingMotion.axisMotions[m_currentAxisNum];
    pt.absoluteTime = points.isEmpty() ? 0.0 : points.last().absoluteTime + 1.0;
    pt.position = 0.0;
    pt.torque = 0.0;
    points.append(pt);

    refreshPointTable();
    updateTimeline();
}

void MotionBuilderPage::onRemovePoint()
{
    if (m_currentAxisNum < 0) return;
    int row = m_pointTable->currentRow();
    if (row < 0) return;

    auto &points = m_workingMotion.axisMotions[m_currentAxisNum];
    if (row < points.size()) {
        points.removeAt(row);
        refreshPointTable();
        updateTimeline();
    }
}

void MotionBuilderPage::onSpeedChanged(double value)
{
    m_workingMotion.speedMultiplier = value;
}

void MotionBuilderPage::onAxisEnableToggled(int axisNumber, bool enabled)
{
    m_workingMotion.axisEnabled[axisNumber] = enabled;
}

void MotionBuilderPage::onExportMotion()
{
    QString name = m_motionNameEdit->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "경고", "모션 이름을 입력하세요.");
        return;
    }

    m_workingMotion.motionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_workingMotion.motionName = name;
    m_workingMotion.createdAt = QDateTime::currentDateTime();

    // 최대 시간을 totalDuration으로 설정
    double maxTime = 0;
    for (const auto &pts : m_workingMotion.axisMotions) {
        for (const auto &pt : pts) {
            maxTime = qMax(maxTime, pt.absoluteTime);
        }
    }
    m_workingMotion.totalDuration = maxTime;

    if (m_sessionMgr) {
        m_sessionMgr->addMotion(m_workingMotion);
    }

    // JSON 내보내기
    QString savePath = QFileDialog::getSaveFileName(this, "모션 내보내기", "", "JSON (*.json)");
    if (!savePath.isEmpty()) {
        QFile file(savePath);
        if (file.open(QIODevice::WriteOnly)) {
            QJsonDocument doc(m_workingMotion.toJson());
            file.write(doc.toJson(QJsonDocument::Indented));
            file.close();
        }
    }

    emit motionCreated(m_workingMotion.motionId);
    QMessageBox::information(this, "완료", "모션이 생성되었습니다.");
}

void MotionBuilderPage::onPreview()
{
    if (!m_engine || m_workingMotion.motionId.isEmpty()) {
        // 임시 ID 생성 후 미리보기
        m_workingMotion.motionId = "preview_" + QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
    }
    // 엔진에 미리보기 요청 (실제로는 모션 데이터 전송 후 재생)
    QMessageBox::information(this, "미리보기", "미리보기 기능은 엔진 연결 시 활성화됩니다.");
}

void MotionBuilderPage::refreshPointTable()
{
    m_pointTable->blockSignals(true);
    m_pointTable->setRowCount(0);

    if (m_currentAxisNum >= 0 && m_workingMotion.axisMotions.contains(m_currentAxisNum)) {
        const auto &points = m_workingMotion.axisMotions[m_currentAxisNum];
        for (const auto &pt : points) {
            int row = m_pointTable->rowCount();
            m_pointTable->insertRow(row);
            m_pointTable->setItem(row, 0, new QTableWidgetItem(QString::number(pt.absoluteTime, 'f', 2)));
            m_pointTable->setItem(row, 1, new QTableWidgetItem(QString::number(pt.position, 'f', 3)));
            m_pointTable->setItem(row, 2, new QTableWidgetItem(QString::number(pt.torque, 'f', 3)));
        }
    }
    m_pointTable->blockSignals(false);
}

void MotionBuilderPage::refreshAxisEnableList()
{
    // 기존 체크박스 삭제
    auto *layout = m_axisEnableGroup->layout();
    QLayoutItem *child;
    while ((child = layout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }
    m_axisCheckBoxes.clear();

    if (!m_axisModel) return;

    for (int i = 0; i < m_axisModel->count(); ++i) {
        const auto &axis = m_axisModel->getAxis(i);
        auto *cb = new QCheckBox(QString("[%1] %2").arg(axis.axisNumber).arg(axis.axisName), this);
        cb->setStyleSheet("QCheckBox { color: #ccc; }");
        cb->setChecked(m_workingMotion.axisEnabled.value(axis.axisNumber, true));
        connect(cb, &QCheckBox::toggled, this, [this, num = axis.axisNumber](bool checked) {
            onAxisEnableToggled(num, checked);
        });
        layout->addWidget(cb);
        m_axisCheckBoxes[axis.axisNumber] = cb;
    }
}

void MotionBuilderPage::updateTimeline()
{
    if (m_currentAxisNum >= 0 && m_workingMotion.axisMotions.contains(m_currentAxisNum)) {
        m_timeline->setPoints(m_workingMotion.axisMotions[m_currentAxisNum]);
    } else {
        m_timeline->setPoints({});
    }

    double maxTime = 0;
    for (const auto &pts : m_workingMotion.axisMotions) {
        for (const auto &pt : pts) {
            maxTime = qMax(maxTime, pt.absoluteTime);
        }
    }
    m_timeline->setDuration(qMax(maxTime, 1.0));
}
