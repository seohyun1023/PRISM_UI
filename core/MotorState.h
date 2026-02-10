#ifndef MOTORSTATE_H
#define MOTORSTATE_H

#include <QString>
#include <QJsonObject>

// 제어 모드 열거형
enum class ControlMode {
    Position = 0,
    Velocity,
    Torque,
    Initialization,
    Idle,
    Unknown
};

// 이동 방향 열거형
enum class MoveDirection {
    None = 0,
    Forward,
    Backward
};

// 모터 실시간 상태 데이터
struct MotorState {
    int axisNumber = -1;            // 축 번호
    double currentPosition = 0.0;   // 현재 위치
    double currentVelocity = 0.0;   // 현재 속도
    double currentTorque = 0.0;    // 현재 토크
    bool enabled = false;           // 활성 상태 (Enable/Disable)
    ControlMode controlMode = ControlMode::Idle; // 제어 모드
    bool isMoving = false;          // 이동 중 여부
    MoveDirection direction = MoveDirection::None; // 방향 정보
    double targetPosition = 0.0;    // 목표 위치
    double targetVelocity = 0.0;    // 목표 속도

    QJsonObject toJson() const;
    static MotorState fromJson(const QJsonObject &json);

    static QString controlModeToString(ControlMode mode);
    static ControlMode controlModeFromString(const QString &str);
    static QString directionToString(MoveDirection dir);
    static MoveDirection directionFromString(const QString &str);
};

#endif // MOTORSTATE_H
