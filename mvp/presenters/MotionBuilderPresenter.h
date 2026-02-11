#ifndef MOTIONBUILDERPRESENTER_H
#define MOTIONBUILDERPRESENTER_H

#include <QString>
#include <QVector>
#include <QObject>

#include "../../core/MotionData.h"
#include "../../core/AxisConfig.h"
#include "../models/MotionBuilderModel.h"

class IMotionBuilderView;

/**
 * @class MotionBuilderPresenter
 * @brief View와 Model 간의 중개자 역할
 * 
 * View의 사용자 이벤트를 처리하고 Model을 업데이트합니다.
 * Model의 데이터 변화를 감지하여 View를 업데이트합니다.
 */
class MotionBuilderPresenter : public QObject
{
    Q_OBJECT

public:
    explicit MotionBuilderPresenter(MotionBuilderModel *model, IMotionBuilderView *view, QObject *parent = nullptr);
    ~MotionBuilderPresenter();

    // 초기화
    void setAxisModel(AxisConfigModel *model);
    void setSessionManager(SessionManager *sessionMgr);
    void loadSessionMotion(const QString &sessionId);

    // View -> Presenter (사용자 이벤트)
    void onSessionSelected(const QString &sessionId);
    void onAxisSelected(int axisNumber);
    void onAddPoint(int axisNumber, const EditingPoint &point);
    void onRemovePoint(int axisNumber, int index);
    void onUpdatePoint(int axisNumber, int index, const EditingPoint &point);
    void onSpeedChanged(double value);
    void onAxisEnableToggled(int axisNumber, bool enabled);
    void onExportMotion(const QString &motionName);
    void onPreviewMotion();
    void onMotionNameChanged(const QString &name);

signals:
    void motionCreated(const QString &motionId);
    void previewRequested(const MotionData &motion);
    void validationError(const QString &message);

private slots:
    void onModelMotionDataChanged();
    void onModelAxisPointsChanged(int axisNumber);
    void onModelMotionDurationChanged(double duration);

private:
    void updateViewWithModel();
    void updateViewAxisPoints(int axisNumber);
    void validateAndUpdateUI();

    MotionBuilderModel *m_model;
    IMotionBuilderView *m_view;
    AxisConfigModel *m_axisModel = nullptr;
    SessionManager *m_sessionMgr = nullptr;
};

#endif // MOTIONBUILDERPRESENTER_H
