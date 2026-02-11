#include "MotionBuilderPageMVP.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QJsonDocument>

// --- MotionBuilderPageMVP ---
MotionBuilderPageMVP::MotionBuilderPageMVP(EngineClient *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    setupUi();
}

MotionBuilderPageMVP::~MotionBuilderPageMVP()
{
}

void MotionBuilderPageMVP::setPresenter(MotionBuilderPresenter *presenter)
{
    m_presenter = presenter;
    connectSignals();
}

void MotionBuilderPageMVP::setModel(MotionBuilderModel *model)
{
    m_model = model;
}

void MotionBuilderPageMVP::setupUi()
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

    auto *axisLabel = new QLabel("축:", this);
    axisLabel->setStyleSheet("color: #ccc;");
    m_axisCombo = new QComboBox(this);
    m_axisCombo->setStyleSheet("QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; }");

    m_speedSpin = new QDoubleSpinBox(this);
    m_speedSpin->setRange(0.1, 10.0);
    m_speedSpin->setValue(1.0);
    m_speedSpin->setSingleStep(0.1);
    m_speedSpin->setPrefix("속도 x");
    m_speedSpin->setStyleSheet("QDoubleSpinBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; }");

    topLayout->addWidget(sessionLabel);
    topLayout->addWidget(m_sessionCombo);
    topLayout->addWidget(axisLabel);
    topLayout->addWidget(m_axisCombo);
    topLayout->addStretch();
    topLayout->addWidget(m_speedSpin);
    mainLayout->addLayout(topLayout);

    // 중간: 타임라인 + 포인트 편집
    auto *midLayout = new QHBoxLayout();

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
    pointLayout->addWidget(m_pointTable);

    auto *ptBtnLayout = new QHBoxLayout();
    m_addPointBtn = new QPushButton("+ 추가", this);
    m_addPointBtn->setStyleSheet("QPushButton { background: #388E3C; color: white; padding: 4px 8px; border-radius: 3px; } QPushButton:hover { background: #43A047; }");
    m_removePointBtn = new QPushButton("- 삭제", this);
    m_removePointBtn->setStyleSheet("QPushButton { background: #C62828; color: white; padding: 4px 8px; border-radius: 3px; } QPushButton:hover { background: #E53935; }");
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
    m_exportBtn = new QPushButton("모션 생성", this);
    m_exportBtn->setStyleSheet(
        "QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background: #43A047; }"
    );
    exportBtnLayout->addStretch();
    exportBtnLayout->addWidget(m_previewBtn);
    exportBtnLayout->addWidget(m_exportBtn);
    exportLayout->addLayout(exportBtnLayout);

    m_statusLabel = new QLabel("준비됨", this);
    m_statusLabel->setStyleSheet("color: #aaa; font-size: 11px;");
    exportLayout->addWidget(m_statusLabel);

    bottomLayout->addWidget(exportPanel);
    mainLayout->addLayout(bottomLayout);

    setStyleSheet("background-color: #1e1e1e;");
}

void MotionBuilderPageMVP::connectSignals()
{
    if (!m_presenter) return;

    // UI -> Presenter
    connect(m_sessionCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MotionBuilderPageMVP::onSessionComboChanged);
    connect(m_axisCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MotionBuilderPageMVP::onAxisComboChanged);
    connect(m_pointTable, &QTableWidget::cellChanged, this, &MotionBuilderPageMVP::onPointTableEdited);
    connect(m_addPointBtn, &QPushButton::clicked, this, &MotionBuilderPageMVP::onAddPointClicked);
    connect(m_removePointBtn, &QPushButton::clicked, this, &MotionBuilderPageMVP::onRemovePointClicked);
    connect(m_speedSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MotionBuilderPageMVP::onSpeedSpinChanged);
    connect(m_exportBtn, &QPushButton::clicked, this, &MotionBuilderPageMVP::onExportButtonClicked);
    connect(m_previewBtn, &QPushButton::clicked, this, &MotionBuilderPageMVP::onPreviewButtonClicked);
    connect(m_motionNameEdit, &QLineEdit::textEdited, this, &MotionBuilderPageMVP::onMotionNameEdited);
    connect(m_timeSlider, &QSlider::valueChanged, this, &MotionBuilderPageMVP::onTimeSliderMoved);

    // Presenter -> UI
    connect(m_presenter, &MotionBuilderPresenter::motionCreated, this, &MotionBuilderPageMVP::onMotionCreated);
    connect(m_presenter, &MotionBuilderPresenter::previewRequested, this, &MotionBuilderPageMVP::onPreviewRequested);
    connect(m_presenter, &MotionBuilderPresenter::validationError, this, &MotionBuilderPageMVP::onValidationError);
}

