#include "TimelineWidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <algorithm>

TimelineWidget::TimelineWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(200);
    setStyleSheet("background: #1a1a1a; border: 1px solid #444;");
}

void TimelineWidget::setPoints(const QVector<EditingPoint> &points)
{
    m_points = points;
    update();
}

void TimelineWidget::setDuration(double duration)
{
    m_duration = qMax(duration, 1.0);
    update();
}

void TimelineWidget::setCurrentTime(double time)
{
    m_currentTime = time;
    update();
}

void TimelineWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    int w = width();
    int h = height();
    int margin = 30;
    int graphHeight = (h - 2 * margin) / 2;

    painter.fillRect(rect(), QColor(26, 26, 26));
    painter.fillRect(margin, margin, w - 2 * margin, graphHeight, QColor(30, 30, 30));
    painter.fillRect(margin, margin + graphHeight, w - 2 * margin, graphHeight, QColor(30, 30, 30));

    painter.setPen(QColor(60, 60, 60));
    for (int i = 0; i <= 10; ++i) {
        int x = margin + (w - 2 * margin) * i / 10;
        painter.drawLine(x, margin, x, h - margin);
        painter.setPen(QColor(120, 120, 120));
        painter.drawText(x - 15, h - 5, QString::number(m_duration * i / 10, 'f', 1));
        painter.setPen(QColor(60, 60, 60));
    }

    painter.setPen(QPen(QColor(80, 80, 80), 2));
    painter.drawLine(margin, margin + graphHeight, w - margin, margin + graphHeight);

    if (m_points.isEmpty()) return;

    double minPos = m_points.first().position;
    double maxPos = m_points.first().position;
    for (const auto &pt : m_points) {
        minPos = qMin(minPos, pt.position);
        maxPos = qMax(maxPos, pt.position);
    }
    if (qFuzzyCompare(minPos, maxPos)) {
        minPos -= 1.0;
        maxPos += 1.0;
    }

    double minTorque = m_points.first().torque;
    double maxTorque = m_points.first().torque;
    for (const auto &pt : m_points) {
        minTorque = qMin(minTorque, pt.torque);
        maxTorque = qMax(maxTorque, pt.torque);
    }
    if (qAbs(maxTorque - minTorque) < 0.001) {
        minTorque = -10.0;
        maxTorque = 10.0;
    }

    auto timeToX = [&](double t) -> int { 
        if (m_duration <= 0.001) return margin;
        return static_cast<int>(margin + (w - 2 * margin) * qBound(0.0, t / m_duration, 1.0)); 
    };
    auto posToY = [&](double p) -> int { 
        double range = maxPos - minPos;
        double ratio = range > 0.001 ? ((p - minPos) / range) : 0.5;
        ratio = qBound(0.0, ratio, 1.0);
        return static_cast<int>(margin + graphHeight - graphHeight * ratio); 
    };
    auto torqueToY = [&](double t) -> int { 
        double range = maxTorque - minTorque;
        double ratio = range > 0.001 ? ((t - minTorque) / range) : 0.5;
        ratio = qBound(0.0, ratio, 1.0);
        return static_cast<int>(margin + graphHeight + graphHeight * (1.0 - ratio)); 
    };

    painter.setPen(QPen(QColor(33, 150, 243), 2));
    for (int i = 0; i < m_points.size() - 1; ++i) {
        int x1 = timeToX(m_points[i].absoluteTime);
        int y1 = posToY(m_points[i].position);
        int x2 = timeToX(m_points[i + 1].absoluteTime);
        int y2 = posToY(m_points[i + 1].position);
        painter.drawLine(x1, y1, x2, y2);
    }

    int torqueZeroY = torqueToY(0.0);
    painter.setPen(QPen(QColor(100, 100, 100), 1, Qt::DashLine));
    painter.drawLine(margin, torqueZeroY, w - margin, torqueZeroY);

    painter.setPen(QPen(QColor(255, 152, 0), 3));
    for (int i = 0; i < m_points.size() - 1; ++i) {
        int x1 = timeToX(m_points[i].absoluteTime);
        int y1 = torqueToY(m_points[i].torque);
        int x2 = timeToX(m_points[i + 1].absoluteTime);
        int y2 = torqueToY(m_points[i + 1].torque);
        painter.drawLine(x1, y1, x2, y2);
    }

    for (const auto &pt : m_points) {
        int x = timeToX(pt.absoluteTime);
        int y = posToY(pt.position);
        painter.setBrush(QColor(33, 150, 243));
        painter.setPen(QPen(Qt::white, 1));
        painter.drawEllipse(QPoint(x, y), 5, 5);
    }

    for (const auto &pt : m_points) {
        int x = timeToX(pt.absoluteTime);
        int y = torqueToY(pt.torque);
        painter.setBrush(QColor(255, 152, 0));
        painter.setPen(QPen(Qt::white, 2));
        painter.drawEllipse(QPoint(x, y), 6, 6);
    }

    painter.setPen(QColor(200, 200, 200));
    painter.setFont(QFont("Arial", 9));
    painter.drawText(margin + 5, margin + 15, "위치");
    painter.drawText(margin + 5, margin + graphHeight + 15, "토크");

    painter.setPen(QPen(QColor(244, 67, 54), 2, Qt::DashLine));
    int cx = timeToX(m_currentTime);
    painter.drawLine(cx, margin, cx, h - margin);
}

void TimelineWidget::mousePressEvent(QMouseEvent *event)
{
    int margin = 30;
    int w = width();
    double ratio = static_cast<double>(event->pos().x() - margin) / (w - 2 * margin);
    ratio = qBound(0.0, ratio, 1.0);
    emit timeClicked(ratio * m_duration);
}
