#ifndef TIMELINEWIDGET_H
#define TIMELINEWIDGET_H

#include <QWidget>
#include <QVector>
#include "../../core/MotionData.h"

/**
 * @class TimelineWidget
 * @brief 모션 데이터를 시각화하는 타임라인 위젯
 * 
 * 위치와 토크 그래프를 함께 표시합니다.
 */
class TimelineWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TimelineWidget(QWidget *parent = nullptr);

    void setPoints(const QVector<EditingPoint> &points);
    void setDuration(double duration);
    void setCurrentTime(double time);

signals:
    void timeClicked(double time);
    void pointMoved(int index, double newTime, double newPos);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QVector<EditingPoint> m_points;
    double m_duration = 10.0;
    double m_currentTime = 0.0;
};

#endif // TIMELINEWIDGET_H
