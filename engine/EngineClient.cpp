#include "EngineClient.h"
#include <QJsonDocument>
#include <QDateTime>
#include "../core/InitOptions.h"

EngineClient::EngineClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QLocalSocket(this))
    , m_pollTimer(new QTimer(this))
    , m_reconnectTimer(new QTimer(this))
    // ============================================
    // UI 개발 모드: 가상 데이터 시뮬레이션용 타이머
    // 추후 실제 장치 연결 시 이 줄을 삭제하세요
    // ============================================
    , m_simInitTimer(new QTimer(this))
    // ============================================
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

    // ============================================
    // UI 개발 모드: 초기화 시뮬레이션 타이머 연결
    // 추후 실제 장치 연결 시 이 블록을 삭제하세요
    // ============================================
    connect(m_simInitTimer, &QTimer::timeout, this, [this]() {
        // 각 축의 초기화 진행 상황 업데이트 (7단계 프로세스)
        // initOrder 기반 순차 초기화 + 통신확인/모터응답확인 동시 진행
        bool allCompleted = true;
        
        for (auto it = m_simInitSequence.begin(); it != m_simInitSequence.end(); ++it) {
            int axisNum = it->toInt();
            
            if (!m_simInitCurrentStep.contains(axisNum)) {
                m_simInitCurrentStep[axisNum] = InitStep::CommunicationCheck;
                m_simInitProgress[axisNum] = 0.0;
            }
            
            InitStep &currentStep = m_simInitCurrentStep[axisNum];
            double &progress = m_simInitProgress[axisNum];
            bool sensorEnabled = m_simInitSensorEnabled.value(axisNum, false);
            
            // 이미 완료된 축은 건너뛰기
            if (currentStep == InitStep::Ready) {
                continue;
            }
            
            allCompleted = false;
            
            // === initOrder 기반 순차 초기화 ===
            // 1,2단계(통신확인+모터응답확인)는 모든 축 동시 진행 (순서 제한 없음)
            // 3단계(브레이크해제) 이상부터 initOrder 순차 적용
            if (static_cast<int>(currentStep) >= static_cast<int>(InitStep::BrakeRelease)) {
                int myOrder = m_simInitOrder.value(axisNum, 0);
                bool canProceed = true;
                for (auto jt = m_simInitSequence.begin(); jt != m_simInitSequence.end(); ++jt) {
                    int otherAxis = jt->toInt();
                    if (otherAxis == axisNum) continue;
                    int otherOrder = m_simInitOrder.value(otherAxis, 0);
                    if (otherOrder < myOrder && 
                        m_simInitCurrentStep.value(otherAxis, InitStep::CommunicationCheck) != InitStep::Ready) {
                        canProceed = false;
                        break;
                    }
                }
                if (!canProceed) continue; // 이전 순서의 축 완료 대기
            }
            
            int currentStepNum = static_cast<int>(currentStep);
            
            // 진행률 증가 (MoveToInitial, BrakeRelease, ForceInit 단계는 시간 기반으로 별도 관리)
            if (currentStep != InitStep::MoveToInitial && currentStep != InitStep::BrakeRelease && currentStep != InitStep::ForceInit) {
                // 통신확인 + 모터응답확인은 동시 진행이므로 2배속
                if (currentStep == InitStep::CommunicationCheck) {
                    progress += 2.38; // 두 단계 동시 진행 → 2배속
                } else {
                    progress += 1.19;
                }
            }
            
            // === 단계별 진행 ===
            // 통신확인 + 모터응답확인 동시 진행: CommunicationCheck에서 바로 BrakeRelease로 이동
            if (currentStep == InitStep::CommunicationCheck) {
                if (progress >= 28.6) { // 통신확인+모터응답확인 동시 완료
                    currentStep = InitStep::BrakeRelease;
                    progress = 28.6;
                    // 브레이크 해제 시작 시간 기록
                    m_simBrakeStartTime[axisNum] = QDateTime::currentMSecsSinceEpoch();
                    emit initProgressUpdated(axisNum, static_cast<int>(InitStep::BrakeRelease), progress);
                }
            } else if (currentStep == InitStep::MotorResponseCheck) {
                // 동시 진행으로 인해 이 상태에 진입하지 않지만, 안전을 위해 처리
                currentStep = InitStep::BrakeRelease;
                progress = 28.6;
                // 브레이크 해제 시작 시간 기록
                m_simBrakeStartTime[axisNum] = QDateTime::currentMSecsSinceEpoch();
            } else if (currentStep == InitStep::BrakeRelease) {
                // 브레이크 해제 시작 시간이 없으면 기록
                if (!m_simBrakeStartTime.contains(axisNum)) {
                    m_simBrakeStartTime[axisNum] = QDateTime::currentMSecsSinceEpoch();
                }
                
                // 각 축의 브레이크 지연시간에 따라 대기
                double brakeDelayMs = m_simBrakeDelayMs.value(axisNum, 0.0);
                qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_simBrakeStartTime[axisNum];
                
                // 지연시간이 지났는지 확인
                if (elapsed >= static_cast<qint64>(brakeDelayMs)) {
                    // 브레이크 해제 완료, 다음 단계로 진행
                    if (sensorEnabled) {
                        currentStep = InitStep::SensorCheck;
                        progress = 42.9;
                    } else {
                        // 센서 미사용 시 센서확인과 원점이동 건너뛰기
                        currentStep = InitStep::MoveToInitial;
                        progress = 57.2;
                    }
                    emit initProgressUpdated(axisNum, currentStepNum, progress);
                } else {
                    // 지연시간 동안 진행률 업데이트 (28.6 ~ 42.9 사이)
                    double delayProgress = 28.6 + (14.3 * (elapsed / brakeDelayMs));
                    progress = qMin(delayProgress, 42.9);
                }
            } else if (currentStep == InitStep::SensorCheck) {
                if (progress >= 57.2) {
                    currentStep = InitStep::Homing;
                    progress = 57.2;
                    emit initProgressUpdated(axisNum, currentStepNum, progress);
                }
            } else if (currentStep == InitStep::Homing) {
                if (progress >= 71.5) {
                    currentStep = InitStep::MoveToInitial;
                    progress = 71.5;
                    emit initProgressUpdated(axisNum, currentStepNum, progress);
                }
            } else if (currentStep == InitStep::MoveToInitial) {
                // === MoveToInitial: 실제 모터에 moveAbsolute 명령 전송 ===
                // 최초 진입 시 한 번만 명령 전송
                if (!m_simMoveCommandSent.value(axisNum, false)) {
                    m_simMoveCommandSent[axisNum] = true;
                    m_simMoveStartTime[axisNum] = QDateTime::currentMSecsSinceEpoch();
                    
                    // 현재 위치 가져오기
                    double currentPos = m_motorStates.contains(axisNum) 
                        ? m_motorStates[axisNum].currentPosition : 0.0;
                    m_simMoveStartPos[axisNum] = currentPos;
                    
                    // AxisConfig에서 초기 위치(목표) 가져오기 (끝단 기준)
                    double targetPos = 0.0;
                    double gearRatio = 1.0;
                    if (m_axisConfigModel) {
                        for (int j = 0; j < m_axisConfigModel->count(); ++j) {
                            const auto &axis = m_axisConfigModel->getAxis(j);
                            if (axis.axisNumber == axisNum) {
                                targetPos = axis.initialPosition;
                                gearRatio = axis.gearRatio;
                                break;
                            }
                        }
                    }
                    m_simMoveTargetPos[axisNum] = targetPos;
                    
                    // 거리에 관계없이 5초에 도달하도록 속도 계산 (끝단 기준)
                    double distance = qAbs(targetPos - currentPos);
                    double velocity = (distance > 0.0001) 
                        ? (distance / INIT_MOVE_DURATION_SEC) : 1.0;
                    
                    // 실제 모터에 moveAbsolute 명령 전송 (끝단 각도 → 모터 각도 변환)
                    double motorTargetPos = targetPos * gearRatio;
                    double motorVelocity = velocity * gearRatio;
                    sendMessage(Protocol::createMoveAbsolute(axisNum, motorTargetPos, motorVelocity));
                    
                    // 모터 상태: 이동 시작
                    if (m_motorStates.contains(axisNum)) {
                        m_motorStates[axisNum].isMoving = true;
                        m_motorStates[axisNum].targetPosition = targetPos;
                        m_motorStates[axisNum].targetVelocity = velocity;
                        m_motorStates[axisNum].direction = (targetPos >= currentPos) 
                            ? MoveDirection::Forward : MoveDirection::Backward;
                        emit motorStateUpdated(axisNum, m_motorStates[axisNum]);
                    }
                }
                
                // 경과 시간 기반으로 위치 보간 (5초간)
                qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_simMoveStartTime[axisNum];
                double elapsedSec = elapsed / 1000.0;
                double t = qMin(elapsedSec / INIT_MOVE_DURATION_SEC, 1.0); // 0.0 ~ 1.0
                
                double startPos = m_simMoveStartPos[axisNum];
                double targetPos = m_simMoveTargetPos[axisNum];
                double interpolatedPos = startPos + (targetPos - startPos) * t;
                double currentVelocity = (t < 1.0) 
                    ? qAbs(targetPos - startPos) / INIT_MOVE_DURATION_SEC : 0.0;
                
                // 진행률: MoveToInitial 구간을 5초에 걸쳐 진행
                double moveStartProgress = sensorEnabled ? 71.5 : 57.2;
                double moveEndProgress = 85.8;
                progress = moveStartProgress + (moveEndProgress - moveStartProgress) * t;
                
                // 모터 상태 업데이트 (시뮬레이션)
                if (m_motorStates.contains(axisNum)) {
                    m_motorStates[axisNum].currentPosition = interpolatedPos;
                    m_motorStates[axisNum].currentVelocity = currentVelocity;
                    emit motorStateUpdated(axisNum, m_motorStates[axisNum]);
                }
                
                // 5초 경과 → 이동 완료, 강제 초기화 단계로
                if (t >= 1.0) {
                    currentStep = InitStep::ForceInit;
                    progress = 85.8;
                    
                    // 모터 상태를 초기 위치로 업데이트
                    MotorState mState;
                    mState.axisNumber = axisNum;
                    mState.currentPosition = targetPos;
                    mState.targetPosition = targetPos;
                    mState.currentVelocity = 0.0;
                    mState.currentTorque = 0.0;
                    mState.enabled = true;
                    mState.controlMode = ControlMode::Position;
                    mState.isMoving = false;
                    mState.direction = MoveDirection::None;
                    
                    m_motorStates[axisNum] = mState;
                    emit motorStateUpdated(axisNum, mState);
                    
                    emit initProgressUpdated(axisNum, static_cast<int>(InitStep::ForceInit), progress);
                }
            } else if (currentStep == InitStep::ForceInit) {
                // === 강제 초기화: 현재 위치에서 초기화만 수행 (이동 없음) ===
                // 최초 진입 시 한 번만 처리
                if (progress < 100.0) {
                    progress = 100.0;
                    
                    // 현재 위치 가져오기 (이동하지 않고 현재 위치 유지)
                    double currentPos = m_motorStates.contains(axisNum) 
                        ? m_motorStates[axisNum].currentPosition : 0.0;
                    
                    // 모터 상태를 현재 위치에서 초기화 완료 상태로 설정
                    MotorState mState;
                    mState.axisNumber = axisNum;
                    mState.currentPosition = currentPos;
                    mState.targetPosition = currentPos;
                    mState.currentVelocity = 0.0;
                    mState.currentTorque = 0.0;
                    mState.enabled = true;
                    mState.controlMode = ControlMode::Position;
                    mState.isMoving = false;
                    mState.direction = MoveDirection::None;
                    
                    m_motorStates[axisNum] = mState;
                    emit motorStateUpdated(axisNum, mState);
                    
                    emit initProgressUpdated(axisNum, static_cast<int>(InitStep::ForceInit), progress);
                }
                
                // 강제 초기화 완료 후 READY 상태로
                if (progress >= 100.0) {
                    currentStep = InitStep::Ready;
                    progress = 100.0;
                    
                    emit initProgressUpdated(axisNum, static_cast<int>(InitStep::Ready), 100.0);
                    emit initCompleted(axisNum);
                }
            }
            
            // 진행률 업데이트
            if (currentStep != InitStep::Ready) {
                emit initProgressUpdated(axisNum, currentStepNum, progress);
            }
        }
        
        // 모든 축 초기화 완료 시 타이머 정지
        if (allCompleted) {
            m_simInitTimer->stop();
            m_simInitSequence = QJsonArray();
            m_simInitCurrentStep.clear();
            m_simInitProgress.clear();
            m_simInitOptions.clear();
            m_simInitSensorEnabled.clear();
            m_simInitOrder.clear();
            m_simBrakeDelayMs.clear();
            m_simBrakeStartTime.clear();
            m_simMoveStartPos.clear();
            m_simMoveTargetPos.clear();
            m_simMoveStartTime.clear();
            m_simMoveCommandSent.clear();
        }
    });
    m_simInitTimer->setInterval(33); // 약 30fps로 부드럽게 업데이트
    // ============================================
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
    // 슬레이브 축인지 확인 (슬레이브는 마스터에 종속되어 있어 독립적으로 움직일 수 없음)
    if (m_slaveAxisChecker && m_slaveAxisChecker(axisNumber)) {
        // 슬레이브 축은 직접 이동할 수 없음 - 명령 차단
        qWarning() << QString("슬레이브 축 %1번은 마스터 축에 종속되어 있어 독립적으로 움직일 수 없습니다.").arg(axisNumber);
        return;
    }
    
    // 내부 메서드 호출 (슬레이브 체크 없이 이동)
    moveAbsoluteInternal(axisNumber, position, velocity);
}

