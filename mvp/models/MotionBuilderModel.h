#ifndef MOTIONBUILDERMODEL_H
#define MOTIONBUILDERMODEL_H

#include <QString>
#include <QVector>
#include <QMap>
#include <QDateTime>

#include "../../core/MotionData.h"
#include "../../core/AxisConfig.h"
#include "../../engine/EngineClient.h"

/**
 * @class MotionBuilderModel
 * @brief 모션 데이터 처리 및 비즈니스 로직 담당
 * 
 * Presenter에 의해 호출되며, UI와 무관한 순수 데이터 처리만 수행합니다.
 */
class MotionBuilderModel : public QObject
{
    Q_OBJECT

public:
    explicit MotionBuilderModel(QObject *parent = nullptr);

    // 데이터 조회
    MotionData getWorkingMotion() const;
    QVector<EditingPoint> getAxisPoints(int axisNumber) const;
    double getMotionDuration() const;
    bool isAxisEnabled(int axisNumber) const;
    QString getMotionName() const;
    QString getSourceSessionId() const;

    // 데이터 수정
    void setWorkingMotion(const MotionData &motion);
    void setAxisPoints(int axisNumber, const QVector<EditingPoint> &points);
    void addPoint(int axisNumber, const EditingPoint &point);
    void removePoint(int axisNumber, int index);
    void updatePoint(int axisNumber, int index, const EditingPoint &point);
    void setMotionName(const QString &name);
    void setSpeedMultiplier(double multiplier);
    void setAxisEnabled(int axisNumber, bool enabled);
    void setMotionDuration(double duration);

    // 유효성 검사
    bool isValidMotion() const;
    QString validateMotion() const;

    // 모션 생성
    MotionData buildMotion(const QString &name);

    // 포인트 정렬
    void sortPointsByTime(int axisNumber);

    // 통계
    double getMaximumTime() const;
    int getTotalPointCount() const;

signals:
    void motionDataChanged();
    void axisPointsChanged(int axisNumber);
    void motionDurationChanged(double duration);
    void validationStateChanged(bool isValid);

private:
    MotionData m_workingMotion;
};

#endif // MOTIONBUILDERMODEL_H
