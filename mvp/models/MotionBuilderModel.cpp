#include "MotionBuilderModel.h"
#include <QUuid>
#include <algorithm>
#include <QDateTime>

MotionBuilderModel::MotionBuilderModel(QObject *parent)
    : QObject(parent)
{
}

MotionData MotionBuilderModel::getWorkingMotion() const
{
    return m_workingMotion;
}

QVector<EditingPoint> MotionBuilderModel::getAxisPoints(int axisNumber) const
{
    return m_workingMotion.axisMotions.value(axisNumber, {});
}

double MotionBuilderModel::getMotionDuration() const
{
    return m_workingMotion.totalDuration;
}

bool MotionBuilderModel::isAxisEnabled(int axisNumber) const
{
    return m_workingMotion.axisEnabled.value(axisNumber, true);
}

QString MotionBuilderModel::getMotionName() const
{
    return m_workingMotion.motionName;
}

QString MotionBuilderModel::getSourceSessionId() const
{
    return m_workingMotion.sourceSessionId;
}

void MotionBuilderModel::setWorkingMotion(const MotionData &motion)
{
    m_workingMotion = motion;
    emit motionDataChanged();
}

void MotionBuilderModel::setAxisPoints(int axisNumber, const QVector<EditingPoint> &points)
{
    m_workingMotion.axisMotions[axisNumber] = points;
    
    // 최대 시간 업데이트
    double maxTime = getMaximumTime();
    if (maxTime != m_workingMotion.totalDuration) {
        m_workingMotion.totalDuration = maxTime;
        emit motionDurationChanged(maxTime);
    }
    
    emit axisPointsChanged(axisNumber);
    emit motionDataChanged();
}

void MotionBuilderModel::addPoint(int axisNumber, const EditingPoint &point)
{
    auto &points = m_workingMotion.axisMotions[axisNumber];
    points.append(point);
    sortPointsByTime(axisNumber);
    
    double maxTime = getMaximumTime();
    if (maxTime > m_workingMotion.totalDuration) {
        m_workingMotion.totalDuration = maxTime;
        emit motionDurationChanged(maxTime);
    }
    
    emit axisPointsChanged(axisNumber);
    emit motionDataChanged();
}

void MotionBuilderModel::removePoint(int axisNumber, int index)
{
    auto &points = m_workingMotion.axisMotions[axisNumber];
    if (index >= 0 && index < points.size()) {
        points.removeAt(index);
        
        double maxTime = getMaximumTime();
        if (maxTime < m_workingMotion.totalDuration) {
            m_workingMotion.totalDuration = qMax(maxTime, 1.0);
            emit motionDurationChanged(m_workingMotion.totalDuration);
        }
        
        emit axisPointsChanged(axisNumber);
        emit motionDataChanged();
    }
}

void MotionBuilderModel::updatePoint(int axisNumber, int index, const EditingPoint &point)
{
    auto &points = m_workingMotion.axisMotions[axisNumber];
    if (index >= 0 && index < points.size()) {
        points[index] = point;
        sortPointsByTime(axisNumber);
        
        double maxTime = getMaximumTime();
        if (maxTime != m_workingMotion.totalDuration) {
            m_workingMotion.totalDuration = maxTime;
            emit motionDurationChanged(maxTime);
        }
        
        emit axisPointsChanged(axisNumber);
        emit motionDataChanged();
    }
}

void MotionBuilderModel::setMotionName(const QString &name)
{
    m_workingMotion.motionName = name;
    emit motionDataChanged();
}

void MotionBuilderModel::setSpeedMultiplier(double multiplier)
{
    m_workingMotion.speedMultiplier = multiplier;
    emit motionDataChanged();
}

void MotionBuilderModel::setAxisEnabled(int axisNumber, bool enabled)
{
    m_workingMotion.axisEnabled[axisNumber] = enabled;
    emit motionDataChanged();
}

void MotionBuilderModel::setMotionDuration(double duration)
{
    m_workingMotion.totalDuration = qMax(duration, 1.0);
    emit motionDurationChanged(duration);
    emit motionDataChanged();
}

bool MotionBuilderModel::isValidMotion() const
{
    return validateMotion().isEmpty();
}

QString MotionBuilderModel::validateMotion() const
{
    if (m_workingMotion.motionName.trimmed().isEmpty()) {
        return "모션 이름을 입력하세요.";
    }
    
    if (m_workingMotion.axisMotions.isEmpty()) {
        return "최소 하나의 축에 포인트를 추가하세요.";
    }
    
    for (const auto &points : m_workingMotion.axisMotions) {
        if (points.isEmpty()) {
            return "모든 축에 최소 하나의 포인트가 필요합니다.";
        }
    }
    
    return "";
}

MotionData MotionBuilderModel::buildMotion(const QString &name)
{
    MotionData result = m_workingMotion;
    result.motionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    result.motionName = name;
    result.createdAt = QDateTime::currentDateTime();
    result.totalDuration = getMaximumTime();
    
    return result;
}

void MotionBuilderModel::sortPointsByTime(int axisNumber)
{
    auto &points = m_workingMotion.axisMotions[axisNumber];
    std::sort(points.begin(), points.end(),
              [](const EditingPoint &a, const EditingPoint &b) {
                  return a.absoluteTime < b.absoluteTime;
              });
}

double MotionBuilderModel::getMaximumTime() const
{
    double maxTime = 0.0;
    for (const auto &points : m_workingMotion.axisMotions) {
        for (const auto &pt : points) {
            maxTime = qMax(maxTime, pt.absoluteTime);
        }
    }
    return qMax(maxTime, 1.0);
}

int MotionBuilderModel::getTotalPointCount() const
{
    int count = 0;
    for (const auto &points : m_workingMotion.axisMotions) {
        count += points.size();
    }
    return count;
}
