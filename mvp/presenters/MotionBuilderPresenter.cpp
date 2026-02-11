#include "MotionBuilderPresenter.h"
#include "../views/IMotionBuilderView.h"
#include <QMessageBox>

MotionBuilderPresenter::MotionBuilderPresenter(MotionBuilderModel *model, IMotionBuilderView *view, QObject *parent)
    : QObject(parent)
    , m_model(model)
    , m_view(view)
{
    if (!m_model || !m_view) {
        return;
    }

    // Model 신호에 연결
    connect(m_model, &MotionBuilderModel::motionDataChanged,
            this, &MotionBuilderPresenter::onModelMotionDataChanged);
    connect(m_model, &MotionBuilderModel::axisPointsChanged,
            this, &MotionBuilderPresenter::onModelAxisPointsChanged);
    connect(m_model, &MotionBuilderModel::motionDurationChanged,
            this, &MotionBuilderPresenter::onModelMotionDurationChanged);
}

MotionBuilderPresenter::~MotionBuilderPresenter()
{
}

void MotionBuilderPresenter::setAxisModel(AxisConfigModel *model)
{
    m_axisModel = model;
    if (m_view) {
        m_view->updateAxisList(m_axisModel);
    }
}

void MotionBuilderPresenter::setSessionManager(SessionManager *sessionMgr)
{
    m_sessionMgr = sessionMgr;
    if (m_view) {
        m_view->updateSessionList(m_sessionMgr);
    }
}

void MotionBuilderPresenter::loadSessionMotion(const QString &sessionId)
{
    if (!m_sessionMgr) return;

    auto *session = m_sessionMgr->getSession(sessionId);
    if (!session) return;

    MotionData motion;
    motion.sourceSessionId = sessionId;
    motion.totalDuration = session->duration;

    for (auto it = session->p2pData.constBegin(); it != session->p2pData.constEnd(); ++it) {
        motion.axisMotions[it.key()] = it.value();
    }
    for (auto it = session->axisEnabled.constBegin(); it != session->axisEnabled.constEnd(); ++it) {
        motion.axisEnabled[it.key()] = it.value();
    }

    m_model->setWorkingMotion(motion);
    updateViewWithModel();
}

void MotionBuilderPresenter::onSessionSelected(const QString &sessionId)
{
    loadSessionMotion(sessionId);
}

void MotionBuilderPresenter::onAxisSelected(int axisNumber)
{
    if (m_view) {
        m_view->updatePointTable(m_model->getAxisPoints(axisNumber));
        m_view->updateTimeline(m_model->getAxisPoints(axisNumber), m_model->getMotionDuration());
    }
}

void MotionBuilderPresenter::onAddPoint(int axisNumber, const EditingPoint &point)
{
    m_model->addPoint(axisNumber, point);
    validateAndUpdateUI();
}

void MotionBuilderPresenter::onRemovePoint(int axisNumber, int index)
{
    m_model->removePoint(axisNumber, index);
    validateAndUpdateUI();
}

void MotionBuilderPresenter::onUpdatePoint(int axisNumber, int index, const EditingPoint &point)
{
    m_model->updatePoint(axisNumber, index, point);
    validateAndUpdateUI();
}

void MotionBuilderPresenter::onSpeedChanged(double value)
{
    m_model->setSpeedMultiplier(value);
}

void MotionBuilderPresenter::onAxisEnableToggled(int axisNumber, bool enabled)
{
    m_model->setAxisEnabled(axisNumber, enabled);
}

void MotionBuilderPresenter::onExportMotion(const QString &motionName)
{
    m_model->setMotionName(motionName);

    QString error = m_model->validateMotion();
    if (!error.isEmpty()) {
        emit validationError(error);
        return;
    }

    MotionData motion = m_model->buildMotion(motionName);
    if (m_sessionMgr) {
        m_sessionMgr->addMotion(motion);
    }

    emit motionCreated(motion.motionId);
}

void MotionBuilderPresenter::onPreviewMotion()
{
    if (!m_model->getWorkingMotion().motionId.isEmpty()) {
        emit previewRequested(m_model->getWorkingMotion());
    }
}

void MotionBuilderPresenter::onMotionNameChanged(const QString &name)
{
    m_model->setMotionName(name);
    validateAndUpdateUI();
}

void MotionBuilderPresenter::onModelMotionDataChanged()
{
    updateViewWithModel();
}

void MotionBuilderPresenter::onModelAxisPointsChanged(int axisNumber)
{
    updateViewAxisPoints(axisNumber);
    validateAndUpdateUI();
}

void MotionBuilderPresenter::onModelMotionDurationChanged(double duration)
{
    if (m_view) {
        m_view->updateDuration(duration);
    }
}

void MotionBuilderPresenter::updateViewWithModel()
{
    if (!m_view) return;

    const auto &motion = m_model->getWorkingMotion();
    m_view->setMotionName(motion.motionName);
    m_view->updateTimeline(m_model->getAxisPoints(0), motion.totalDuration);
    m_view->updateAxisEnableCheckboxes(m_model->getWorkingMotion());

    validateAndUpdateUI();
}

void MotionBuilderPresenter::updateViewAxisPoints(int axisNumber)
{
    if (m_view) {
        m_view->updatePointTable(m_model->getAxisPoints(axisNumber));
        m_view->updateTimeline(m_model->getAxisPoints(axisNumber), m_model->getMotionDuration());
    }
}

void MotionBuilderPresenter::validateAndUpdateUI()
{
    if (m_view) {
        bool isValid = m_model->isValidMotion();
        m_view->setExportButtonEnabled(isValid);

        int pointCount = m_model->getTotalPointCount();
        m_view->setStatusText(QString("포인트: %1개").arg(pointCount));
    }
}
