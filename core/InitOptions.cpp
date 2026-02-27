#include "InitOptions.h"

QJsonObject InitOptions::toJson() const
{
    QJsonObject obj;
    obj["mode"] = static_cast<int>(mode);
    obj["communicationTimeoutMs"] = communicationTimeoutMs;
    obj["motorResponseTimeoutMs"] = motorResponseTimeoutMs;
    obj["brakeReleaseTimeoutMs"] = brakeReleaseTimeoutMs;
    obj["sensorCheckTimeoutMs"] = sensorCheckTimeoutMs;
    obj["homingTimeoutMs"] = homingTimeoutMs;
    obj["moveTimeoutMs"] = moveTimeoutMs;
    obj["enableRetry"] = enableRetry;
    obj["maxRetryCount"] = maxRetryCount;
    obj["retryDelayMs"] = retryDelayMs;
    obj["skipOnError"] = skipOnError;
    obj["stopOnCriticalError"] = stopOnCriticalError;
    obj["verifyAfterEachStep"] = verifyAfterEachStep;
    obj["autoDetectEncoderType"] = autoDetectEncoderType;
    obj["skipIfAlreadyInitialized"] = skipIfAlreadyInitialized;
    obj["showDetailedLog"] = showDetailedLog;
    obj["parallelBrakeRelease"] = parallelBrakeRelease;
    obj["parallelHoming"] = parallelHoming;
    obj["maxParallelAxes"] = maxParallelAxes;
    return obj;
}

InitOptions InitOptions::fromJson(const QJsonObject &json)
{
    InitOptions opts;
    opts.mode = static_cast<InitMode>(json["mode"].toInt(0));
    opts.communicationTimeoutMs = json["communicationTimeoutMs"].toInt(5000);
    opts.motorResponseTimeoutMs = json["motorResponseTimeoutMs"].toInt(3000);
    opts.brakeReleaseTimeoutMs = json["brakeReleaseTimeoutMs"].toInt(2000);
    opts.sensorCheckTimeoutMs = json["sensorCheckTimeoutMs"].toInt(2000);
    opts.homingTimeoutMs = json["homingTimeoutMs"].toInt(30000);
    opts.moveTimeoutMs = json["moveTimeoutMs"].toInt(30000);
    opts.enableRetry = json["enableRetry"].toBool(true);
    opts.maxRetryCount = json["maxRetryCount"].toInt(3);
    opts.retryDelayMs = json["retryDelayMs"].toInt(1000);
    opts.skipOnError = json["skipOnError"].toBool(false);
    opts.stopOnCriticalError = json["stopOnCriticalError"].toBool(true);
    opts.verifyAfterEachStep = json["verifyAfterEachStep"].toBool(true);
    opts.autoDetectEncoderType = json["autoDetectEncoderType"].toBool(true);
    opts.skipIfAlreadyInitialized = json["skipIfAlreadyInitialized"].toBool(false);
    opts.showDetailedLog = json["showDetailedLog"].toBool(true);
    opts.parallelBrakeRelease = json["parallelBrakeRelease"].toBool(false);
    opts.parallelHoming = json["parallelHoming"].toBool(false);
    opts.maxParallelAxes = json["maxParallelAxes"].toInt(3);
    return opts;
}

QString InitOptions::initModeToString(InitMode mode)
{
    switch (mode) {
    case InitMode::Sequential: return "순차 초기화";
    case InitMode::Parallel:   return "동시 초기화";
    case InitMode::Grouped:    return "그룹별 초기화";
    default:                   return "순차 초기화";
    }
}

InitMode InitOptions::initModeFromString(const QString &str)
{
    if (str == "순차 초기화" || str == "Sequential") return InitMode::Sequential;
    if (str == "동시 초기화" || str == "Parallel") return InitMode::Parallel;
    if (str == "그룹별 초기화" || str == "Grouped") return InitMode::Grouped;
    return InitMode::Sequential;
}

QString InitOptions::initStepToString(InitStep step)
{
    switch (step) {
    case InitStep::CommunicationCheck: return "통신연결 확인";
    case InitStep::MotorResponseCheck:  return "모터응답확인";
    case InitStep::BrakeRelease:       return "브레이크해제";
    case InitStep::SensorCheck:        return "센서 확인";
    case InitStep::Homing:               return "원점이동";
    case InitStep::MoveToInitial:       return "초기위치 이동";
    case InitStep::ForceInit:          return "강제 초기화";
    case InitStep::Ready:               return "READY상태";
    default:                            return "알 수 없음";
    }
}
