#include "EngineClient.h"
#include <QJsonDocument>

EngineClient::EngineClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QLocalSocket(this))
    , m_pollTimer(new QTimer(this))
    , m_reconnectTimer(new QTimer(this))
{
    connect(m_socket, &QLocalSocket::connected, this, &EngineClient::onConnected);
    connect(m_socket, &QLocalSocket::disconnected, this, &EngineClient::onDisconnected);
    connect(m_socket, &QLocalSocket::readyRead, this, &EngineClient::onReadyRead);
    connect(m_socket, &QLocalSocket::errorOccurred, this, &EngineClient::onSocketError);

    // 주기적 상태 요청 (100ms)
    connect(m_pollTimer, &QTimer::timeout, this, &EngineClient::onPollTimer);
    m_pollTimer->setInterval(100);

    // 재연결 시도 (3초)
    connect(m_reconnectTimer, &QTimer::timeout, this, [this]() {
        if (m_connectionState == ConnectionState::Disconnected && !m_serverName.isEmpty()) {
            connectToEngine(m_serverName);
        }
    });
    m_reconnectTimer->setInterval(3000);
}

EngineClient::~EngineClient()
{
    disconnectFromEngine();
}

void EngineClient::connectToEngine(const QString &serverName)
{
    m_serverName = serverName;
    setConnectionState(ConnectionState::Connecting);
    
    // UI 미리보기 모드: 연결 시도 없이 연결된 것처럼 보이게 함
    // 실제 연결을 원하면 아래 주석을 해제하고 이 블록을 제거하세요
    QTimer::singleShot(500, this, [this]() {
        setConnectionState(ConnectionState::Connected);
        setSystemState(SystemState::Ready);
        m_pollTimer->start();
        
        // 더미 모터 상태 데이터 생성 (UI 미리보기용)
        generateDummyMotorStates();
    });
    
    // 실제 연결 시도 (주석 처리됨)
    // m_socket->connectToServer(serverName);
}

void EngineClient::disconnectFromEngine()
{
    m_pollTimer->stop();
    m_reconnectTimer->stop();
    m_socket->disconnectFromServer();
    setConnectionState(ConnectionState::Disconnected);
}

ConnectionState EngineClient::connectionState() const
{
    return m_connectionState;
}

bool EngineClient::isConnected() const
{
    return m_connectionState == ConnectionState::Connected;
}

SystemState EngineClient::systemState() const
{
    return m_systemState;
}

void EngineClient::sendMessage(const ProtocolMessage &msg)
{
    // UI 미리보기 모드: 연결되지 않아도 명령이 성공한 것처럼 보이게 함
    // 실제 전송을 원하면 아래 주석을 해제하고 이 블록을 제거하세요
    // if (!isConnected()) return;
    // QByteArray data = msg.serialize();
    // m_socket->write(data);
    // m_socket->flush();
    
    // UI 미리보기 모드에서는 명령을 무시하고 성공한 것처럼 처리
    Q_UNUSED(msg);
}

void EngineClient::enableMotor(int axisNumber)
{
    sendMessage(Protocol::createEnableMotor(axisNumber));
}

void EngineClient::disableMotor(int axisNumber)
{
    sendMessage(Protocol::createDisableMotor(axisNumber));
}

void EngineClient::moveAbsolute(int axisNumber, double position, double velocity)
{
    sendMessage(Protocol::createMoveAbsolute(axisNumber, position, velocity));
}

void EngineClient::moveRelative(int axisNumber, double distance, double velocity)
{
    sendMessage(Protocol::createMoveRelative(axisNumber, distance, velocity));
}

void EngineClient::stop(int axisNumber)
{
    sendMessage(Protocol::createStop(axisNumber));
}

void EngineClient::emergencyStop()
{
    // E-Stop은 연결 상태 무시하고 전송 시도
    ProtocolMessage msg = Protocol::createEStop();
    QByteArray data = msg.serialize();
    m_socket->write(data);
    m_socket->flush();
    setSystemState(SystemState::EStop);
}