void EngineClient::moveAbsoluteInternal(int axisNumber, double position, double velocity)
{
    // position은 끝단(출력축) 기준 각도이므로, 모터 각도로 변환
    double gearRatio = m_axisConfigModel ? m_axisConfigModel->getGearRatio(axisNumber) : 1.0;
    double motorPosition = position * gearRatio;
    // 속도도 감속비에 따라 변환 (끝단 속도 → 모터 속도)
    double motorVelocity = velocity * gearRatio;
    
    sendMessage(Protocol::createMoveAbsolute(axisNumber, motorPosition, motorVelocity));

    // ============================================
    // UI 개발 모드: 모터 위치를 즉시 업데이트 (시뮬레이션)
    // 실제 장치 연결 시 이 블록을 삭제하세요
    // (실제 모터는 엔진이 응답으로 위치를 보내줍니다)
    // 시뮬레이션에서는 끝단 기준 각도를 저장 (UI 표시용)
    // ============================================
    if (m_motorStates.contains(axisNumber)) {
        // 끝단 기준 각도 저장 (UI 표시용)
        double roundedPosition = qRound(position * 100.0) / 100.0;
        m_motorStates[axisNumber].currentPosition = roundedPosition;
        m_motorStates[axisNumber].targetPosition = roundedPosition;
        m_motorStates[axisNumber].currentVelocity = velocity; // 끝단 기준 속도
        m_motorStates[axisNumber].isMoving = false;
        emit motorStateUpdated(axisNumber, m_motorStates[axisNumber]);
    }
}

