#include "Protocol.h"
#include <QUuid>

QByteArray ProtocolMessage::serialize() const
{
    QJsonObject msg;
    msg["type"] = typeToString(type);
    msg["requestId"] = requestId;
    msg["payload"] = payload;
    return QJsonDocument(msg).toJson(QJsonDocument::Compact) + "\n";
}

ProtocolMessage ProtocolMessage::deserialize(const QByteArray &data)
{
    ProtocolMessage msg;
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) return msg;

    QJsonObject obj = doc.object();
    msg.type = typeFromString(obj["type"].toString());
    msg.requestId = obj["requestId"].toString();
    msg.payload = obj["payload"].toObject();
    return msg;
}

QString ProtocolMessage::typeToString(MessageType type)
{
    switch (type) {
    case MessageType::CMD_SET_AXIS_CONFIG:        return "CMD_SET_AXIS_CONFIG";
    case MessageType::CMD_ENABLE_MOTOR:           return "CMD_ENABLE_MOTOR";
    case MessageType::CMD_DISABLE_MOTOR:          return "CMD_DISABLE_MOTOR";
    case MessageType::CMD_CHANGE_CONTROL_MODE:    return "CMD_CHANGE_CONTROL_MODE";
    case MessageType::CMD_MOVE_ABSOLUTE:          return "CMD_MOVE_ABSOLUTE";
    case MessageType::CMD_MOVE_RELATIVE:          return "CMD_MOVE_RELATIVE";
    case MessageType::CMD_SET_VELOCITY:           return "CMD_SET_VELOCITY";
    case MessageType::CMD_STOP:                   return "CMD_STOP";
    case MessageType::CMD_ESTOP:                  return "CMD_ESTOP";
    case MessageType::CMD_INIT_ALL:               return "CMD_INIT_ALL";
    case MessageType::CMD_INIT_AXIS:              return "CMD_INIT_AXIS";
    case MessageType::CMD_HOME_RETURN:            return "CMD_HOME_RETURN";
    case MessageType::CMD_ZERO_SET:               return "CMD_ZERO_SET";
    case MessageType::CMD_LIMIT_SEARCH:           return "CMD_LIMIT_SEARCH";
    case MessageType::CMD_SET_RANGE:              return "CMD_SET_RANGE";
    case MessageType::CMD_JOG_CW:                 return "CMD_JOG_CW";
    case MessageType::CMD_JOG_CCW:                return "CMD_JOG_CCW";
    case MessageType::CMD_JOG_STOP:               return "CMD_JOG_STOP";
    case MessageType::CMD_RECORDING_START:        return "CMD_RECORDING_START";
    case MessageType::CMD_RECORDING_STOP:         return "CMD_RECORDING_STOP";
    case MessageType::CMD_PLAYBACK_START:         return "CMD_PLAYBACK_START";
    case MessageType::CMD_PLAYBACK_STOP:          return "CMD_PLAYBACK_STOP";
    case MessageType::CMD_PREVIEW_START:          return "CMD_PREVIEW_START";
    case MessageType::CMD_PREVIEW_STOP:           return "CMD_PREVIEW_STOP";
    case MessageType::CMD_SET_OPERATION_SETTINGS: return "CMD_SET_OPERATION_SETTINGS";
    case MessageType::CMD_REQUEST_STATUS:         return "CMD_REQUEST_STATUS";
    case MessageType::EVT_MOTOR_STATE:            return "EVT_MOTOR_STATE";
    case MessageType::EVT_INIT_PROGRESS:          return "EVT_INIT_PROGRESS";
    case MessageType::EVT_INIT_COMPLETE:          return "EVT_INIT_COMPLETE";
    case MessageType::EVT_INIT_FAILED:            return "EVT_INIT_FAILED";
    case MessageType::EVT_ERROR:                  return "EVT_ERROR";
    case MessageType::EVT_RECORDING_DATA:         return "EVT_RECORDING_DATA";
    case MessageType::EVT_AXIS_META:              return "EVT_AXIS_META";
    case MessageType::EVT_CONNECTION_STATUS:      return "EVT_CONNECTION_STATUS";
    case MessageType::EVT_ACK:                    return "EVT_ACK";
    default:                                      return "UNKNOWN";
    }
}

