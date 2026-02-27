#include "AxisConfigPage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QMessageBox>
#include <QScrollArea>
#include <QDialogButtonBox>

// ============================================
// AxisDetailDialog 구현
// ============================================

AxisDetailDialog::AxisDetailDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("축 상세 정보");
    setModal(true);
    resize(500, 700);
    setupUi();
}

void AxisDetailDialog::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setStyleSheet("QScrollArea { border: 1px solid #444; background: #252525; }");

    auto *formWidget = new QWidget(this);
    auto *formLayout = new QFormLayout(formWidget);
    formLayout->setContentsMargins(12, 12, 12, 12);
    formLayout->setSpacing(8);

    QString editStyle = "QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }";
    QString labelStyle = "color: #bbb;";

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText("축 이름 입력");
    m_nameEdit->setStyleSheet(editStyle);

    m_numberSpin = new QSpinBox(this);
    m_numberSpin->setRange(1, 99);
    m_numberSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_numberSpin->setStyleSheet(editStyle);

    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItem("AC SERVO");
    m_typeCombo->addItem("RC SERVO");
    m_typeCombo->addItem("BLDC");
    m_typeCombo->setStyleSheet(editStyle);

    m_gearRatioSpin = new QDoubleSpinBox(this);
    m_gearRatioSpin->setRange(0.001, 10000.0);
    m_gearRatioSpin->setDecimals(3);
    m_gearRatioSpin->setValue(1.0);
    m_gearRatioSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);  // +, - 버튼 제거
    m_gearRatioSpin->setStyleSheet(editStyle);

    m_sensorCheck = new QCheckBox("센서 사용", this);
    m_sensorCheck->setStyleSheet("QCheckBox { color: #ccc; }");

    m_sensorDirectionCombo = new QComboBox(this);
    m_sensorDirectionCombo->addItem("CW (시계방향)", static_cast<int>(SensorDirection::CW));
    m_sensorDirectionCombo->addItem("CCW (반시계방향)", static_cast<int>(SensorDirection::CCW));
    m_sensorDirectionCombo->setStyleSheet(editStyle);
    m_sensorDirectionCombo->setEnabled(false);  // 초기에는 비활성화 (센서 사용 체크 시 활성화)

    m_controlModeCombo = new QComboBox(this);
    m_controlModeCombo->addItem("위치");
    m_controlModeCombo->addItem("속도");
    m_controlModeCombo->addItem("토크");
    m_controlModeCombo->setStyleSheet(editStyle);

    m_stopErrorLevelCombo = new QComboBox(this);
    m_stopErrorLevelCombo->addItem("하드락", static_cast<int>(StopErrorLevel::HardLock));
    m_stopErrorLevelCombo->addItem("재시작시 복구", static_cast<int>(StopErrorLevel::ResetOnRestart));
    m_stopErrorLevelCombo->addItem("무시 (브레이크 제어)", static_cast<int>(StopErrorLevel::IgnoreWithBrake));
    m_stopErrorLevelCombo->addItem("자동 재시도", static_cast<int>(StopErrorLevel::AutoRetry));
    m_stopErrorLevelCombo->setStyleSheet(editStyle);

    m_initOrderSpin = new QSpinBox(this);
    m_initOrderSpin->setRange(0, 99);
    m_initOrderSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_initOrderSpin->setStyleSheet(editStyle);

    m_allowedTorquePercentSpin = new QDoubleSpinBox(this);
    m_allowedTorquePercentSpin->setRange(0.0, 100.0);
    m_allowedTorquePercentSpin->setDecimals(1);
    m_allowedTorquePercentSpin->setSuffix(" %");
    m_allowedTorquePercentSpin->setValue(100.0);
    m_allowedTorquePercentSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);  // +, - 버튼 제거
    m_allowedTorquePercentSpin->setStyleSheet(editStyle);

    m_brakeDelaySpin = new QDoubleSpinBox(this);
    m_brakeDelaySpin->setRange(0, 10000);
    m_brakeDelaySpin->setSuffix(" ms");
    m_brakeDelaySpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_brakeDelaySpin->setStyleSheet(editStyle);

    m_limitMinSpin = new QDoubleSpinBox(this);
    m_limitMinSpin->setRange(-999999, 999999);
    m_limitMinSpin->setDecimals(3);
    m_limitMinSpin->setSuffix(" deg");
    m_limitMinSpin->setValue(-90.0);
    m_limitMinSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);  // +, - 버튼 제거
    m_limitMinSpin->setStyleSheet(editStyle);

    m_limitMaxSpin = new QDoubleSpinBox(this);
    m_limitMaxSpin->setRange(-999999, 999999);
    m_limitMaxSpin->setDecimals(3);
    m_limitMaxSpin->setSuffix(" deg");
    m_limitMaxSpin->setValue(90.0);
    m_limitMaxSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);  // +, - 버튼 제거
    m_limitMaxSpin->setStyleSheet(editStyle);

    m_initialPosSpin = new QDoubleSpinBox(this);
    m_initialPosSpin->setRange(-999999, 999999);
    m_initialPosSpin->setDecimals(3);
    m_initialPosSpin->setSuffix(" deg");
    m_initialPosSpin->setValue(0.0);
    m_initialPosSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);  // +, - 버튼 제거
    m_initialPosSpin->setStyleSheet(editStyle);

    auto makeLabel = [&](const QString &text) {
        auto *l = new QLabel(text, this);
        l->setStyleSheet(labelStyle);
        return l;
    };

    formLayout->addRow(makeLabel("축 이름:"), m_nameEdit);
    formLayout->addRow(makeLabel("축 번호:"), m_numberSpin);
    formLayout->addRow(makeLabel("모터 종류:"), m_typeCombo);
    formLayout->addRow(makeLabel("감속비:"), m_gearRatioSpin);
    formLayout->addRow(makeLabel(""), m_sensorCheck);
    formLayout->addRow(makeLabel("센서 방향:"), m_sensorDirectionCombo);
    formLayout->addRow(makeLabel("제어 모드:"), m_controlModeCombo);
    
    // 센서 사용 체크박스 상태 변경 시 센서 방향 콤보박스 활성화/비활성화
    connect(m_sensorCheck, &QCheckBox::toggled, this, [this](bool checked) {
        if (m_sensorDirectionCombo) {
            m_sensorDirectionCombo->setEnabled(checked);
        }
    });
    formLayout->addRow(makeLabel("에러 제어:"), m_stopErrorLevelCombo);
    formLayout->addRow(makeLabel("초기화 순서:"), m_initOrderSpin);
    formLayout->addRow(makeLabel("허용 토크 퍼센트:"), m_allowedTorquePercentSpin);
    formLayout->addRow(makeLabel("브레이크 지연:"), m_brakeDelaySpin);
    formLayout->addRow(makeLabel("리미트 Min:"), m_limitMinSpin);
    formLayout->addRow(makeLabel("리미트 Max:"), m_limitMaxSpin);
    formLayout->addRow(makeLabel("초기 위치:"), m_initialPosSpin);

    scrollArea->setWidget(formWidget);
    mainLayout->addWidget(scrollArea);

    // 유효성 검사 라벨
    m_validationLabel = new QLabel("", this);
    m_validationLabel->setStyleSheet("color: #FF9800; padding: 4px;");
    mainLayout->addWidget(m_validationLabel);

    // 버튼 박스
    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttonBox->button(QDialogButtonBox::Ok)->setText("적용");
    buttonBox->button(QDialogButtonBox::Ok)->setStyleSheet(
        "QPushButton { background: #1565C0; color: white; font-weight: bold; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background: #1976D2; }"
    );
    buttonBox->button(QDialogButtonBox::Cancel)->setText("취소");
    buttonBox->button(QDialogButtonBox::Cancel)->setStyleSheet(
        "QPushButton { background: #555; color: white; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background: #666; }"
    );
    connect(buttonBox, &QDialogButtonBox::accepted, this, &AxisDetailDialog::onApply);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttonBox);

    setStyleSheet("background-color: #1e1e1e; color: #ccc;");
}

