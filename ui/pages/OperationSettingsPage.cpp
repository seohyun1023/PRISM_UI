#include "OperationSettingsPage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QScrollArea>

// OperationSettings JSON
QJsonObject OperationSettings::toJson() const
{
    QJsonObject obj;
    obj["defaultControlMode"] = defaultControlMode;
    obj["maxVelocity"] = maxVelocity;
    obj["maxAcceleration"] = maxAcceleration;
    obj["maxDeceleration"] = maxDeceleration;
    obj["autoBreakOnStop"] = autoBreakOnStop;
    obj["autoBreakOnError"] = autoBreakOnError;
    obj["brakeEngageDelay"] = brakeEngageDelay;
    obj["autoStopOnError"] = autoStopOnError;
    obj["autoDisableOnFatal"] = autoDisableOnFatal;
    obj["errorRetryCount"] = errorRetryCount;
    obj["errorRetryDelay"] = errorRetryDelay;
    obj["settingsLocked"] = settingsLocked;
    return obj;
}

OperationSettings OperationSettings::fromJson(const QJsonObject &json)
{
    OperationSettings s;
    s.defaultControlMode = json["defaultControlMode"].toString("Position");
    s.maxVelocity = json["maxVelocity"].toDouble(100.0);
    s.maxAcceleration = json["maxAcceleration"].toDouble(50.0);
    s.maxDeceleration = json["maxDeceleration"].toDouble(50.0);
    s.autoBreakOnStop = json["autoBreakOnStop"].toBool(true);
    s.autoBreakOnError = json["autoBreakOnError"].toBool(true);
    s.brakeEngageDelay = json["brakeEngageDelay"].toDouble(100.0);
    s.autoStopOnError = json["autoStopOnError"].toBool(true);
    s.autoDisableOnFatal = json["autoDisableOnFatal"].toBool(true);
    s.errorRetryCount = json["errorRetryCount"].toInt(3);
    s.errorRetryDelay = json["errorRetryDelay"].toDouble(1000.0);
    s.settingsLocked = json["settingsLocked"].toBool(false);
    return s;
}

OperationSettingsPage::OperationSettingsPage(EngineClient *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    setupUi();
    loadSettingsToForm(m_settings);
}

OperationSettings OperationSettingsPage::currentSettings() const
{
    return m_settings;
}

void OperationSettingsPage::setSettings(const OperationSettings &settings)
{
    m_settings = settings;
    loadSettingsToForm(settings);
}