void EngineClient::moveRelative(int axisNumber, double distance, double velocity)
{
    // distance는 끝단(출력축) 기준이므로 모터 기준으로 변환
    double gearRatio = m_axisConfigModel ? m_axisConfigModel->getGearRatio(axisNumber) : 1.0;
    double motorDistance = distance * gearRatio;
    // 속도도 감속비에 따라 변환
    double motorVelocity = velocity * gearRatio;
    
    sendMessage(Protocol::createMoveRelative(axisNumber, motorDistance, motorVelocity));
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
    InitOptions defaultOptions;
    initializeAll(sequence, defaultOptions);
}

void EngineClient::initializeAll(const QJsonArray &sequence, const InitOptions &options)
{
    // ============================================
    // UI 개발 모드: 가상 초기화 시뮬레이션
    // 추후 실제 장치 연결 시 이 블록을 삭제하고
    // 아래 주석 처리된 실제 코드를 활성화하세요
    // ============================================
    simulateInitAll(sequence, options);
    setSystemState(SystemState::Initializing);
    // ============================================
    
    // 실제 장치 연결 시 아래 주석을 해제하세요
    // QJsonObject payload;
    // payload["sequence"] = sequence;
    // payload["options"] = options.toJson();
    // ProtocolMessage msg;
    // msg.type = MessageType::CMD_INIT_ALL;
    // msg.requestId = Protocol::generateRequestId();
    // msg.payload = payload;
    // sendMessage(msg);
    // setSystemState(SystemState::Initializing);
}