void AxisDetailDialog::loadAxis(const AxisConfig &axis)
{
    m_nameEdit->setText(axis.axisName);
    m_numberSpin->setValue(axis.axisNumber);

    int typeIdx = static_cast<int>(axis.motorType);
    if (typeIdx < m_typeCombo->count())
        m_typeCombo->setCurrentIndex(typeIdx);

    m_gearRatioSpin->setValue(axis.gearRatio);
    m_sensorCheck->setChecked(axis.sensorEnabled);
    
    // 센서 방향 설정
    int sensorDirIdx = m_sensorDirectionCombo->findData(static_cast<int>(axis.sensorDirection));
    if (sensorDirIdx >= 0) {
        m_sensorDirectionCombo->setCurrentIndex(sensorDirIdx);
    }
    m_sensorDirectionCombo->setEnabled(axis.sensorEnabled);
    
    int controlModeIdx = static_cast<int>(axis.controlMode);
    if (controlModeIdx < m_controlModeCombo->count())
        m_controlModeCombo->setCurrentIndex(controlModeIdx);
    
    int errorLevelIdx = m_stopErrorLevelCombo->findData(static_cast<int>(axis.stopErrorLevel));
    if (errorLevelIdx >= 0) {
        m_stopErrorLevelCombo->setCurrentIndex(errorLevelIdx);
    }
    m_initOrderSpin->setValue(axis.initOrder);
    m_allowedTorquePercentSpin->setValue(axis.allowedTorquePercent);
    m_brakeDelaySpin->setValue(axis.brakeDelayMs);
    m_limitMinSpin->setValue(axis.limitMin);
    m_limitMaxSpin->setValue(axis.limitMax);
    m_initialPosSpin->setValue(axis.initialPosition);
}

