#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QString>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>

// 메시지 타입 열거형
enum class MessageType {
    // UI → Engine 명령
    CMD_SET_AXIS_CONFIG,        // 축 설정 전송
    CMD_ENABLE_MOTOR,           // 모터 활성화
    CMD_DISABLE_MOTOR,          // 모터 비활성화
    CMD_CHANGE_CONTROL_MODE,    // 제어 모드 변경
    CMD_MOVE_ABSOLUTE,          // 절대 위치 이동
    CMD_MOVE_RELATIVE,          // 상대 위치 이동
    CMD_SET_VELOCITY,           // 속도 설정
    CMD_STOP,                   // 정지
    CMD_ESTOP,                  // 긴급 정지
    CMD_INIT_ALL,               // 전체 초기화
    CMD_INIT_AXIS,              // 축별 초기화
    CMD_HOME_RETURN,            // 원점 복귀
    CMD_ZERO_SET,               // zero setting (현재 위치를 0으로 설정)
    CMD_LIMIT_SEARCH,           // 리미트 탐색
    CMD_SET_RANGE,              // 레인지 설정
    CMD_JOG_CW,                 // 조그운전 시계방향
    CMD_JOG_CCW,                // 조그운전 반시계방향
    CMD_JOG_STOP,               // 조그운전 정지
    CMD_RECORDING_START,        // 녹화 시작
    CMD_RECORDING_STOP,         // 녹화 정지
    CMD_PLAYBACK_START,         // 재생 시작
    CMD_PLAYBACK_STOP,          // 재생 정지
    CMD_PREVIEW_START,          // 미리보기 시작
    CMD_PREVIEW_STOP,           // 미리보기 정지
    CMD_SET_OPERATION_SETTINGS, // 운용 설정 전송
    CMD_REQUEST_STATUS,         // 상태 요청

    // Engine → UI 응답/이벤트
    EVT_MOTOR_STATE,            // 모터 상태 업데이트
    EVT_INIT_PROGRESS,          // 초기화 진행 상황
    EVT_INIT_COMPLETE,          // 초기화 완료
    EVT_INIT_FAILED,            // 초기화 실패
    EVT_ERROR,                  // 에러 발생
    EVT_RECORDING_DATA,         // 녹화 데이터 수신
    EVT_AXIS_META,              // 축 메타 정보 수신
    EVT_CONNECTION_STATUS,      // 연결 상태 변경
    EVT_ACK,                    // 명령 확인 응답

    UNKNOWN
};

// JSON 프로토콜 메시지
struct ProtocolMessage {
    MessageType type = MessageType::UNKNOWN;
    QString requestId;          // 요청 추적용 ID
    QJsonObject payload;        // 실제 데이터

    QByteArray serialize() const;
    static ProtocolMessage deserialize(const QByteArray &data);
    static QString typeToString(MessageType type);
    static MessageType typeFromString(const QString &str);
};

// 프로토콜 헬퍼 - 자주 사용하는 메시지 생성
class Protocol {
public:
    // UI → Engine 명령 생성
    static ProtocolMessage createEnableMotor(int axisNumber);
    static ProtocolMessage createDisableMotor(int axisNumber);
    static ProtocolMessage createMoveAbsolute(int axisNumber, double position, double velocity);
    static ProtocolMessage createMoveRelative(int axisNumber, double distance, double velocity);
    static ProtocolMessage createStop(int axisNumber);
    static ProtocolMessage createEStop();
    static ProtocolMessage createInitAll(const QJsonArray &sequence);
    static ProtocolMessage createInitAxis(int axisNumber);
    static ProtocolMessage createHomeReturn(int axisNumber);
    static ProtocolMessage createZeroSet(int axisNumber);
    static ProtocolMessage createSetRange(int axisNumber, double limitMin, double limitMax);
    static ProtocolMessage createJogCW(int axisNumber, double velocity);
    static ProtocolMessage createJogCCW(int axisNumber, double velocity);
    static ProtocolMessage createJogStop(int axisNumber);
    static ProtocolMessage createRecordingStart(const QString &sessionId, const QString &mode);
    static ProtocolMessage createRecordingStop(const QString &sessionId);
    static ProtocolMessage createPlaybackStart(const QString &motionId);
    static ProtocolMessage createPlaybackStop();
    static ProtocolMessage createRequestStatus();
    static ProtocolMessage createChangeControlMode(int axisNumber, const QString &mode);
    static ProtocolMessage createSetAxisConfig(const QJsonObject &axisConfigJson);
    static ProtocolMessage createSetOperationSettings(const QJsonObject &settings);

private:
    static QString generateRequestId();
};

#endif // PROTOCOL_H