void MotionBuilderPageMVP::onSessionComboChanged(int index)
{
    Q_UNUSED(index);
    if (m_presenter) {
        QString sessionId = m_sessionCombo->currentData().toString();
        m_presenter->onSessionSelected(sessionId);
    }
}

void MotionBuilderPageMVP::onAxisComboChanged(int index)
{
    Q_UNUSED(index);
    if (m_presenter) {
        int axisNumber = getCurrentAxisNumber();
        m_presenter->onAxisSelected(axisNumber);
    }
}

void MotionBuilderPageMVP::onPointTableEdited(int row, int col)
{
    if (m_uiLocked || !m_presenter || !m_model) return;

    int axisNumber = getCurrentAxisNumber();
    if (axisNumber < 0) return;

    auto *item = m_pointTable->item(row, col);
    if (!item) return;

    bool ok;
    double val = item->text().toDouble(&ok);
    if (!ok) return;

    EditingPoint pt = m_model->getAxisPoints(axisNumber)[row];
    if (col == 0) pt.absoluteTime = val;
    else if (col == 1) pt.position = val;
    else if (col == 2) pt.torque = val;

    m_presenter->onUpdatePoint(axisNumber, row, pt);
}

void MotionBuilderPageMVP::onAddPointClicked()
{
    if (!m_presenter) return;

    int axisNumber = getCurrentAxisNumber();
    if (axisNumber < 0) return;

    EditingPoint pt;
    auto points = m_model->getAxisPoints(axisNumber);
    pt.absoluteTime = points.isEmpty() ? 0.0 : points.last().absoluteTime + 1.0;
    pt.position = 0.0;
    pt.torque = 0.0;

    m_presenter->onAddPoint(axisNumber, pt);
}

void MotionBuilderPageMVP::onRemovePointClicked()
{
    if (!m_presenter) return;

    int axisNumber = getCurrentAxisNumber();
    if (axisNumber < 0) return;

    int row = getCurrentSelectedPointRow();
    if (row < 0) return;

    m_presenter->onRemovePoint(axisNumber, row);
}

void MotionBuilderPageMVP::onSpeedSpinChanged(double value)
{
    if (m_presenter) {
        m_presenter->onSpeedChanged(value);
    }
}

void MotionBuilderPageMVP::onAxisCheckBoxToggled(int axisNumber, bool enabled)
{
    if (m_presenter) {
        m_presenter->onAxisEnableToggled(axisNumber, enabled);
    }
}

void MotionBuilderPageMVP::onExportButtonClicked()
{
    if (m_presenter) {
        m_presenter->onExportMotion(m_motionNameEdit->text());
    }
}

void MotionBuilderPageMVP::onPreviewButtonClicked()
{
    if (m_presenter) {
        m_presenter->onPreviewMotion();
    }
}

void MotionBuilderPageMVP::onMotionNameEdited(const QString &text)
{
    if (m_presenter) {
        m_presenter->onMotionNameChanged(text);
    }
}

void MotionBuilderPageMVP::onTimeSliderMoved(int value)
{
    if (!m_model) return;

    double duration = m_model->getMotionDuration();
    double time = value / 1000.0 * duration;
    m_timeline->setCurrentTime(time);
    m_timeLabel->setText(QString("%1 s").arg(time, 0, 'f', 2));
}

void MotionBuilderPageMVP::onMotionCreated(const QString &motionId)
{
    emit motionCreated(motionId);
    QMessageBox::information(this, "완료", "모션이 생성되었습니다.");
}

void MotionBuilderPageMVP::onPreviewRequested(const MotionData &motion)
{
    Q_UNUSED(motion);
    QMessageBox::information(this, "미리보기", "미리보기 기능은 엔진 연결 시 활성화됩니다.");
}