void OperationSettingsPage::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);

    auto *titleLabel = new QLabel("운용 설정", this);
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #eee; padding: 8px;");
    mainLayout->addWidget(titleLabel);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setStyleSheet("QScrollArea { border: none; background: #1e1e1e; }");

    auto *contentWidget = new QWidget(this);
    auto *contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setSpacing(12);

    QString groupStyle =
        "QGroupBox { color: #ccc; border: 1px solid #555; border-radius: 4px; margin-top: 8px; padding-top: 16px; font-weight: bold; }"
        "QGroupBox::title { subcontrol-origin: margin; padding: 0 6px; }";
    QString spinStyle = "QDoubleSpinBox, QSpinBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }";
    QString comboStyle = "QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 4px; }";
    QString checkStyle = "QCheckBox { color: #ccc; }";

    // 1. 기본 제어 모드
    auto *modeGroup = new QGroupBox("기본 제어 모드", this);
    modeGroup->setStyleSheet(groupStyle);
    auto *modeLayout = new QFormLayout(modeGroup);
    m_controlModeCombo = new QComboBox(this);
    m_controlModeCombo->addItems({"Position", "Velocity", "Torque"});
    m_controlModeCombo->setStyleSheet(comboStyle);
    modeLayout->addRow("제어 모드:", m_controlModeCombo);
    contentLayout->addWidget(modeGroup);

    // 2. 속도/가감속 제한
    auto *velGroup = new QGroupBox("속도/가감속 제한", this);
    velGroup->setStyleSheet(groupStyle);
    auto *velLayout = new QFormLayout(velGroup);

    m_maxVelocitySpin = new QDoubleSpinBox(this);
    m_maxVelocitySpin->setRange(0.1, 99999);
    m_maxVelocitySpin->setDecimals(1);
    m_maxVelocitySpin->setSuffix(" units/s");
    m_maxVelocitySpin->setStyleSheet(spinStyle);
    velLayout->addRow("최대 속도:", m_maxVelocitySpin);

    m_maxAccelSpin = new QDoubleSpinBox(this);
    m_maxAccelSpin->setRange(0.1, 99999);
    m_maxAccelSpin->setDecimals(1);
    m_maxAccelSpin->setSuffix(" units/s²");
    m_maxAccelSpin->setStyleSheet(spinStyle);
    velLayout->addRow("최대 가속도:", m_maxAccelSpin);

    m_maxDecelSpin = new QDoubleSpinBox(this);
    m_maxDecelSpin->setRange(0.1, 99999);
    m_maxDecelSpin->setDecimals(1);
    m_maxDecelSpin->setSuffix(" units/s²");
    m_maxDecelSpin->setStyleSheet(spinStyle);
    velLayout->addRow("최대 감속도:", m_maxDecelSpin);
    contentLayout->addWidget(velGroup);

    // 3. 브레이크 정책
    auto *brakeGroup = new QGroupBox("브레이크 정책", this);
    brakeGroup->setStyleSheet(groupStyle);
    auto *brakeLayout = new QFormLayout(brakeGroup);

    m_autoBreakStopCheck = new QCheckBox("정지 시 자동 브레이크", this);
    m_autoBreakStopCheck->setStyleSheet(checkStyle);
    brakeLayout->addRow(m_autoBreakStopCheck);

    m_autoBreakErrorCheck = new QCheckBox("에러 시 자동 브레이크", this);
    m_autoBreakErrorCheck->setStyleSheet(checkStyle);
    brakeLayout->addRow(m_autoBreakErrorCheck);

    m_brakeDelaySpin = new QDoubleSpinBox(this);
    m_brakeDelaySpin->setRange(0, 10000);
    m_brakeDelaySpin->setSuffix(" ms");
    m_brakeDelaySpin->setStyleSheet(spinStyle);
    brakeLayout->addRow("브레이크 지연:", m_brakeDelaySpin);
    contentLayout->addWidget(brakeGroup);

    // 4. 에러 대응 정책
    auto *errorGroup = new QGroupBox("에러 대응 정책", this);
    errorGroup->setStyleSheet(groupStyle);
    auto *errorLayout = new QFormLayout(errorGroup);

    m_autoStopErrorCheck = new QCheckBox("에러 시 자동 정지", this);
    m_autoStopErrorCheck->setStyleSheet(checkStyle);
    errorLayout->addRow(m_autoStopErrorCheck);

    m_autoDisableFatalCheck = new QCheckBox("치명적 에러 시 모터 비활성화", this);
    m_autoDisableFatalCheck->setStyleSheet(checkStyle);
    errorLayout->addRow(m_autoDisableFatalCheck);

    m_retryCountSpin = new QSpinBox(this);
    m_retryCountSpin->setRange(0, 10);
    m_retryCountSpin->setStyleSheet(spinStyle);
    errorLayout->addRow("재시도 횟수:", m_retryCountSpin);

    m_retryDelaySpin = new QDoubleSpinBox(this);
    m_retryDelaySpin->setRange(0, 30000);
    m_retryDelaySpin->setSuffix(" ms");
    m_retryDelaySpin->setStyleSheet(spinStyle);
    errorLayout->addRow("재시도 간격:", m_retryDelaySpin);
    contentLayout->addWidget(errorGroup);

    // 5. 설정 잠금
    auto *lockGroup = new QGroupBox("설정 잠금", this);
    lockGroup->setStyleSheet(groupStyle);
    auto *lockLayout = new QFormLayout(lockGroup);

    m_lockCheck = new QCheckBox("설정 잠금 활성화", this);
    m_lockCheck->setStyleSheet(checkStyle);
    connect(m_lockCheck, &QCheckBox::toggled, this, &OperationSettingsPage::onLockToggle);
    lockLayout->addRow(m_lockCheck);

    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText("잠금 비밀번호");
    m_passwordEdit->setStyleSheet("QLineEdit { background: #333; color: #eee; border: 1px solid #555; padding: 4px; border-radius: 3px; }");
    lockLayout->addRow("비밀번호:", m_passwordEdit);
    contentLayout->addWidget(lockGroup);

    contentLayout->addStretch();
    scrollArea->setWidget(contentWidget);
    mainLayout->addWidget(scrollArea);

    // 하단 버튼
    auto *btnLayout = new QHBoxLayout();
    m_resetBtn = new QPushButton("기본값 복원", this);
    m_resetBtn->setStyleSheet(
        "QPushButton { background: #555; color: white; font-weight: bold; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background: #666; }"
    );
    connect(m_resetBtn, &QPushButton::clicked, this, &OperationSettingsPage::onResetDefaults);

    m_applyBtn = new QPushButton("적용", this);
    m_applyBtn->setStyleSheet(
        "QPushButton { background: #1565C0; color: white; font-weight: bold; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background: #1976D2; }"
    );
    connect(m_applyBtn, &QPushButton::clicked, this, &OperationSettingsPage::onApply);

    m_sendBtn = new QPushButton("엔진 전송", this);
    m_sendBtn->setStyleSheet(
        "QPushButton { background: #E65100; color: white; font-weight: bold; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background: #F57C00; }"
    );
    connect(m_sendBtn, &QPushButton::clicked, this, &OperationSettingsPage::onSendToEngine);

    btnLayout->addStretch();
    btnLayout->addWidget(m_resetBtn);
    btnLayout->addWidget(m_applyBtn);
    btnLayout->addWidget(m_sendBtn);
    mainLayout->addLayout(btnLayout);

    setStyleSheet("background-color: #1e1e1e;");
}

