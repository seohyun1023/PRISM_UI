#ifndef MOTIONDATA_H
#define MOTIONDATA_H

#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <QVector>
#include <QMap>
#include <QDateTime>

// P2P 편집 포인트 구조체 (absoluteTime 포함)
struct EditingPoint {
    double absoluteTime = 0.0;  // 절대 시간 (초) - 도달 시간
    double position = 0.0;      // 위치 값
    double torque = 0.0;        // 토크 값

    QJsonObject toJson() const;
    static EditingPoint fromJson(const QJsonObject &json);
};

// MIDI 녹화 샘플
struct MidiSample {
    double timestamp = 0.0;     // 타임스탬프 (초)
    double analogValue = 0.0;   // 아날로그 값
    int channel = 0;            // MIDI 채널
    int layer = 0;              // 레이어 번호 (새 레이어 녹화 시 구분용)

    QJsonObject toJson() const;
    static MidiSample fromJson(const QJsonObject &json);
};

// 녹화 모드
enum class RecordingMode {
    MIDI = 0,
    P2P
};

// MIDI 녹화 방식
enum class MidiRecordMethod {
    NewLayer = 0,   // 새 레이어: 기존 데이터 유지, 새 레이어로 녹화
    Overwrite,      // 덮어쓰기: 기존 데이터 삭제 후 녹화
    Merge           // 병합: 기존 데이터와 합쳐서 녹화
};

// 녹화 세션
struct RecordingSession {
    QString sessionId;              // 세션 ID
    QString sessionName;            // 세션 이름
    RecordingMode mode = RecordingMode::P2P; // 녹화 모드
    QDateTime createdAt;            // 생성 시각
    double duration = 0.0;          // 총 시간 (초)
    int nextMidiLayer = 0;          // 다음 MIDI 레이어 번호

    // 축별 P2P 데이터: key = axisNumber (샘플링된 데이터 - 실행용)
    QMap<int, QVector<EditingPoint>> p2pData;
    
    // 축별 원본 P2P 포인트: key = axisNumber (사용자가 입력한 원본 포인트만 - 표시/편집용)
    QMap<int, QVector<EditingPoint>> originalP2PData;

    // 축별 MIDI 데이터: key = axisNumber
    QMap<int, QVector<MidiSample>> midiData;

    // 축별 사용 여부: key = axisNumber
    QMap<int, bool> axisEnabled;

    QJsonObject toJson() const;
    static RecordingSession fromJson(const QJsonObject &json);
};

// 모션 데이터 (편집 완료된 결과물)
struct MotionData {
    QString motionId;               // 모션 ID
    QString motionName;             // 모션 이름
    QString sourceSessionId;        // 소스 세션 ID
    QDateTime createdAt;            // 생성 시각
    double totalDuration = 0.0;     // 총 시간 (초)
    double speedMultiplier = 1.0;   // 속도 배율

    // 축별 편집 포인트: key = axisNumber
    QMap<int, QVector<EditingPoint>> axisMotions;

    // 축별 사용 여부
    QMap<int, bool> axisEnabled;

    QJsonObject toJson() const;
    static MotionData fromJson(const QJsonObject &json);

    // 선형 보간으로 특정 시간의 위치 계산
    static double interpolatePosition(const QVector<EditingPoint> &points, double time);
};

// 세션 관리자
class SessionManager {
public:
    QString createSession(const QString &name, RecordingMode mode);
    QString duplicateSession(const QString &sessionId, const QString &newName = QString());  // 세션 복제
    void removeSession(const QString &sessionId);
    RecordingSession* getSession(const QString &sessionId);
    const QVector<RecordingSession>& allSessions() const;

    void addMotion(const MotionData &motion);
    void removeMotion(const QString &motionId);
    MotionData* getMotion(const QString &motionId);
    const QVector<MotionData>& allMotions() const;

    // 저장/불러오기
    QJsonObject toJson() const;
    void fromJson(const QJsonObject &json);

private:
    QVector<RecordingSession> m_sessions;
    QVector<MotionData> m_motions;
};

#endif // MOTIONDATA_H
