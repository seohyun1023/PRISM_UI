#include "SystemStateManager.h"
#include <QJsonArray>

SystemStateManager::SystemStateManager(QObject *parent)
    : QObject(parent)
{
}

bool SystemStateManager::isAxisConfigComplete() const
{
    return m_axisConfigComplete;
}

bool SystemStateManager::isRangeConfigComplete() const
{
    return m_rangeConfigComplete;
}

bool SystemStateManager::isInitializationComplete() const
{
    return m_initComplete;
}

bool SystemStateManager::isReadyForRecording() const
{
    return m_axisConfigComplete && m_rangeConfigComplete && m_initComplete && !m_estopActive;
}

bool SystemStateManager::isReadyForMotionBuilder() const
{
    return isReadyForRecording();
}

bool SystemStateManager::canAccessPage(int pageIndex) const
{
    // 개발 모드일 때는 모든 페이지 접근 허용 (E-Stop 제외)
    if (m_developmentMode && !m_estopActive) {
        return true;
    }

    // E-Stop 시 모든 페이지 잠금 (설정 페이지 제외)
    if (m_estopActive && pageIndex != PAGE_AXIS_CONFIG && pageIndex != PAGE_OPERATION_SETTINGS)
        return false;

    switch (pageIndex) {
    case PAGE_AXIS_CONFIG:
        return true; // 항상 접근 가능
    case PAGE_RANGE_LIMIT:
        return m_axisConfigComplete;
    case PAGE_INITIALIZATION:
        return m_axisConfigComplete && m_rangeConfigComplete;
    case PAGE_RECORDING_HUB:
        return isReadyForRecording();
    case PAGE_MOTION_BUILDER:
        return isReadyForMotionBuilder();
    case PAGE_OPERATION_SETTINGS:
        return true; // 항상 접근 가능
    default:
        return false;
    }
}

void SystemStateManager::setAxisConfigComplete(bool complete)
{
    if (m_axisConfigComplete != complete) {
        m_axisConfigComplete = complete;
        emit pageAccessChanged();
    }
}

void SystemStateManager::setRangeConfigComplete(bool complete)
{
    if (m_rangeConfigComplete != complete) {
        m_rangeConfigComplete = complete;
        emit pageAccessChanged();
    }
}

void SystemStateManager::setInitializationComplete(bool complete)
{
    if (m_initComplete != complete) {
        m_initComplete = complete;
        emit pageAccessChanged();
    }
}

void SystemStateManager::setEStopActive(bool active)
{
    if (m_estopActive != active) {
        m_estopActive = active;
        emit estopStateChanged(active);
        emit pageAccessChanged();
    }
}

void SystemStateManager::setSystemState(SystemState state)
{
    if (m_systemState != state) {
        m_systemState = state;
        if (state == SystemState::EStop) {
            setEStopActive(true);
        }
        emit systemStateChanged(state);
    }
}

SystemState SystemStateManager::systemState() const
{
    return m_systemState;
}

bool SystemStateManager::isEStopActive() const
{
    return m_estopActive;
}

void SystemStateManager::markAxisRangeConfigured(int axisNumber)
{
    m_rangeConfiguredAxes.insert(axisNumber);
}

bool SystemStateManager::isAxisRangeConfigured(int axisNumber) const
{
    return m_rangeConfiguredAxes.contains(axisNumber);
}

bool SystemStateManager::allAxesRangeConfigured(const AxisConfigModel *model) const
{
    if (!model || model->count() == 0) return false;
    for (int i = 0; i < model->count(); ++i) {
        if (!m_rangeConfiguredAxes.contains(model->getAxis(i).axisNumber))
            return false;
    }
    return true;
}

void SystemStateManager::setDevelopmentMode(bool enabled)
{
    if (m_developmentMode != enabled) {
        m_developmentMode = enabled;
        emit pageAccessChanged();
    }
}

bool SystemStateManager::isDevelopmentMode() const
{
    return m_developmentMode;
}

// SystemStateManager 저장/불러오기
QJsonObject SystemStateManager::toJson() const
{
    QJsonObject obj;
    obj["axisConfigComplete"] = m_axisConfigComplete;
    obj["rangeConfigComplete"] = m_rangeConfigComplete;
    obj["initComplete"] = m_initComplete;
    obj["estopActive"] = m_estopActive;
    obj["developmentMode"] = m_developmentMode;
    obj["systemState"] = static_cast<int>(m_systemState);
    
    // 범위 설정된 축들
    QJsonArray axesArray;
    for (int axisNum : m_rangeConfiguredAxes) {
        axesArray.append(axisNum);
    }
    obj["rangeConfiguredAxes"] = axesArray;
    
    return obj;
}

void SystemStateManager::fromJson(const QJsonObject &json)
{
    m_axisConfigComplete = json["axisConfigComplete"].toBool(false);
    m_rangeConfigComplete = json["rangeConfigComplete"].toBool(false);
    m_initComplete = json["initComplete"].toBool(false);
    m_estopActive = json["estopActive"].toBool(false);
    m_developmentMode = json["developmentMode"].toBool(false);
    m_systemState = static_cast<SystemState>(json["systemState"].toInt(0));
    
    m_rangeConfiguredAxes.clear();
    QJsonArray axesArray = json["rangeConfiguredAxes"].toArray();
    for (const auto &value : axesArray) {
        m_rangeConfiguredAxes.insert(value.toInt());
    }
    
    // 상태 변경 시그널 발생
    emit pageAccessChanged();
    if (m_estopActive) {
        emit estopStateChanged(true);
    }
    emit systemStateChanged(m_systemState);
}