void MotionBuilderPageMVP::onValidationError(const QString &message)
{
    QMessageBox::warning(this, "경고", message);
}

void MotionBuilderPageMVP::updateSessionList(SessionManager *sessionMgr)
{
    m_uiLocked = true;
    m_sessionCombo->clear();
    if (!sessionMgr) {
        m_uiLocked = false;
        return;
    }

    for (const auto &session : sessionMgr->allSessions()) {
        QString modeStr = (session.mode == RecordingMode::MIDI) ? "MIDI" : "P2P";
        m_sessionCombo->addItem(QString("[%1] %2").arg(modeStr, session.sessionName), session.sessionId);
    }
    m_uiLocked = false;
}

void MotionBuilderPageMVP::updateAxisList(AxisConfigModel *model)
{
    m_uiLocked = true;
    m_axisCombo->clear();
    if (!model) {
        m_uiLocked = false;
        return;
    }

    for (int i = 0; i < model->count(); ++i) {
        const auto &axis = model->getAxis(i);
        m_axisCombo->addItem(QString("[%1] %2").arg(axis.axisNumber).arg(axis.axisName), axis.axisNumber);
    }
    m_uiLocked = false;
}

void MotionBuilderPageMVP::updatePointTable(const QVector<EditingPoint> &points)
{
    m_uiLocked = true;
    m_pointTable->setRowCount(0);

    for (const auto &pt : points) {
        int row = m_pointTable->rowCount();
        m_pointTable->insertRow(row);
        m_pointTable->setItem(row, 0, new QTableWidgetItem(QString::number(pt.absoluteTime, 'f', 2)));
        m_pointTable->setItem(row, 1, new QTableWidgetItem(QString::number(pt.position, 'f', 3)));
        m_pointTable->setItem(row, 2, new QTableWidgetItem(QString::number(pt.torque, 'f', 3)));
    }
    m_uiLocked = false;
}

void MotionBuilderPageMVP::updateTimeline(const QVector<EditingPoint> &points, double duration)
{
    m_timeline->setPoints(points);
    m_timeline->setDuration(duration);
}

void MotionBuilderPageMVP::updateAxisEnableCheckboxes(const MotionData &motion)
{
    m_uiLocked = true;
    auto *layout = m_axisEnableGroup->layout();
    QLayoutItem *child;
    while ((child = layout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }
    m_axisCheckBoxes.clear();

    for (auto it = motion.axisEnabled.constBegin(); it != motion.axisEnabled.constEnd(); ++it) {
        int axisNumber = it.key();
        bool enabled = it.value();
        auto *cb = new QCheckBox(QString("[%1] 축").arg(axisNumber), this);
        cb->setStyleSheet("QCheckBox { color: #ccc; }");
        cb->setChecked(enabled);
        connect(cb, &QCheckBox::toggled, this, [this, num = axisNumber](bool checked) {
            onAxisCheckBoxToggled(num, checked);
        });
        layout->addWidget(cb);
        m_axisCheckBoxes[axisNumber] = cb;
    }
    m_uiLocked = false;
}

void MotionBuilderPageMVP::updateDuration(double duration)
{
    m_timeline->setDuration(duration);
}

void MotionBuilderPageMVP::setMotionName(const QString &name)
{
    m_uiLocked = true;
    m_motionNameEdit->setText(name);
    m_uiLocked = false;
}

void MotionBuilderPageMVP::setExportButtonEnabled(bool enabled)
{
    m_exportBtn->setEnabled(enabled);
}

void MotionBuilderPageMVP::setStatusText(const QString &text)
{
    m_statusLabel->setText(text);
}

void MotionBuilderPageMVP::showValidationError(const QString &message)
{
    QMessageBox::warning(this, "검증 오류", message);
}

QString MotionBuilderPageMVP::getMotionName() const
{
    return m_motionNameEdit->text();
}

int MotionBuilderPageMVP::getCurrentAxisNumber() const
{
    return m_axisCombo->currentData().toInt();
}

int MotionBuilderPageMVP::getCurrentSelectedPointRow() const
{
    return m_pointTable->currentRow();
}
