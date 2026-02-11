#ifndef IMOTIONBUILDERVIEW_H
#define IMOTIONBUILDERVIEW_H

#include <QString>
#include <QVector>
#include "../../core/MotionData.h"

/**
 * @class IMotionBuilderView
 * @brief MotionBuilder View의 인터페이스
 * 
 * Presenter가 View와 통신하기 위한 인터페이스입니다.
 * 이를 통해 View의 구현에 의존하지 않고 추상화된 방식으로 통신합니다.
 */
class IMotionBuilderView
{
public:
    virtual ~IMotionBuilderView() = default;

    // 데이터 업데이트
    virtual void updateSessionList(SessionManager *sessionMgr) = 0;
    virtual void updateAxisList(AxisConfigModel *model) = 0;
    virtual void updatePointTable(const QVector<EditingPoint> &points) = 0;
    virtual void updateTimeline(const QVector<EditingPoint> &points, double duration) = 0;
    virtual void updateAxisEnableCheckboxes(const MotionData &motion) = 0;
    virtual void updateDuration(double duration) = 0;

    // UI 상태 업데이트
    virtual void setMotionName(const QString &name) = 0;
    virtual void setExportButtonEnabled(bool enabled) = 0;
    virtual void setStatusText(const QString &text) = 0;
    virtual void showValidationError(const QString &message) = 0;

    // 사용자 입력 조회
    virtual QString getMotionName() const = 0;
};

#endif // IMOTIONBUILDERVIEW_H
