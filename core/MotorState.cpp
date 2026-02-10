#include "MotorState.h"

QJsonObject MotorState::toJson() const
{
    QJsonObject obj;
    obj["axisNumber"] = axisNumber;
    obj["currentPosition"] = currentPosition;
    obj["currentVelocity"] = currentVelocity;
    obj["currentTorque"] = currentTorque;
    obj["enabled"] = enabled;
    obj["controlMode"] = controlModeToString(controlMode);
    obj["isMoving"] = isMoving;
    obj["direction"] = directionToString(direction);
    obj["targetPosition"] = targetPosition;
    obj["targetVelocity"] = targetVelocity;
    return obj;
}

MotorState MotorState::fromJson(const QJsonObject &json)
{
    MotorState state;
    state.axisNumber = json["axisNumber"].toInt(-1);
    state.currentPosition = json["currentPosition"].toDouble(0.0);
    state.currentVelocity = json["currentVelocity"].toDouble(0.0);
    state.currentTorque = json["currentTorque"].toDouble(0.0);
    state.enabled = json["enabled"].toBool(false);
    state.controlMode = controlModeFromString(json["controlMode"].toString());
    state.isMoving = json["isMoving"].toBool(false);
    state.direction = directionFromString(json["direction"].toString());
    state.targetPosition = json["targetPosition"].toDouble(0.0);
    state.targetVelocity = json["targetVelocity"].toDouble(0.0);
    return state;
}

QString MotorState::controlModeToString(ControlMode mode)
{
    switch (mode) {
    case ControlMode::Position:       return "Position";
    case ControlMode::Velocity:       return "Velocity";
    case ControlMode::Torque:         return "Torque";
    case ControlMode::Initialization: return "Initialization";
    case ControlMode::Idle:           return "Idle";
    default:                          return "Unknown";
    }
}

ControlMode MotorState::controlModeFromString(const QString &str)
{
    if (str == "Position")       return ControlMode::Position;
    if (str == "Velocity")       return ControlMode::Velocity;
    if (str == "Torque")         return ControlMode::Torque;
    if (str == "Initialization") return ControlMode::Initialization;
    if (str == "Idle")           return ControlMode::Idle;
    return ControlMode::Unknown;
}

QString MotorState::directionToString(MoveDirection dir)
{
    switch (dir) {
    case MoveDirection::Forward:  return "Forward";
    case MoveDirection::Backward: return "Backward";
    default:                      return "None";
    }
}

MoveDirection MotorState::directionFromString(const QString &str)
{
    if (str == "Forward")  return MoveDirection::Forward;
    if (str == "Backward") return MoveDirection::Backward;
    return MoveDirection::None;
}