MessageType ProtocolMessage::typeFromString(const QString &str)
{
    if (str == "CMD_SET_AXIS_CONFIG")        return MessageType::CMD_SET_AXIS_CONFIG;
    if (str == "CMD_ENABLE_MOTOR")           return MessageType::CMD_ENABLE_MOTOR;
    if (str == "CMD_DISABLE_MOTOR")          return MessageType::CMD_DISABLE_MOTOR;
    if (str == "CMD_CHANGE_CONTROL_MODE")    return MessageType::CMD_CHANGE_CONTROL_MODE;
    if (str == "CMD_MOVE_ABSOLUTE")          return MessageType::CMD_MOVE_ABSOLUTE;
    if (str == "CMD_MOVE_RELATIVE")          return MessageType::CMD_MOVE_RELATIVE;
    if (str == "CMD_SET_VELOCITY")           return MessageType::CMD_SET_VELOCITY;
    if (str == "CMD_STOP")                   return MessageType::CMD_STOP;
    if (str == "CMD_ESTOP")                  return MessageType::CMD_ESTOP;
    if (str == "CMD_INIT_ALL")               return MessageType::CMD_INIT_ALL;
    if (str == "CMD_INIT_AXIS")              return MessageType::CMD_INIT_AXIS;
    if (str == "CMD_HOME_RETURN")            return MessageType::CMD_HOME_RETURN;
    if (str == "CMD_ZERO_SET")               return MessageType::CMD_ZERO_SET;
    if (str == "CMD_LIMIT_SEARCH")           return MessageType::CMD_LIMIT_SEARCH;
    if (str == "CMD_SET_RANGE")              return MessageType::CMD_SET_RANGE;
    if (str == "CMD_JOG_CW")                 return MessageType::CMD_JOG_CW;
    if (str == "CMD_JOG_CCW")                return MessageType::CMD_JOG_CCW;
    if (str == "CMD_JOG_STOP")               return MessageType::CMD_JOG_STOP;
    if (str == "CMD_RECORDING_START")        return MessageType::CMD_RECORDING_START;
    if (str == "CMD_RECORDING_STOP")         return MessageType::CMD_RECORDING_STOP;
    if (str == "CMD_PLAYBACK_START")         return MessageType::CMD_PLAYBACK_START;
    if (str == "CMD_PLAYBACK_STOP")          return MessageType::CMD_PLAYBACK_STOP;
    if (str == "CMD_PREVIEW_START")          return MessageType::CMD_PREVIEW_START;
    if (str == "CMD_PREVIEW_STOP")           return MessageType::CMD_PREVIEW_STOP;
    if (str == "CMD_SET_OPERATION_SETTINGS") return MessageType::CMD_SET_OPERATION_SETTINGS;
    if (str == "CMD_REQUEST_STATUS")         return MessageType::CMD_REQUEST_STATUS;
    if (str == "EVT_MOTOR_STATE")            return MessageType::EVT_MOTOR_STATE;
    if (str == "EVT_INIT_PROGRESS")          return MessageType::EVT_INIT_PROGRESS;
    if (str == "EVT_INIT_COMPLETE")          return MessageType::EVT_INIT_COMPLETE;
    if (str == "EVT_INIT_FAILED")            return MessageType::EVT_INIT_FAILED;
    if (str == "EVT_ERROR")                  return MessageType::EVT_ERROR;
    if (str == "EVT_RECORDING_DATA")         return MessageType::EVT_RECORDING_DATA;
    if (str == "EVT_AXIS_META")              return MessageType::EVT_AXIS_META;
    if (str == "EVT_CONNECTION_STATUS")      return MessageType::EVT_CONNECTION_STATUS;
    if (str == "EVT_ACK")                    return MessageType::EVT_ACK;
    return MessageType::UNKNOWN;
}

// Protocol helper methods
QString Protocol::generateRequestId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
}

ProtocolMessage Protocol::createEnableMotor(int axisNumber)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_ENABLE_MOTOR;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    return msg;
}

