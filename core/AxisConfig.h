#ifndef AXISCONFIG_H
#define AXISCONFIG_H

#include <QString>
#include <QJsonObject>
#include <QVector>
#include "MotorState.h"

// 모터 종류 열거형
enum class MotorType {
    ACServo = 0,
    RCServo,
    BLDC,
    Unknown
};

// 에러 제어 열거형
enum class StopErrorLevel {
    HardLock = 0,        // 하드락: 직접 풀 때까지, 전원 재시동 후에도 움직임 불가
    ResetOnRestart = 1,  // 재시작시 복구: 전원 재시동 시 자동 복구
    IgnoreWithBrake = 2, // 무시 (브레이크 제어): 에러 무시하지만 브레이크는 제어
    AutoRetry = 3        // 자동 재시도: 일정 횟수 재시도 후 정지
};

// 센서 방향 열거형
enum class SensorDirection {
    CW = 0,   // 시계방향 (Clockwise)
    CCW = 1   // 반시계방향 (Counter-Clockwise)
};

// 축 설정 데이터 모델
struct AxisConfig {
    QString axisName;           // 모터축 이름
    int axisNumber = -1;        // 축 번호
    MotorType motorType = MotorType::Unknown; // 모터 종류
    double gearRatio = 1.0;     // 감속비

    bool sensorEnabled = false;     // 센서 사용 유무
    SensorDirection sensorDirection = SensorDirection::CW;  // 센서 방향 (CW/CCW)
    ControlMode controlMode = ControlMode::Position;  // 제어 모드 (속도, 위치, 토크)
    StopErrorLevel stopErrorLevel = StopErrorLevel::ResetOnRestart;  // 에러 제어
    int initOrder = 0;              // 초기화 순서
    double allowedTorquePercent = 100.0;  // 허용 토크 퍼센트
    double maxTorque = 5.0;         // 모터 최대 토크 (Nm) - 허용 토크 계산 기준값
    double brakeDelayMs = 0.0;      // 브레이크 지연 시간 (ms)

    double limitMin = -90.0;        // 모터 리미트 점 (최소)
    double limitMax = 90.0;         // 모터 리미트 점 (최대)
    double initialPosition = 0.0;   // 초기 위치

    bool rangeConfigured = false;   // 레인지 설정 완료 여부

    QJsonObject toJson() const;
    static AxisConfig fromJson(const QJsonObject &json);

    static QString motorTypeToString(MotorType type);
    static MotorType motorTypeFromString(const QString &str);
    
    static QString stopErrorLevelToString(StopErrorLevel level);
    static StopErrorLevel stopErrorLevelFromString(const QString &str);
    static QString stopErrorLevelDescription(StopErrorLevel level);
    
    static QString sensorDirectionToString(SensorDirection dir);
    static SensorDirection sensorDirectionFromString(const QString &str);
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
    
    // axisNumber로 AxisConfig 찾기
    const AxisConfig* findAxisByNumber(int axisNumber) const;
    // axisNumber로 감속비 가져오기 (없으면 1.0 반환)
    double getGearRatio(int axisNumber) const;

    QJsonObject toJson() const;
    static AxisConfigModel fromJson(const QJsonObject &json);

private:
    QVector<AxisConfig> m_axes;
};

#endif // AXISCONFIG_H