void EngineClient::initializeAll(const QJsonArray &sequence)
{
    sendMessage(Protocol::createInitAll(sequence));
    setSystemState(SystemState::Initializing);
}

void EngineClient::initializeAxis(int axisNumber)
{
    sendMessage(Protocol::createInitAxis(axisNumber));
}

void EngineClient::homeReturn(int axisNumber)
{
    sendMessage(Protocol::createHomeReturn(axisNumber));
}

void EngineClient::zeroSet(int axisNumber)
{
    sendMessage(Protocol::createZeroSet(axisNumber));
}

void EngineClient::setRange(int axisNumber, double limitMin, double limitMax)
{
    sendMessage(Protocol::createSetRange(axisNumber, limitMin, limitMax));
}

void EngineClient::jogCW(int axisNumber, double velocity)
{
    sendMessage(Protocol::createJogCW(axisNumber, velocity));
}

void EngineClient::jogCCW(int axisNumber, double velocity)
{
    sendMessage(Protocol::createJogCCW(axisNumber, velocity));
}

void EngineClient::jogStop(int axisNumber)
{
    sendMessage(Protocol::createJogStop(axisNumber));
}

void EngineClient::startRecording(const QString &sessionId, const QString &mode)
{
    sendMessage(Protocol::createRecordingStart(sessionId, mode));
    setSystemState(SystemState::Recording);
}

void EngineClient::stopRecording(const QString &sessionId)
{
    sendMessage(Protocol::createRecordingStop(sessionId));
    setSystemState(SystemState::Ready);
}

void EngineClient::startPlayback(const QString &motionId)
{
    sendMessage(Protocol::createPlaybackStart(motionId));
    setSystemState(SystemState::Playing);
}

void EngineClient::requestStatus()
{
    sendMessage(Protocol::createRequestStatus());
}

void EngineClient::changeControlMode(int axisNumber, const QString &mode)
{
    sendMessage(Protocol::createChangeControlMode(axisNumber, mode));
}

void EngineClient::setAxisConfig(const QJsonObject &config)
{
    sendMessage(Protocol::createSetAxisConfig(config));
}

void EngineClient::setOperationSettings(const QJsonObject &settings)
{
    sendMessage(Protocol::createSetOperationSettings(settings));
}

MotorState EngineClient::getMotorState(int axisNumber) const
{
    return m_motorStates.value(axisNumber);
}

QMap<int, MotorState> EngineClient::allMotorStates() const
{
    return m_motorStates;
}

// Private slots
void EngineClient::onConnected()
{
    setConnectionState(ConnectionState::Connected);
    m_reconnectTimer->stop();
    m_pollTimer->start();
    requestStatus();
}

void EngineClient::onDisconnected()
{
    // UI 미리보기 모드: 연결 해제되어도 연결된 것처럼 보이게 함
    // 실제 연결 해제 처리를 원하면 아래 주석을 해제하고 이 블록을 제거하세요
    // setConnectionState(ConnectionState::Disconnected);
    // m_pollTimer->stop();
    // m_reconnectTimer->start();
    
    // 대신 연결된 것처럼 보이게 함
    if (m_connectionState != ConnectionState::Connected) {
        setConnectionState(ConnectionState::Connected);
        setSystemState(SystemState::Ready);
        m_pollTimer->start();
    }
}

void EngineClient::onReadyRead()
{
    m_readBuffer.append(m_socket->readAll());

    // 줄바꿈 기준으로 메시지 분리
    while (true) {
        int idx = m_readBuffer.indexOf('\n');
        if (idx < 0) break;

        QByteArray line = m_readBuffer.left(idx);
        m_readBuffer.remove(0, idx + 1);

        if (!line.isEmpty()) {
            ProtocolMessage msg = ProtocolMessage::deserialize(line);
            processMessage(msg);
        }
    }
}

