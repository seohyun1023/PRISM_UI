#ifndef ENGINECLIENT_H
#define ENGINECLIENT_H

#include <QObject>
#include <QLocalSocket>
#include <QTimer>
#include <QMap>
#include <functional>
#include <utility>

#include "Protocol.h"
#include "../core/MotorState.h"
#include "../core/ErrorInfo.h"
#include "../core/AxisConfig.h"
#include "../core/InitOptions.h"

// 엔진 연결 상태
enum class ConnectionState {
    Disconnected,
    Connecting,
    Connected,
    Error
};

// 시스템 상태
enum class SystemState {
    Idle,
    Initializing,
    Ready,
    Recording,
    Playing,
    Error,
    EStop
};

class EngineClient : public QObject
{
    Q_OBJECT

public:
    explicit EngineClient(QObject *parent = nullptr);
    ~EngineClient();

    // 연결 관리
    void connectToEngine(const QString &serverName = "PRISM_MCS_ENGINE");
    void disconnectFromEngine();
    ConnectionState connectionState() const;
    bool isConnected() const;

    // 시스템 상태
    SystemState systemState() const;

    // 명령 전송
    void sendMessage(const ProtocolMessage &msg);
    void enableMotor(int axisNumber);
    void disableMotor(int axisNumber);
    void moveAbsolute(int axisNumber, double position, double velocity);
    void moveAbsoluteInternal(int axisNumber, double position, double velocity);  // 내부용: 슬레이브 체크 없이 이동
    void moveRelative(int axisNumber, double distance, double velocity);
    void stop(int axisNumber);
    void emergencyStop();
    void initializeAll(const QJsonArray &sequence);
    void initializeAll(const QJsonArray &sequence, const InitOptions &options);
    void initializeAxis(int axisNumber);
    void initializeAxis(int axisNumber, const InitOptions &options);
    void forceInitializeAxis(int axisNumber);  // 강제 초기화: 현재 위치에서 바로 READY
    void homeReturn(int axisNumber);
    void zeroSet(int axisNumber);
    void setRange(int axisNumber, double limitMin, double limitMax);
    void jogCW(int axisNumber, double velocity);
    void jogCCW(int axisNumber, double velocity);
    void jogStop(int axisNumber);
    void startRecording(const QString &sessionId, const QString &mode);
    void stopRecording(const QString &sessionId);
    void startPlayback(const QString &motionId);
    void stopPlayback();
    void requestStatus();
    void changeControlMode(int axisNumber, const QString &mode);
    void setAxisConfig(const QJsonObject &config);
    void setOperationSettings(const QJsonObject &settings);

    // 모터 상태 접근
    MotorState getMotorState(int axisNumber) const;
    QMap<int, MotorState> allMotorStates() const;
    
    // UI에서 모터 위치가 변경되었을 때 EngineClient 내부 상태 동기화
    // (시그널 미발생 - 무한 루프 방지)
    void syncMotorPosition(int axisNumber, const MotorState &state);
    
    // 축 설정 모델 설정 (초기화 시 센서 정보 확인용)
    void setAxisConfigModel(AxisConfigModel *model);
    
    // 슬레이브 축 체크를 위한 콜백 함수 타입
    using SlaveAxisChecker = std::function<bool(int axisNumber)>;
    // 슬레이브 축 이동 시 마스터 축 번호와 위치를 계산하는 콜백
    // 반환값: (마스터 축 번호, 마스터 위치), 슬레이브가 아니면 (-1, 0.0)
    using SlaveToMasterCalculator = std::function<std::pair<int, double>(int slaveAxis, double slavePosition)>;
    void setSlaveAxisChecker(SlaveAxisChecker checker);
    void setSlaveToMasterCalculator(SlaveToMasterCalculator calculator);

signals:
    void connectionStateChanged(ConnectionState state);
    void systemStateChanged(SystemState state);
    void motorStateUpdated(int axisNumber, const MotorState &state);
    void initProgressUpdated(int axisNumber, int step, double progress);
    void initCompleted(int axisNumber);
    void initFailed(int axisNumber, const QString &reason);
    void errorReceived(const ErrorInfo &error);
    void recordingDataReceived(const QJsonObject &data);
    void axisMetaReceived(const QJsonObject &meta);
    void ackReceived(const QString &requestId, bool success, const QString &message);
    void messageReceived(const ProtocolMessage &msg);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onSocketError(QLocalSocket::LocalSocketError error);
    void onPollTimer();

private:
    void processMessage(const ProtocolMessage &msg);
    void setConnectionState(ConnectionState state);
    void setSystemState(SystemState state);
    void generateDummyMotorStates();  // UI 미리보기용 더미 데이터 생성