ProtocolMessage Protocol::createDisableMotor(int axisNumber)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_DISABLE_MOTOR;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    return msg;
}

ProtocolMessage Protocol::createMoveAbsolute(int axisNumber, double position, double velocity)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_MOVE_ABSOLUTE;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    // 모터 각도는 소수점 둘째 자리까지만 사용
    msg.payload["position"] = qRound(position * 100.0) / 100.0;
    msg.payload["velocity"] = velocity;
    return msg;
}

ProtocolMessage Protocol::createMoveRelative(int axisNumber, double distance, double velocity)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_MOVE_RELATIVE;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    msg.payload["distance"] = distance;
    msg.payload["velocity"] = velocity;
    return msg;
}

ProtocolMessage Protocol::createStop(int axisNumber)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_STOP;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    return msg;
}

ProtocolMessage Protocol::createEStop()
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_ESTOP;
    msg.requestId = generateRequestId();
    return msg;
}

ProtocolMessage Protocol::createInitAll(const QJsonArray &sequence)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_INIT_ALL;
    msg.requestId = generateRequestId();
    msg.payload["sequence"] = sequence;
    return msg;
}

ProtocolMessage Protocol::createInitAxis(int axisNumber)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_INIT_AXIS;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    return msg;
}

ProtocolMessage Protocol::createHomeReturn(int axisNumber)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_HOME_RETURN;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    return msg;
}

ProtocolMessage Protocol::createZeroSet(int axisNumber)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_ZERO_SET;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    return msg;
}

ProtocolMessage Protocol::createSetRange(int axisNumber, double limitMin, double limitMax)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_SET_RANGE;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    msg.payload["limitMin"] = limitMin;
    msg.payload["limitMax"] = limitMax;
    return msg;
}

ProtocolMessage Protocol::createJogCW(int axisNumber, double velocity)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_JOG_CW;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    msg.payload["velocity"] = velocity;
    return msg;
}

ProtocolMessage Protocol::createJogCCW(int axisNumber, double velocity)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_JOG_CCW;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    msg.payload["velocity"] = velocity;
    return msg;
}

ProtocolMessage Protocol::createJogStop(int axisNumber)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_JOG_STOP;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    return msg;
}

ProtocolMessage Protocol::createRecordingStart(const QString &sessionId, const QString &mode)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_RECORDING_START;
    msg.requestId = generateRequestId();
    msg.payload["sessionId"] = sessionId;
    msg.payload["mode"] = mode;
    return msg;
}

ProtocolMessage Protocol::createRecordingStop(const QString &sessionId)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_RECORDING_STOP;
    msg.requestId = generateRequestId();
    msg.payload["sessionId"] = sessionId;
    return msg;
}

ProtocolMessage Protocol::createPlaybackStart(const QString &motionId)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_PLAYBACK_START;
    msg.requestId = generateRequestId();
    msg.payload["motionId"] = motionId;
    return msg;
}

ProtocolMessage Protocol::createPlaybackStop()
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_PLAYBACK_STOP;
    msg.requestId = generateRequestId();
    return msg;
}

ProtocolMessage Protocol::createRequestStatus()
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_REQUEST_STATUS;
    msg.requestId = generateRequestId();
    return msg;
}

ProtocolMessage Protocol::createChangeControlMode(int axisNumber, const QString &mode)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_CHANGE_CONTROL_MODE;
    msg.requestId = generateRequestId();
    msg.payload["axisNumber"] = axisNumber;
    msg.payload["mode"] = mode;
    return msg;
}

ProtocolMessage Protocol::createSetAxisConfig(const QJsonObject &axisConfigJson)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_SET_AXIS_CONFIG;
    msg.requestId = generateRequestId();
    msg.payload = axisConfigJson;
    return msg;
}

ProtocolMessage Protocol::createSetOperationSettings(const QJsonObject &settings)
{
    ProtocolMessage msg;
    msg.type = MessageType::CMD_SET_OPERATION_SETTINGS;
    msg.requestId = generateRequestId();
    msg.payload = settings;
    return msg;
}