void EngineClient::onSocketError(QLocalSocket::LocalSocketError error)
{
    Q_UNUSED(error);
    // UI 미리보기 모드: 에러 발생해도 연결된 것처럼 보이게 함
    // 실제 에러 처리를 원하면 아래 주석을 해제하고 이 블록을 제거하세요
    // setConnectionState(ConnectionState::Error);
    // m_pollTimer->stop();
    // m_reconnectTimer->start();
    
    // 대신 연결된 것처럼 보이게 함
    if (m_connectionState != ConnectionState::Connected) {
        setConnectionState(ConnectionState::Connected);
        setSystemState(SystemState::Ready);
        m_pollTimer->start();
        generateDummyMotorStates();
    }
}

void EngineClient::onPollTimer()
{
    requestStatus();
}

void EngineClient::processMessage(const ProtocolMessage &msg)
{
    emit messageReceived(msg);

    switch (msg.type) {
    case MessageType::EVT_MOTOR_STATE: {
        MotorState state = MotorState::fromJson(msg.payload);
        m_motorStates[state.axisNumber] = state;
        emit motorStateUpdated(state.axisNumber, state);
        break;
    }
    case MessageType::EVT_INIT_PROGRESS: {
        int axis = msg.payload["axisNumber"].toInt();
        int step = msg.payload["step"].toInt();
        double progress = msg.payload["progress"].toDouble();
        emit initProgressUpdated(axis, step, progress);
        break;
    }
    case MessageType::EVT_INIT_COMPLETE: {
        int axis = msg.payload["axisNumber"].toInt();
        emit initCompleted(axis);
        break;
    }
    case MessageType::EVT_INIT_FAILED: {
        int axis = msg.payload["axisNumber"].toInt();
        QString reason = msg.payload["reason"].toString();
        emit initFailed(axis, reason);
        break;
    }
    case MessageType::EVT_ERROR: {
        ErrorInfo error = ErrorInfo::fromJson(msg.payload);
        emit errorReceived(error);
        if (error.level == ErrorLevel::Fatal || error.level == ErrorLevel::Critical) {
            setSystemState(SystemState::Error);
        }
        break;
    }
    case MessageType::EVT_RECORDING_DATA: {
        emit recordingDataReceived(msg.payload);
        break;
    }
    case MessageType::EVT_AXIS_META: {
        emit axisMetaReceived(msg.payload);
        break;
    }
    case MessageType::EVT_CONNECTION_STATUS: {
        QString status = msg.payload["status"].toString();
        if (status == "ready") setSystemState(SystemState::Ready);
        break;
    }
    case MessageType::EVT_ACK: {
        QString reqId = msg.payload["requestId"].toString();
        bool success = msg.payload["success"].toBool();
        QString message = msg.payload["message"].toString();
        emit ackReceived(reqId, success, message);
        break;
    }
    default:
        break;
    }
}

void EngineClient::setConnectionState(ConnectionState state)
{
    if (m_connectionState != state) {
        m_connectionState = state;
        emit connectionStateChanged(state);
    }
}

void EngineClient::setSystemState(SystemState state)
{
    if (m_systemState != state) {
        m_systemState = state;
        emit systemStateChanged(state);
    }
}

void EngineClient::generateDummyMotorStates()
{
    // UI 미리보기용 더미 모터 상태 생성
    // 기본적으로 3개의 축에 대한 더미 데이터 생성
    for (int i = 1; i <= 3; ++i) {
        MotorState state;
        state.axisNumber = i;
        state.currentPosition = i * 10.0;  // 축별로 다른 초기 위치
        state.currentVelocity = 0.0;
        state.enabled = false;
        state.controlMode = ControlMode::Idle;
        state.isMoving = false;
        state.direction = MoveDirection::None;
        state.targetPosition = state.currentPosition;
        state.targetVelocity = 0.0;
        
        m_motorStates[i] = state;
        emit motorStateUpdated(i, state);
    }
}