AxisConfig AxisDetailDialog::getAxis() const
{
    AxisConfig axis;
    axis.axisName = m_nameEdit->text();
    axis.axisNumber = m_numberSpin->value();
    axis.motorType = AxisConfig::motorTypeFromString(m_typeCombo->currentText());
    axis.gearRatio = m_gearRatioSpin->value();
    axis.sensorEnabled = m_sensorCheck->isChecked();
    
    // 센서 방향 설정
    int sensorDirValue = m_sensorDirectionCombo->currentData().toInt();
    axis.sensorDirection = static_cast<SensorDirection>(sensorDirValue);
    
    // 제어 모드 변환 (한글 -> 영문)
    QString controlModeText = m_controlModeCombo->currentText();
    if (controlModeText == "위치") {
        axis.controlMode = ControlMode::Position;
    } else if (controlModeText == "속도") {
        axis.controlMode = ControlMode::Velocity;
    } else if (controlModeText == "토크") {
        axis.controlMode = ControlMode::Torque;
    } else {
        axis.controlMode = ControlMode::Position;
    }
    
    int errorLevelValue = m_stopErrorLevelCombo->currentData().toInt();
    axis.stopErrorLevel = static_cast<StopErrorLevel>(errorLevelValue);
    axis.initOrder = m_initOrderSpin->value();
    axis.allowedTorquePercent = m_allowedTorquePercentSpin->value();
    axis.brakeDelayMs = m_brakeDelaySpin->value();
    axis.limitMin = m_limitMinSpin->value();
    axis.limitMax = m_limitMaxSpin->value();
    axis.initialPosition = m_initialPosSpin->value();

    return axis;
}

bool AxisDetailDialog::validateForm()
{
    if (m_nameEdit->text().trimmed().isEmpty()) {
        m_validationLabel->setText("축 이름을 입력하세요.");
        return false;
    }
    if (m_limitMinSpin->value() >= m_limitMaxSpin->value()) {
        m_validationLabel->setText("리미트 Min은 Max보다 작아야 합니다.");
        return false;
    }
    m_validationLabel->setText("");
    return true;
}

void AxisDetailDialog::onApply()
{
    if (!validateForm()) {
        return;
    }
    emit applyRequested();
    accept();
}

// ============================================
// AxisConfigPage 구현
// ============================================

AxisConfigPage::AxisConfigPage(EngineClient *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    m_detailDialog = new AxisDetailDialog(this);
    connect(m_detailDialog, &AxisDetailDialog::applyRequested, this, &AxisConfigPage::onDetailDialogApply);
    setupUi();
}

void AxisConfigPage::setAxisModel(AxisConfigModel *model)
{
    m_model = model;
    refreshTable();
}

