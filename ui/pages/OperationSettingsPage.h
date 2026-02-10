#ifndef OPERATIONSETTINGSPAGE_H
#define OPERATIONSETTINGSPAGE_H

#include <QWidget>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>

#include "../../engine/EngineClient.h"

// 운용 설정 데이터
struct OperationSettings {
    // 기본 제어 모드
    QString defaultControlMode = "Position";

    // 속도/가감속 제한
    double maxVelocity = 100.0;
    double maxAcceleration = 50.0;
    double maxDeceleration = 50.0;

    // 브레이크 정책
    bool autoBreakOnStop = true;
    bool autoBreakOnError = true;
    double brakeEngageDelay = 100.0; // ms

    // 에러 대응 정책
    bool autoStopOnError = true;
    bool autoDisableOnFatal = true;
    int errorRetryCount = 3;
    double errorRetryDelay = 1000.0; // ms

    // 설정 잠금
    bool settingsLocked = false;
    QString lockPassword;

    QJsonObject toJson() const;
    static OperationSettings fromJson(const QJsonObject &json);
};

class OperationSettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit OperationSettingsPage(EngineClient *engine, QWidget *parent = nullptr);

    OperationSettings currentSettings() const;
    void setSettings(const OperationSettings &settings);

signals:
    void settingsChanged();

private slots:
    void onApply();
    void onSendToEngine();
    void onLockToggle();
    void onResetDefaults();

private:
    void setupUi();
    void loadSettingsToForm(const OperationSettings &settings);
    void setFormEnabled(bool enabled);

    EngineClient *m_engine;
    OperationSettings m_settings;

    // 제어 모드
    QComboBox *m_controlModeCombo;

    // 속도/가감속
    QDoubleSpinBox *m_maxVelocitySpin;
    QDoubleSpinBox *m_maxAccelSpin;
    QDoubleSpinBox *m_maxDecelSpin;

    // 브레이크 정책
    QCheckBox *m_autoBreakStopCheck;
    QCheckBox *m_autoBreakErrorCheck;
    QDoubleSpinBox *m_brakeDelaySpin;

    // 에러 대응
    QCheckBox *m_autoStopErrorCheck;
    QCheckBox *m_autoDisableFatalCheck;
    QSpinBox *m_retryCountSpin;
    QDoubleSpinBox *m_retryDelaySpin;

    // 잠금
    QCheckBox *m_lockCheck;
    QLineEdit *m_passwordEdit;

    QPushButton *m_applyBtn;
    QPushButton *m_sendBtn;
    QPushButton *m_resetBtn;
};

#endif // OPERATIONSETTINGSPAGE_H
