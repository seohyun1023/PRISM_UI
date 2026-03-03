#include "MotionData.h"
#include <QUuid>
#include <algorithm>
#include <QJsonArray>

// EditingPoint
QJsonObject EditingPoint::toJson() const
{
    QJsonObject obj;
    obj["absoluteTime"] = absoluteTime;
    obj["position"] = position;
    obj["torque"] = torque;
    return obj;
}

EditingPoint EditingPoint::fromJson(const QJsonObject &json)
{
    EditingPoint pt;
    pt.absoluteTime = json["absoluteTime"].toDouble(0.0);
    pt.position = json["position"].toDouble(0.0);
    pt.torque = json["torque"].toDouble(0.0);
    return pt;
}

// MidiSample
QJsonObject MidiSample::toJson() const
{
    QJsonObject obj;
    obj["timestamp"] = timestamp;
    obj["analogValue"] = analogValue;
    obj["channel"] = channel;
    obj["layer"] = layer;
    return obj;
}

MidiSample MidiSample::fromJson(const QJsonObject &json)
{
    MidiSample s;
    s.timestamp = json["timestamp"].toDouble(0.0);
    s.analogValue = json["analogValue"].toDouble(0.0);
    s.channel = json["channel"].toInt(0);
    s.layer = json["layer"].toInt(0);
    return s;
}

// RecordingSession
QJsonObject RecordingSession::toJson() const
{
    QJsonObject obj;
    obj["sessionId"] = sessionId;
    obj["sessionName"] = sessionName;
    obj["mode"] = (mode == RecordingMode::MIDI) ? "MIDI" : "P2P";
    obj["createdAt"] = createdAt.toString(Qt::ISODate);
    obj["duration"] = duration;
    obj["nextMidiLayer"] = nextMidiLayer;

    // P2P data (샘플링된 데이터)
    QJsonObject p2pObj;
    for (auto it = p2pData.constBegin(); it != p2pData.constEnd(); ++it) {
        QJsonArray arr;
        for (const auto &pt : it.value())
            arr.append(pt.toJson());
        p2pObj[QString::number(it.key())] = arr;
    }
    obj["p2pData"] = p2pObj;
    
    // Original P2P data (원본 포인트)
    QJsonObject originalP2pObj;
    for (auto it = originalP2PData.constBegin(); it != originalP2PData.constEnd(); ++it) {
        QJsonArray arr;
        for (const auto &pt : it.value())
            arr.append(pt.toJson());
        originalP2pObj[QString::number(it.key())] = arr;
    }
    obj["originalP2PData"] = originalP2pObj;

    // MIDI data
    QJsonObject midiObj;
    for (auto it = midiData.constBegin(); it != midiData.constEnd(); ++it) {
        QJsonArray arr;
        for (const auto &s : it.value())
            arr.append(s.toJson());
        midiObj[QString::number(it.key())] = arr;
    }
    obj["midiData"] = midiObj;

    // Axis enabled
    QJsonObject enabledObj;
    for (auto it = axisEnabled.constBegin(); it != axisEnabled.constEnd(); ++it) {
        enabledObj[QString::number(it.key())] = it.value();
    }
    obj["axisEnabled"] = enabledObj;

    return obj;
}