AxisConfigModel* AxisConfigPage::axisModel() const
{
    return m_model;
}

void AxisConfigPage::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);  // QHBoxLayout -> QVBoxLayout로 변경
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(12);

    // 축 리스트만 전체 화면에 표시
    auto *listLabel = new QLabel("축 리스트", this);
    listLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #eee; padding: 4px;");
    mainLayout->addWidget(listLabel);

    m_axisTable = new QTableWidget(this);
    m_axisTable->setColumnCount(13);
    m_axisTable->setHorizontalHeaderLabels({
        "번호", "이름", "종류", "감속비", "센서", "제어모드", 
        "에러제어", "초기화순서", "허용토크%", "브레이크지연", 
        "리미트Min", "리미트Max", "초기위치"
    });
    m_axisTable->horizontalHeader()->setStretchLastSection(true);
    m_axisTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_axisTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_axisTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    
    // 행 높이 줄이기
    m_axisTable->verticalHeader()->setDefaultSectionSize(24);
    m_axisTable->verticalHeader()->setVisible(false);
    
    // 헤더 높이 줄이기
    m_axisTable->horizontalHeader()->setDefaultSectionSize(80);
    m_axisTable->horizontalHeader()->setMinimumSectionSize(50);
    m_axisTable->horizontalHeader()->setMaximumHeight(28);
    
    // 폰트 크기 줄이기
    QFont tableFont = m_axisTable->font();
    tableFont.setPointSize(9);
    m_axisTable->setFont(tableFont);
    
    m_axisTable->setStyleSheet(
        "QTableWidget { background: #252525; color: #ccc; gridline-color: #333; border: 1px solid #444; font-size: 9pt; }"
        "QTableWidget::item { padding: 2px 4px; }"
        "QTableWidget::item:selected { background: #1565C0; color: #fff; }"
        "QHeaderView::section { background: #333; color: #aaa; border: 1px solid #444; padding: 2px 4px; font-size: 9pt; font-weight: bold; }"
    );
    connect(m_axisTable, &QTableWidget::cellClicked, this, &AxisConfigPage::onAxisSelected);
    mainLayout->addWidget(m_axisTable, 1);  // 전체 공간 차지

    // 버튼 레이아웃
    auto *btnLayout = new QHBoxLayout();
    m_addButton = new QPushButton("+ 축 추가", this);
    m_addButton->setStyleSheet(
        "QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 6px 12px; border-radius: 4px; }"
        "QPushButton:hover { background: #43A047; }"
    );
    connect(m_addButton, &QPushButton::clicked, this, &AxisConfigPage::onAddAxis);

    m_removeButton = new QPushButton("- 축 삭제", this);
    m_removeButton->setStyleSheet(
        "QPushButton { background: #C62828; color: white; font-weight: bold; padding: 6px 12px; border-radius: 4px; }"
        "QPushButton:hover { background: #E53935; }"
    );
    connect(m_removeButton, &QPushButton::clicked, this, &AxisConfigPage::onRemoveAxis);

    // 적용 버튼 (모델 저장 + 엔진 전송 통합)
    auto *applyButton = new QPushButton("적용", this);
    applyButton->setStyleSheet(
        "QPushButton { background: #1565C0; color: white; font-weight: bold; padding: 6px 12px; border-radius: 4px; }"
        "QPushButton:hover { background: #1976D2; }"
    );
    connect(applyButton, &QPushButton::clicked, this, [this]() {
        if (!m_model) return;
        // 엔진 연결 시 자동 전송
        if (m_engine) {
            QJsonObject configJson = m_model->toJson();
            m_engine->setAxisConfig(configJson);
        }
        QMessageBox::information(this, "적용 완료", "축 설정이 적용되었습니다.");
    });

    btnLayout->addWidget(m_addButton);
    btnLayout->addWidget(m_removeButton);
    btnLayout->addStretch();
    btnLayout->addWidget(applyButton);
    mainLayout->addLayout(btnLayout);

    setStyleSheet("background-color: #1e1e1e;");
}

