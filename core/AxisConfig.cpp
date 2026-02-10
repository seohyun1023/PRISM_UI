#include "AxisConfig.h"
#include <QJsonArray>

QJsonObject AxisConfig::toJson() const
{
    QJsonObject obj;
    obj["axisName"] = axisName;
    obj["axisNumber"] = axisNumber;
    obj["motorType"] = motorTypeToString(motorType);
    obj["gearRatio"] = gearRatio;
    obj["sensorEnabled"] = sensorEnabled;
    obj["controlMode"] = controlModeToString(controlMode);
    obj["stopErrorLevel"] = stopErrorLevel;
    obj["initOrder"] = initOrder;
    obj["allowedTorquePercent"] = allowedTorquePercent;
    obj["brakeDelayMs"] = brakeDelayMs;
    obj["limitMin"] = limitMin;
    obj["limitMax"] = limitMax;
    obj["initialPosition"] = initialPosition;
    obj["rangeConfigured"] = rangeConfigured;
    return obj;
}

AxisConfig AxisConfig::fromJson(const QJsonObject &json)
{
    AxisConfig cfg;
    cfg.axisName = json["axisName"].toString();
    cfg.axisNumber = json["axisNumber"].toInt(-1);
    cfg.motorType = motorTypeFromString(json["motorType"].toString());
    cfg.gearRatio = json["gearRatio"].toDouble(1.0);
    cfg.sensorEnabled = json["sensorEnabled"].toBool(false);
    cfg.controlMode = controlModeFromString(json["controlMode"].toString());
    cfg.stopErrorLevel = json["stopErrorLevel"].toInt(0);
    cfg.initOrder = json["initOrder"].toInt(0);
    cfg.allowedTorquePercent = json["allowedTorquePercent"].toDouble(100.0);
    cfg.brakeDelayMs = json["brakeDelayMs"].toDouble(0.0);
    cfg.limitMin = json["limitMin"].toDouble(0.0);
    cfg.limitMax = json["limitMax"].toDouble(0.0);
    cfg.initialPosition = json["initialPosition"].toDouble(0.0);
    cfg.rangeConfigured = json["rangeConfigured"].toBool(false);
    return cfg;
}

QString AxisConfig::motorTypeToString(MotorType type)
{
    switch (type) {
    case MotorType::Stepper: return "Stepper";
    case MotorType::Servo:   return "Servo";
    case MotorType::Linear:  return "Linear";
    default:                 return "Unknown";
    }
}

MotorType AxisConfig::motorTypeFromString(const QString &str)
{
    if (str == "Stepper") return MotorType::Stepper;
    if (str == "Servo")   return MotorType::Servo;
    if (str == "Linear")  return MotorType::Linear;
    return MotorType::Unknown;
}

QString AxisConfig::controlModeToString(ControlMode mode)
{
    switch (mode) {
    case ControlMode::Position: return "Position";
    case ControlMode::Velocity: return "Velocity";
    case ControlMode::Torque:   return "Torque";
    default:                    return "Position";
    }
}

ControlMode AxisConfig::controlModeFromString(const QString &str)
{
    if (str == "Position") return ControlMode::Position;
    if (str == "Velocity") return ControlMode::Velocity;
    if (str == "Torque")   return ControlMode::Torque;
    return ControlMode::Position;
}

// AxisConfigModel
void AxisConfigModel::addAxis(const AxisConfig &config)
{
    m_axes.append(config);
}

void AxisConfigModel::removeAxis(int index)
{
    if (index >= 0 && index < m_axes.size())
        m_axes.removeAt(index);
}

void AxisConfigModel::updateAxis(int index, const AxisConfig &config)
{
    if (index >= 0 && index < m_axes.size())
        m_axes[index] = config;
}

const AxisConfig& AxisConfigModel::getAxis(int index) const
{
    return m_axes.at(index);
}

int AxisConfigModel::count() const
{
    return m_axes.size();
}

const QVector<AxisConfig>& AxisConfigModel::allAxes() const
{
    return m_axes;
}

void AxisConfigModel::clear()
{
    m_axes.clear();
}

QJsonObject AxisConfigModel::toJson() const
{
    QJsonObject obj;
    QJsonArray arr;
    for (const auto &axis : m_axes) {
        arr.append(axis.toJson());
    }
    obj["axes"] = arr;
    return obj;
}

AxisConfigModel AxisConfigModel::fromJson(const QJsonObject &json)
{
    AxisConfigModel model;
    QJsonArray arr = json["axes"].toArray();
    for (const auto &val : arr) {
        model.addAxis(AxisConfig::fromJson(val.toObject()));
    }
    return model;
}
