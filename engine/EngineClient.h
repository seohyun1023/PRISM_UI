#ifndef ENGINECLIENT_H
#define ENGINECLIENT_H

#include <QObject>
#include <QLocalSocket>
#include <QTimer>
#include <QMap>

#include "Protocol.h"
#include "../core/MotorState.h"
#include "../core/ErrorInfo.h"
#include "../core/AxisConfig.h"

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
    void moveRelative(int axisNumber, double distance, double velocity);
    void stop(int axisNumber);
    void emergencyStop();
    void initializeAll(const QJsonArray &sequence);
    void initializeAxis(int axisNumber);
    void homeReturn(int axisNumber);
    void zeroSet(int axisNumber);
    void setRange(int axisNumber, double limitMin, double limitMax);
    void jogCW(int axisNumber, double velocity);
    void jogCCW(int axisNumber, double velocity);
    void jogStop(int axisNumber);
    void startRecording(const QString &sessionId, const QString &mode);
    void stopRecording(const QString &sessionId);
    void startPlayback(const QString &motionId);
    void requestStatus();
    void changeControlMode(int axisNumber, const QString &mode);
    void setAxisConfig(const QJsonObject &config);
    void setOperationSettings(const QJsonObject &settings);

    // 모터 상태 접근
    MotorState getMotorState(int axisNumber) const;
    QMap<int, MotorState> allMotorStates() const;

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

    QLocalSocket *m_socket;
    QTimer *m_pollTimer;
    QTimer *m_reconnectTimer;
    QByteArray m_readBuffer;

    ConnectionState m_connectionState = ConnectionState::Disconnected;
    SystemState m_systemState = SystemState::Idle;
    QMap<int, MotorState> m_motorStates;
    QString m_serverName;
};

#endif // ENGINECLIENT_H