void EngineClient::initializeAxis(int axisNumber)
{
    InitOptions defaultOptions;
    initializeAxis(axisNumber, defaultOptions);
}

void EngineClient::initializeAxis(int axisNumber, const InitOptions &options)
{
    // ============================================
    // UI 개발 모드: 가상 초기화 시뮬레이션
    // 추후 실제 장치 연결 시 이 블록을 삭제하고
    // 아래 주석 처리된 실제 코드를 활성화하세요
    // ============================================
    simulateInitAxis(axisNumber, options);
    // ============================================
    
    // 실제 장치 연결 시 아래 주석을 해제하세요
    // QJsonObject payload;
    // payload["axisNumber"] = axisNumber;
    // payload["options"] = options.toJson();
    // ProtocolMessage msg;
    // msg.type = MessageType::CMD_INIT_AXIS;
    // msg.requestId = Protocol::generateRequestId();
    // msg.payload = payload;
    // sendMessage(msg);
}

void EngineClient::forceInitializeAxis(int axisNumber)
{
    // ============================================
    // UI 개발 모드: 강제 초기화 시뮬레이션
    // 현재 위치에서 바로 READY 상태로 설정
    // ============================================
    
    // 현재 위치 가져오기 (이동하지 않고 현재 위치 유지)
    double currentPos = m_motorStates.contains(axisNumber) 
        ? m_motorStates[axisNumber].currentPosition : 0.0;
    
    // 모터 상태를 현재 위치에서 READY 상태로 설정
    MotorState mState;
    mState.axisNumber = axisNumber;
    mState.currentPosition = currentPos;
    mState.targetPosition = currentPos;
    mState.currentVelocity = 0.0;
    mState.currentTorque = 0.0;
    mState.enabled = true;
    mState.controlMode = ControlMode::Position;
    mState.isMoving = false;
    mState.direction = MoveDirection::None;
    
    m_motorStates[axisNumber] = mState;
    emit motorStateUpdated(axisNumber, mState);
    
    // 강제 초기화 단계를 거치지 않고 바로 READY 상태로
    emit initProgressUpdated(axisNumber, static_cast<int>(InitStep::ForceInit), 100.0);
    emit initProgressUpdated(axisNumber, static_cast<int>(InitStep::Ready), 100.0);
    emit initCompleted(axisNumber);
    // ============================================
    
    // 실제 장치 연결 시 아래 주석을 해제하세요
    // QJsonObject payload;
    // payload["axisNumber"] = axisNumber;
    // payload["forceInit"] = true;
    // ProtocolMessage msg;
    // msg.type = MessageType::CMD_INIT_AXIS;
    // msg.requestId = Protocol::generateRequestId();
    // msg.payload = payload;
    // sendMessage(msg);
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
    // velocity는 끝단(출력축) 기준 속도이므로, 모터 속도로 변환
    double gearRatio = m_axisConfigModel ? m_axisConfigModel->getGearRatio(axisNumber) : 1.0;
    double motorVelocity = velocity * gearRatio;
    sendMessage(Protocol::createJogCW(axisNumber, motorVelocity));
}