void AxisConfigPage::refreshTable()
{
    m_axisTable->setRowCount(0);
    if (!m_model) return;

    // 제어 모드를 한글로 변환하는 헬퍼 함수
    auto controlModeToKorean = [](ControlMode mode) -> QString {
        switch (mode) {
        case ControlMode::Position: return "위치";
        case ControlMode::Velocity: return "속도";
        case ControlMode::Torque: return "토크";
        default: return "알 수 없음";
        }
    };

    for (int i = 0; i < m_model->count(); ++i) {
        const auto &axis = m_model->getAxis(i);
        int row = m_axisTable->rowCount();
        m_axisTable->insertRow(row);
        
        m_axisTable->setItem(row, 0, new QTableWidgetItem(QString::number(axis.axisNumber)));
        m_axisTable->setItem(row, 1, new QTableWidgetItem(axis.axisName));
        m_axisTable->setItem(row, 2, new QTableWidgetItem(AxisConfig::motorTypeToString(axis.motorType)));
        m_axisTable->setItem(row, 3, new QTableWidgetItem(QString::number(axis.gearRatio, 'f', 3)));
        m_axisTable->setItem(row, 4, new QTableWidgetItem(axis.sensorEnabled ? "예" : "아니오"));
        m_axisTable->setItem(row, 5, new QTableWidgetItem(controlModeToKorean(axis.controlMode)));
        m_axisTable->setItem(row, 6, new QTableWidgetItem(AxisConfig::stopErrorLevelToString(axis.stopErrorLevel)));
        m_axisTable->setItem(row, 7, new QTableWidgetItem(QString::number(axis.initOrder)));
        m_axisTable->setItem(row, 8, new QTableWidgetItem(QString::number(axis.allowedTorquePercent, 'f', 1)));
        m_axisTable->setItem(row, 9, new QTableWidgetItem(QString::number(axis.brakeDelayMs, 'f', 1)));
        m_axisTable->setItem(row, 10, new QTableWidgetItem(QString::number(axis.limitMin, 'f', 3)));
        m_axisTable->setItem(row, 11, new QTableWidgetItem(QString::number(axis.limitMax, 'f', 3)));
        m_axisTable->setItem(row, 12, new QTableWidgetItem(QString::number(axis.initialPosition, 'f', 3)));
    }
}

void AxisConfigPage::onAddAxis()
{
    if (!m_model) return;

    AxisConfig newAxis;
    newAxis.axisName = QString("Axis_%1").arg(m_model->count());
    newAxis.axisNumber = m_model->count() + 1;
    newAxis.motorType = MotorType::ACServo;
    newAxis.gearRatio = 1.0;
    newAxis.controlMode = ControlMode::Position;
    newAxis.stopErrorLevel = StopErrorLevel::ResetOnRestart;
    newAxis.initOrder = 0;
    newAxis.allowedTorquePercent = 100.0;
    newAxis.limitMin = -90.0;
    newAxis.limitMax = 90.0;
    newAxis.initialPosition = 0.0;
    m_model->addAxis(newAxis);
    refreshTable();
    emit configurationChanged();
}

void AxisConfigPage::onRemoveAxis()
{
    if (!m_model || m_selectedIndex < 0) return;

    auto result = QMessageBox::question(this, "축 삭제",
        QString("축 '%1'을(를) 삭제하시겠습니까?").arg(m_model->getAxis(m_selectedIndex).axisName));
    if (result == QMessageBox::Yes) {
        m_model->removeAxis(m_selectedIndex);
        m_selectedIndex = -1;
        refreshTable();
        emit configurationChanged();
    }
}

void AxisConfigPage::onAxisSelected(int row, int col)
{
    Q_UNUSED(col);
    if (!m_model || row < 0 || row >= m_model->count()) return;
    
    m_selectedIndex = row;
    const auto &axis = m_model->getAxis(row);
    m_detailDialog->loadAxis(axis);
    m_detailDialog->exec();  // 팝업 다이얼로그 표시
}

void AxisConfigPage::onDetailDialogApply()
{
    if (m_selectedIndex < 0 || !m_model) return;
    
    AxisConfig updatedAxis = m_detailDialog->getAxis();
    m_model->updateAxis(m_selectedIndex, updatedAxis);
    refreshTable();
    emit configurationChanged();
}