    // ============================================
    // UI 개발 모드: 가상 데이터 시뮬레이션
    // 추후 실제 장치 연결 시 이 섹션 전체를 삭제하세요
    // ============================================
    void simulateInitAll(const QJsonArray &sequence);
    void simulateInitAll(const QJsonArray &sequence, const InitOptions &options);
    void simulateInitAxis(int axisNumber);
    void simulateInitAxis(int axisNumber, const InitOptions &options);
    void simulateInitStep(int axisNumber, InitStep step, double progress);
    QTimer *m_simInitTimer;  // 초기화 시뮬레이션 타이머
    QJsonArray m_simInitSequence;  // 시뮬레이션할 초기화 시퀀스
    QMap<int, InitStep> m_simInitCurrentStep;  // 각 축의 현재 단계
    QMap<int, double> m_simInitProgress;  // 각 축의 현재 진행률
    QMap<int, InitOptions> m_simInitOptions;  // 각 축의 초기화 옵션
    QMap<int, bool> m_simInitSensorEnabled;  // 각 축의 센서 사용 여부
    QMap<int, int> m_simInitOrder;            // 각 축의 초기화 순서 (initOrder)
    QMap<int, double> m_simBrakeDelayMs;      // 각 축의 브레이크 지연 시간 (ms)
    QMap<int, qint64> m_simBrakeStartTime;    // 각 축의 브레이크 해제 시작 시간 (ms)
    
    // Homing(원점이동) 단계 이동 추적용
    QMap<int, double> m_simHomingStartPos;     // 원점이동 시작 위치
    QMap<int, double> m_simHomingTargetPos;    // 원점이동 목표 위치 (센서 원점)
    QMap<int, qint64> m_simHomingStartTime;    // 원점이동 시작 시간 (ms)
    QMap<int, bool> m_simHomingCommandSent;    // 원점이동 명령 전송 여부
    static constexpr double INIT_HOMING_DURATION_SEC = 3.0;  // 원점이동 소요 시간 (초)
    
    // MoveToInitial 단계 이동 추적용
    QMap<int, double> m_simMoveStartPos;      // 이동 시작 위치
    QMap<int, double> m_simMoveTargetPos;     // 이동 목표 위치 (초기 위치)
    QMap<int, qint64> m_simMoveStartTime;     // 이동 시작 시간 (ms)
    QMap<int, bool> m_simMoveCommandSent;     // moveAbsolute 명령 전송 여부
    static constexpr double INIT_MOVE_DURATION_SEC = 5.0;  // 초기화 이동 소요 시간 (초)
    
    // 초기화 옵션 및 에러 처리 (재시도/건너뛰기)
    InitOptions m_simGlobalOptions;                // 현재 시뮬레이션 전역 옵션
    QMap<int, int> m_simRetryCount;                // 각 축 재시도 횟수
    QMap<int, qint64> m_simRetryStartTime;         // 재시도 대기 시작 시간
    QMap<int, bool> m_simAxisSkipped;              // 축 건너뛰기 여부 (에러 건너뛰기)
    // ============================================

    QLocalSocket *m_socket;
    QTimer *m_pollTimer;
    QTimer *m_reconnectTimer;
    QByteArray m_readBuffer;

    ConnectionState m_connectionState = ConnectionState::Disconnected;
    SystemState m_systemState = SystemState::Idle;
    QMap<int, MotorState> m_motorStates;
    QString m_serverName;
    AxisConfigModel *m_axisConfigModel = nullptr;  // 축 설정 모델 (초기화 시 센서 정보 확인용)
    SlaveAxisChecker m_slaveAxisChecker;  // 슬레이브 축 체크 콜백
    SlaveToMasterCalculator m_slaveToMasterCalculator;  // 슬레이브 위치에서 마스터 위치 계산 콜백
};

#endif // ENGINECLIENT_H
