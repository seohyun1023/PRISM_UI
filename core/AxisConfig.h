#ifndef AXISCONFIG_H
#define AXISCONFIG_H

#include <QString>
#include <QJsonObject>
#include <QVector>

// 모터 종류 열거형
enum class MotorType {
    Stepper = 0,
    Servo,
    Linear,
    Unknown
};

// 제어 모드 열거형
enum class ControlMode {
    Position = 0,  // 위치 제어
    Velocity,      // 속도 제어
    Torque         // 토크 제어
};

// 축 설정 데이터 모델
struct AxisConfig {
    QString axisName;           // 모터축 이름
    int axisNumber = -1;        // 축 번호
    MotorType motorType = MotorType::Unknown; // 모터 종류
    double gearRatio = 1.0;     // 감속비

    bool sensorEnabled = false;     // 센서 사용 유무
    ControlMode controlMode = ControlMode::Position;  // 제어 모드 (속도, 위치, 토크)
    int stopErrorLevel = 0;         // 정지 에러 레벨
    int initOrder = 0;              // 초기화 순서
    double allowedTorquePercent = 100.0;  // 허용 토크 퍼센트
    double brakeDelayMs = 0.0;      // 브레이크 지연 시간 (ms)

    double limitMin = 0.0;          // 모터 리미트 점 (최소)
    double limitMax = 0.0;          // 모터 리미트 점 (최대)
    double initialPosition = 0.0;   // 초기 위치

    bool rangeConfigured = false;   // 레인지 설정 완료 여부

    QJsonObject toJson() const;
    static AxisConfig fromJson(const QJsonObject &json);

    static QString motorTypeToString(MotorType type);
    static MotorType motorTypeFromString(const QString &str);
    
    static QString controlModeToString(ControlMode mode);
    static ControlMode controlModeFromString(const QString &str);
};

// 축 설정 리스트를 관리하는 모델
class AxisConfigModel {
public:
    void addAxis(const AxisConfig &config);
    void removeAxis(int index);
    void updateAxis(int index, const AxisConfig &config);
    const AxisConfig& getAxis(int index) const;
    int count() const;
    const QVector<AxisConfig>& allAxes() const;
    void clear();

    QJsonObject toJson() const;
    static AxisConfigModel fromJson(const QJsonObject &json);

private:
    QVector<AxisConfig> m_axes;
};

#endif // AXISCONFIG_H