RecordingSession RecordingSession::fromJson(const QJsonObject &json)
{
    RecordingSession session;
    session.sessionId = json["sessionId"].toString();
    session.sessionName = json["sessionName"].toString();
    session.mode = (json["mode"].toString() == "MIDI") ? RecordingMode::MIDI : RecordingMode::P2P;
    session.createdAt = QDateTime::fromString(json["createdAt"].toString(), Qt::ISODate);
    session.duration = json["duration"].toDouble(0.0);
    session.nextMidiLayer = json["nextMidiLayer"].toInt(0);

    QJsonObject p2pObj = json["p2pData"].toObject();
    for (auto it = p2pObj.constBegin(); it != p2pObj.constEnd(); ++it) {
        int axisNum = it.key().toInt();
        QJsonArray arr = it.value().toArray();
        QVector<EditingPoint> points;
        for (const auto &v : arr)
            points.append(EditingPoint::fromJson(v.toObject()));
        session.p2pData[axisNum] = points;
    }
    
    // Original P2P data (하위 호환성을 위해 없으면 빈 맵)
    QJsonObject originalP2pObj = json["originalP2PData"].toObject();
    for (auto it = originalP2pObj.constBegin(); it != originalP2pObj.constEnd(); ++it) {
        int axisNum = it.key().toInt();
        QJsonArray arr = it.value().toArray();
        QVector<EditingPoint> points;
        for (const auto &v : arr)
            points.append(EditingPoint::fromJson(v.toObject()));
        session.originalP2PData[axisNum] = points;
    }

    QJsonObject midiObj = json["midiData"].toObject();
    for (auto it = midiObj.constBegin(); it != midiObj.constEnd(); ++it) {
        int axisNum = it.key().toInt();
        QJsonArray arr = it.value().toArray();
        QVector<MidiSample> samples;
        for (const auto &v : arr)
            samples.append(MidiSample::fromJson(v.toObject()));
        session.midiData[axisNum] = samples;
    }

    QJsonObject enabledObj = json["axisEnabled"].toObject();
    for (auto it = enabledObj.constBegin(); it != enabledObj.constEnd(); ++it) {
        session.axisEnabled[it.key().toInt()] = it.value().toBool();
    }

    return session;
}

// MotionData
QJsonObject MotionData::toJson() const
{
    QJsonObject obj;
    obj["motionId"] = motionId;
    obj["motionName"] = motionName;
    obj["sourceSessionId"] = sourceSessionId;
    obj["createdAt"] = createdAt.toString(Qt::ISODate);
    obj["totalDuration"] = totalDuration;
    obj["speedMultiplier"] = speedMultiplier;

    QJsonObject motionsObj;
    for (auto it = axisMotions.constBegin(); it != axisMotions.constEnd(); ++it) {
        QJsonArray arr;
        for (const auto &pt : it.value())
            arr.append(pt.toJson());
        motionsObj[QString::number(it.key())] = arr;
    }
    obj["axisMotions"] = motionsObj;

    QJsonObject enabledObj;
    for (auto it = axisEnabled.constBegin(); it != axisEnabled.constEnd(); ++it) {
        enabledObj[QString::number(it.key())] = it.value();
    }
    obj["axisEnabled"] = enabledObj;

    return obj;
}

MotionData MotionData::fromJson(const QJsonObject &json)
{
    MotionData data;
    data.motionId = json["motionId"].toString();
    data.motionName = json["motionName"].toString();
    data.sourceSessionId = json["sourceSessionId"].toString();
    data.createdAt = QDateTime::fromString(json["createdAt"].toString(), Qt::ISODate);
    data.totalDuration = json["totalDuration"].toDouble(0.0);
    data.speedMultiplier = json["speedMultiplier"].toDouble(1.0);

    QJsonObject motionsObj = json["axisMotions"].toObject();
    for (auto it = motionsObj.constBegin(); it != motionsObj.constEnd(); ++it) {
        int axisNum = it.key().toInt();
        QJsonArray arr = it.value().toArray();
        QVector<EditingPoint> points;
        for (const auto &v : arr)
            points.append(EditingPoint::fromJson(v.toObject()));
        data.axisMotions[axisNum] = points;
    }

    QJsonObject enabledObj = json["axisEnabled"].toObject();
    for (auto it = enabledObj.constBegin(); it != enabledObj.constEnd(); ++it) {
        data.axisEnabled[it.key().toInt()] = it.value().toBool();
    }

    return data;
}

