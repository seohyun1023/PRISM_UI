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
    obj["sensorDirection"] = sensorDirectionToString(sensorDirection);
    obj["controlMode"] = MotorState::controlModeToString(controlMode);
    obj["stopErrorLevel"] = stopErrorLevelToString(stopErrorLevel);
    obj["initOrder"] = initOrder;
    obj["allowedTorquePercent"] = allowedTorquePercent;
    obj["maxTorque"] = maxTorque;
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
    if (json.contains("sensorDirection")) {
        cfg.sensorDirection = sensorDirectionFromString(json["sensorDirection"].toString());
    } else {
        cfg.sensorDirection = SensorDirection::CW;  // 기본값
    }
    cfg.controlMode = MotorState::controlModeFromString(json["controlMode"].toString());
    // 호환성: 정수형이면 변환, 문자열이면 파싱
    if (json["stopErrorLevel"].isString()) {
        cfg.stopErrorLevel = stopErrorLevelFromString(json["stopErrorLevel"].toString());
    } else {
        int level = json["stopErrorLevel"].toInt(1); // 기본값: ResetOnRestart
        // 호환성: 기존 SoftStop(1)을 ResetOnRestart(1)로 매핑
        if (level == 1) {
            cfg.stopErrorLevel = StopErrorLevel::ResetOnRestart;
        } else if (level >= 0 && level <= 3) {
            cfg.stopErrorLevel = static_cast<StopErrorLevel>(level);
        } else {
            cfg.stopErrorLevel = StopErrorLevel::ResetOnRestart;
        }
    }
    cfg.initOrder = json["initOrder"].toInt(0);
    cfg.allowedTorquePercent = json["allowedTorquePercent"].toDouble(100.0);
    cfg.maxTorque = json["maxTorque"].toDouble(5.0);  // 기본값 5.0 Nm
    cfg.brakeDelayMs = json["brakeDelayMs"].toDouble(0.0);
    cfg.limitMin = json["limitMin"].toDouble(-90.0);
    cfg.limitMax = json["limitMax"].toDouble(90.0);
    cfg.initialPosition = json["initialPosition"].toDouble(0.0);
    cfg.rangeConfigured = json["rangeConfigured"].toBool(false);
    return cfg;
}

QString AxisConfig::motorTypeToString(MotorType type)
{
    switch (type) {
    case MotorType::ACServo: return "AC SERVO";
    case MotorType::RCServo: return "RC SERVO";
    case MotorType::BLDC:    return "BLDC";
    default:                 return "Unknown";
    }
}

MotorType AxisConfig::motorTypeFromString(const QString &str)
{
    if (str == "AC SERVO") return MotorType::ACServo;
    if (str == "RC SERVO") return MotorType::RCServo;
    if (str == "BLDC")     return MotorType::BLDC;
    // 기존 데이터 호환성
    if (str == "Stepper")  return MotorType::ACServo;
    if (str == "Servo")    return MotorType::RCServo;
    if (str == "Linear")   return MotorType::BLDC;
    return MotorType::Unknown;
}

QString AxisConfig::stopErrorLevelToString(StopErrorLevel level)
{
    switch (level) {
    case StopErrorLevel::HardLock:        return "하드락";
    case StopErrorLevel::ResetOnRestart:  return "재시작시 복구";
    case StopErrorLevel::IgnoreWithBrake: return "무시 (브레이크 제어)";
    case StopErrorLevel::AutoRetry:       return "자동 재시도";
    default:                              return "재시작시 복구";
    }
}

StopErrorLevel AxisConfig::stopErrorLevelFromString(const QString &str)
{
    if (str == "하드락" || str == "HardLock") return StopErrorLevel::HardLock;
    if (str == "재시작시 복구" || str == "ResetOnRestart") return StopErrorLevel::ResetOnRestart;
    if (str == "무시 (브레이크 제어)" || str == "IgnoreWithBrake") return StopErrorLevel::IgnoreWithBrake;
    if (str == "자동 재시도" || str == "AutoRetry") return StopErrorLevel::AutoRetry;
    return StopErrorLevel::ResetOnRestart; // 기본값
}

QString AxisConfig::stopErrorLevelDescription(StopErrorLevel level)
{
    switch (level) {
    case StopErrorLevel::HardLock:
        return "직접 풀 때까지, 전원 재시동 후에도 움직임 불가";
    case StopErrorLevel::ResetOnRestart:
        return "전원 재시동 시 자동 복구";
    case StopErrorLevel::IgnoreWithBrake:
        return "에러 무시하지만 브레이크는 제어";
    case StopErrorLevel::AutoRetry:
        return "일정 횟수 재시도 후 정지";
    default:
        return "";
    }
}

QString AxisConfig::sensorDirectionToString(SensorDirection dir)
{
    switch (dir) {
    case SensorDirection::CW:  return "CW";
    case SensorDirection::CCW: return "CCW";
    default:                   return "CW";
    }
}

SensorDirection AxisConfig::sensorDirectionFromString(const QString &str)
{
    if (str == "CW" || str == "cw" || str == "시계방향") return SensorDirection::CW;
    if (str == "CCW" || str == "ccw" || str == "반시계방향") return SensorDirection::CCW;
    return SensorDirection::CW;  // 기본값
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

const AxisConfig* AxisConfigModel::findAxisByNumber(int axisNumber) const
{
    for (const auto &axis : m_axes) {
        if (axis.axisNumber == axisNumber) {
            return &axis;
        }
    }
    return nullptr;
}

double AxisConfigModel::getGearRatio(int axisNumber) const
{
    const AxisConfig* axis = findAxisByNumber(axisNumber);
    return axis ? axis->gearRatio : 1.0;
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
