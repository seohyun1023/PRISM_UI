#ifndef SYSTEMSTATEMANAGER_H
#define SYSTEMSTATEMANAGER_H

#include <QObject>
#include <QSet>
#include <QJsonObject>
#include "../engine/EngineClient.h"
#include "AxisConfig.h"

// 페이지 인덱스
enum PageIndex {
    PAGE_AXIS_CONFIG = 0,
    PAGE_RANGE_LIMIT,
    PAGE_INITIALIZATION,
    PAGE_RECORDING_HUB,
    PAGE_MOTION_BUILDER,
    PAGE_OPERATION_SETTINGS,
    PAGE_COUNT
};

class SystemStateManager : public QObject
{
    Q_OBJECT

public:
    explicit SystemStateManager(QObject *parent = nullptr);

    // 단계 완료 여부
    bool isAxisConfigComplete() const;
    bool isRangeConfigComplete() const;
    bool isInitializationComplete() const;
    bool isReadyForRecording() const;
    bool isReadyForMotionBuilder() const;

    // 페이지 접근 가능 여부
    bool canAccessPage(int pageIndex) const;

    // 상태 설정
    void setAxisConfigComplete(bool complete);
    void setRangeConfigComplete(bool complete);
    void setInitializationComplete(bool complete);
    void setEStopActive(bool active);
    void setSystemState(SystemState state);

    SystemState systemState() const;
    bool isEStopActive() const;

    // 축별 레인지 설정 추적
    void markAxisRangeConfigured(int axisNumber);
    bool isAxisRangeConfigured(int axisNumber) const;
    bool allAxesRangeConfigured(const AxisConfigModel *model) const;

    // 개발 모드 (모든 페이지 접근 허용)
    void setDevelopmentMode(bool enabled);
    bool isDevelopmentMode() const;

    // 저장/불러오기
    QJsonObject toJson() const;
    void fromJson(const QJsonObject &json);

signals:
    void pageAccessChanged();
    void estopStateChanged(bool active);
    void systemStateChanged(SystemState state);

private:
    bool m_axisConfigComplete = false;
    bool m_rangeConfigComplete = false;
    bool m_initComplete = false;
    bool m_estopActive = false;
    bool m_developmentMode = false; // 개발 모드 플래그
    SystemState m_systemState = SystemState::Idle;
    QSet<int> m_rangeConfiguredAxes;
};

#endif // SYSTEMSTATEMANAGER_H