double MotionData::interpolatePosition(const QVector<EditingPoint> &points, double time)
{
    if (points.isEmpty())
        return 0.0;

    if (time <= points.first().absoluteTime)
        return points.first().position;

    if (time >= points.last().absoluteTime)
        return points.last().position;

    // 이전/다음 포인트 찾기
    for (int i = 0; i < points.size() - 1; ++i) {
        if (time >= points[i].absoluteTime && time <= points[i + 1].absoluteTime) {
            double t0 = points[i].absoluteTime;
            double t1 = points[i + 1].absoluteTime;
            double p0 = points[i].position;
            double p1 = points[i + 1].position;

            if (qFuzzyCompare(t0, t1))
                return p0;

            double ratio = (time - t0) / (t1 - t0);
            return p0 + ratio * (p1 - p0);
        }
    }

    return points.last().position;
}

// SessionManager
QString SessionManager::createSession(const QString &name, RecordingMode mode)
{
    RecordingSession session;
    session.sessionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    session.sessionName = name;
    session.mode = mode;
    session.createdAt = QDateTime::currentDateTime();
    m_sessions.append(session);
    return session.sessionId;
}

QString SessionManager::duplicateSession(const QString &sessionId, const QString &newName)
{
    // 원본 세션 찾기
    const RecordingSession *source = nullptr;
    for (const auto &s : m_sessions) {
        if (s.sessionId == sessionId) {
            source = &s;
            break;
        }
    }
    if (!source) return QString();

    // 깊은 복사 (새 ID, 새 이름, 새 시각)
    RecordingSession copy = *source;  // 구조체 전체 복사 (QMap, QVector 모두 deep copy)
    copy.sessionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    copy.sessionName = newName.isEmpty()
        ? QString("%1 (복사)").arg(source->sessionName)
        : newName;
    copy.createdAt = QDateTime::currentDateTime();

    m_sessions.append(copy);
    return copy.sessionId;
}

void SessionManager::removeSession(const QString &sessionId)
{
    for (int i = 0; i < m_sessions.size(); ++i) {
        if (m_sessions[i].sessionId == sessionId) {
            m_sessions.removeAt(i);
            return;
        }
    }
}

RecordingSession* SessionManager::getSession(const QString &sessionId)
{
    for (auto &session : m_sessions) {
        if (session.sessionId == sessionId)
            return &session;
    }
    return nullptr;
}

const QVector<RecordingSession>& SessionManager::allSessions() const
{
    return m_sessions;
}

void SessionManager::addMotion(const MotionData &motion)
{
    m_motions.append(motion);
}

void SessionManager::removeMotion(const QString &motionId)
{
    for (int i = 0; i < m_motions.size(); ++i) {
        if (m_motions[i].motionId == motionId) {
            m_motions.removeAt(i);
            return;
        }
    }
}

MotionData* SessionManager::getMotion(const QString &motionId)
{
    for (auto &motion : m_motions) {
        if (motion.motionId == motionId)
            return &motion;
    }
    return nullptr;
}

const QVector<MotionData>& SessionManager::allMotions() const
{
    return m_motions;
}

// SessionManager 저장/불러오기
QJsonObject SessionManager::toJson() const
{
    QJsonObject obj;
    
    // 세션 배열
    QJsonArray sessionsArray;
    for (const auto &session : m_sessions) {
        sessionsArray.append(session.toJson());
    }
    obj["sessions"] = sessionsArray;
    
    // 모션 배열
    QJsonArray motionsArray;
    for (const auto &motion : m_motions) {
        motionsArray.append(motion.toJson());
    }
    obj["motions"] = motionsArray;
    
    return obj;
}

void SessionManager::fromJson(const QJsonObject &json)
{
    m_sessions.clear();
    m_motions.clear();
    
    // 세션 불러오기
    QJsonArray sessionsArray = json["sessions"].toArray();
    for (const auto &value : sessionsArray) {
        m_sessions.append(RecordingSession::fromJson(value.toObject()));
    }
    
    // 모션 불러오기
    QJsonArray motionsArray = json["motions"].toArray();
    for (const auto &value : motionsArray) {
        m_motions.append(MotionData::fromJson(value.toObject()));
    }
}