void OperationSettingsPage::loadSettingsToForm(const OperationSettings &settings)
{
    m_controlModeCombo->setCurrentText(settings.defaultControlMode);
    m_maxVelocitySpin->setValue(settings.maxVelocity);
    m_maxAccelSpin->setValue(settings.maxAcceleration);
    m_maxDecelSpin->setValue(settings.maxDeceleration);
    m_autoBreakStopCheck->setChecked(settings.autoBreakOnStop);
    m_autoBreakErrorCheck->setChecked(settings.autoBreakOnError);
    m_brakeDelaySpin->setValue(settings.brakeEngageDelay);
    m_autoStopErrorCheck->setChecked(settings.autoStopOnError);
    m_autoDisableFatalCheck->setChecked(settings.autoDisableOnFatal);
    m_retryCountSpin->setValue(settings.errorRetryCount);
    m_retryDelaySpin->setValue(settings.errorRetryDelay);
    m_lockCheck->setChecked(settings.settingsLocked);
    setFormEnabled(!settings.settingsLocked);
}

void OperationSettingsPage::setFormEnabled(bool enabled)
{
    m_controlModeCombo->setEnabled(enabled);
    m_maxVelocitySpin->setEnabled(enabled);
    m_maxAccelSpin->setEnabled(enabled);
    m_maxDecelSpin->setEnabled(enabled);
    m_autoBreakStopCheck->setEnabled(enabled);
    m_autoBreakErrorCheck->setEnabled(enabled);
    m_brakeDelaySpin->setEnabled(enabled);
    m_autoStopErrorCheck->setEnabled(enabled);
    m_autoDisableFatalCheck->setEnabled(enabled);
    m_retryCountSpin->setEnabled(enabled);
    m_retryDelaySpin->setEnabled(enabled);
    m_applyBtn->setEnabled(enabled);
    m_sendBtn->setEnabled(enabled);
}

void OperationSettingsPage::onApply()
{
    m_settings.defaultControlMode = m_controlModeCombo->currentText();
    m_settings.maxVelocity = m_maxVelocitySpin->value();
    m_settings.maxAcceleration = m_maxAccelSpin->value();
    m_settings.maxDeceleration = m_maxDecelSpin->value();
    m_settings.autoBreakOnStop = m_autoBreakStopCheck->isChecked();
    m_settings.autoBreakOnError = m_autoBreakErrorCheck->isChecked();
    m_settings.brakeEngageDelay = m_brakeDelaySpin->value();
    m_settings.autoStopOnError = m_autoStopErrorCheck->isChecked();
    m_settings.autoDisableOnFatal = m_autoDisableFatalCheck->isChecked();
    m_settings.errorRetryCount = m_retryCountSpin->value();
    m_settings.errorRetryDelay = m_retryDelaySpin->value();

    emit settingsChanged();
    QMessageBox::information(this, "적용", "운용 설정이 적용되었습니다.");
}

void OperationSettingsPage::onSendToEngine()
{
    onApply();
    if (m_engine) {
        m_engine->setOperationSettings(m_settings.toJson());
    }
}

void OperationSettingsPage::onLockToggle()
{
    if (m_lockCheck->isChecked()) {
        QString pw = m_passwordEdit->text().trimmed();
        if (pw.isEmpty()) {
            QMessageBox::warning(this, "경고", "비밀번호를 입력하세요.");
            m_lockCheck->setChecked(false);
            return;
        }
        m_settings.settingsLocked = true;
        m_settings.lockPassword = pw;
        setFormEnabled(false);
    } else {
        // 잠금 해제
        if (!m_settings.lockPassword.isEmpty()) {
            QString input = m_passwordEdit->text().trimmed();
            if (input != m_settings.lockPassword) {
                QMessageBox::warning(this, "경고", "비밀번호가 틀립니다.");
                m_lockCheck->setChecked(true);
                return;
            }
        }
        m_settings.settingsLocked = false;
        setFormEnabled(true);
    }
}

void OperationSettingsPage::onResetDefaults()
{
    m_settings = OperationSettings();
    loadSettingsToForm(m_settings);
    emit settingsChanged();
}