void EngineClient::jogCCW(int axisNumber, double velocity)
{
    // velocity는 끝단(출력축) 기준 속도이므로, 모터 속도로 변환
    double gearRatio = m_axisConfigModel ? m_axisConfigModel->getGearRatio(axisNumber) : 1.0;
    double motorVelocity = velocity * gearRatio;
    sendMessage(Protocol::createJogCCW(axisNumber, motorVelocity));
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

void EngineClient::stopPlayback()
{
    sendMessage(Protocol::createPlaybackStop());
    setSystemState(SystemState::Ready);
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

void EngineClient::setSlaveAxisChecker(SlaveAxisChecker checker)
{
    m_slaveAxisChecker = checker;
}

void EngineClient::setSlaveToMasterCalculator(SlaveToMasterCalculator calculator)
{
    m_slaveToMasterCalculator = calculator;
}

void EngineClient::setAxisConfigModel(AxisConfigModel *model)
{
    m_axisConfigModel = model;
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
        // 엔진에서 받은 각도는 모터 각도이므로, 끝단(출력축) 각도로 변환
        double gearRatio = m_axisConfigModel ? m_axisConfigModel->getGearRatio(state.axisNumber) : 1.0;
        if (gearRatio > 0.0) {
            state.currentPosition = state.currentPosition / gearRatio;
            state.targetPosition = state.targetPosition / gearRatio;
            // 속도도 끝단 기준으로 변환
            state.currentVelocity = state.currentVelocity / gearRatio;
            state.targetVelocity = state.targetVelocity / gearRatio;
        }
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

// ============================================
// UI 개발 모드: 가상 데이터 시뮬레이션 함수들
// 추후 실제 장치 연결 시 이 섹션 전체를 삭제하세요
// ============================================
void EngineClient::simulateInitAll(const QJsonArray &sequence)
{
    InitOptions defaultOptions;
    simulateInitAll(sequence, defaultOptions);
}

void EngineClient::simulateInitAll(const QJsonArray &sequence, const InitOptions &options)
{
    if (sequence.isEmpty()) return;
    
    // 기존 시뮬레이션 정리
    m_simInitTimer->stop();
    m_simInitSequence = QJsonArray();
    m_simInitCurrentStep.clear();
    m_simInitProgress.clear();
    m_simInitOptions.clear();
    m_simInitSensorEnabled.clear();
    m_simInitOrder.clear();
    m_simBrakeDelayMs.clear();
    m_simBrakeStartTime.clear();
    m_simMoveStartPos.clear();
    m_simMoveTargetPos.clear();
    m_simMoveStartTime.clear();
    m_simMoveCommandSent.clear();
    
    // 새 시퀀스 설정
    m_simInitSequence = sequence;
    
    // 각 축 초기화 상태 설정
    for (const auto &val : sequence) {
        int axisNum = val.toInt();
        m_simInitCurrentStep[axisNum] = InitStep::CommunicationCheck;
        m_simInitProgress[axisNum] = 0.0;
        m_simInitOptions[axisNum] = options;
        
        // AxisConfig에서 센서 정보, 초기화 순서, 브레이크 지연시간 가져오기
        bool sensorEnabled = false;
        int initOrder = 0;
        double brakeDelayMs = 0.0;
        if (m_axisConfigModel) {
            for (int i = 0; i < m_axisConfigModel->count(); ++i) {
                const auto &axis = m_axisConfigModel->getAxis(i);
                if (axis.axisNumber == axisNum) {
                    sensorEnabled = axis.sensorEnabled;
                    initOrder = axis.initOrder;
                    brakeDelayMs = axis.brakeDelayMs;
                    break;
                }
            }
        }
        m_simInitSensorEnabled[axisNum] = sensorEnabled;
        m_simInitOrder[axisNum] = initOrder;
        m_simBrakeDelayMs[axisNum] = brakeDelayMs;
    }
    
    // 시뮬레이션 시작
    m_simInitTimer->start();
}

void EngineClient::simulateInitAxis(int axisNumber)
{
    InitOptions defaultOptions;
    simulateInitAxis(axisNumber, defaultOptions);
}

void EngineClient::simulateInitAxis(int axisNumber, const InitOptions &options)
{
    // 단일 축 초기화 시뮬레이션
    QJsonArray singleAxis;
    singleAxis.append(axisNumber);
    simulateInitAll(singleAxis, options);
}

void EngineClient::simulateInitStep(int axisNumber, InitStep step, double progress)
{
    // 각 단계별 진행률 업데이트
    int stepNumber = static_cast<int>(step);
    emit initProgressUpdated(axisNumber, stepNumber, progress);
}
// ============================================
