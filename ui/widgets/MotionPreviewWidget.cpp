#include "MotionPreviewWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QtMath>
#include <QSet>
#include <algorithm>

// ── 기본 색상 팔레트 ──────────────────────────────
const QVector<QColor>& MotionPreviewWidget::defaultColors()
{
    static const QVector<QColor> colors = {
        QColor(33, 150, 243),   // Blue
        QColor(76, 175, 80),    // Green
        QColor(255, 152, 0),    // Orange
        QColor(244, 67, 54),    // Red
        QColor(156, 39, 176),   // Purple
        QColor(0, 188, 212),    // Cyan
        QColor(255, 235, 59),   // Yellow
        QColor(233, 30, 99),    // Pink
    };
    return colors;
}

QColor MotionPreviewWidget::nextColor() const
{
    const auto &colors = defaultColors();
    return colors[m_tracks.size() % colors.size()];
}

// ── 생성자 ─────────────────────────────────────────
MotionPreviewWidget::MotionPreviewWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(130);
    setMaximumHeight(180);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

// ── 녹화 시작/정지 ────────────────────────────────
void MotionPreviewWidget::startRecording(bool clearData)
{
    m_recording = true;
    m_elapsed = 0.0;
    if (clearData) {
        // 덮어쓰기: 기존 데이터 완전 초기화
        for (auto &track : m_tracks) {
            track.samples.clear();
        }
    }
    // clearData == false: 새 레이어/병합 — 기존 그래프 데이터 유지
    update();
}

void MotionPreviewWidget::stopRecording()
{
    m_recording = false;
    update();
}

// ── 실시간 데이터 추가 ────────────────────────────
void MotionPreviewWidget::addSample(int axisNumber, const QString &axisName, double position)
{
    if (!m_tracks.contains(axisNumber)) {
        AxisTrack track;
        track.name = axisName;
        track.color = nextColor();
        track.isP2PData = false;  // 실시간 녹화 데이터
        m_tracks[axisNumber] = track;
    }

    auto &track = m_tracks[axisNumber];
    if (track.name.isEmpty() || track.name != axisName) {
        track.name = axisName;
    }
    track.isP2PData = false;  // 실시간 녹화는 포인트 표시 안 함
    track.samples.append(qMakePair(m_elapsed, position));

    // 메모리 관리: 오래된 샘플 제거 (보이는 범위 + 여유 2초)
    double cutoff = m_elapsed - m_visibleDuration - 2.0;
    while (!track.samples.isEmpty() && track.samples.first().first < cutoff) {
        track.samples.removeFirst();
    }
}

void MotionPreviewWidget::setAxisInfo(int axisNumber, const QString &name, const QColor &color)
{
    if (!m_tracks.contains(axisNumber)) {
        AxisTrack track;
        track.name = name;
        track.color = color;
        m_tracks[axisNumber] = track;
    } else {
        m_tracks[axisNumber].name = name;
        m_tracks[axisNumber].color = color;
    }
}

void MotionPreviewWidget::clearAll()
{
    m_tracks.clear();
    m_legendHitRects.clear();
    m_elapsed = 0.0;
    m_recording = false;
    m_yScaleFactor = 1.0;  // 스케일 리셋
    m_yCenter = 0.0;
    update();
}

// ── 축 가시성 토글 ────────────────────────────────
void MotionPreviewWidget::setAxisVisible(int axisNumber, bool visible)
{
    if (m_tracks.contains(axisNumber)) {
        m_tracks[axisNumber].visible = visible;
        update();
    }
}

bool MotionPreviewWidget::isAxisVisible(int axisNumber) const
{
    if (m_tracks.contains(axisNumber))
        return m_tracks[axisNumber].visible;
    return true;
}

QSet<int> MotionPreviewWidget::getHiddenAxes() const
{
    QSet<int> hidden;
    for (auto it = m_tracks.constBegin(); it != m_tracks.constEnd(); ++it) {
        if (!it.value().visible)
            hidden.insert(it.key());
    }
    return hidden;
}

void MotionPreviewWidget::clearAxisTrack(int axisNumber)
{
    if (m_tracks.contains(axisNumber)) {
        m_tracks[axisNumber].samples.clear();
    }
    update();
}

void MotionPreviewWidget::setElapsed(double seconds)
{
    m_elapsed = seconds;
}

void MotionPreviewWidget::setVisibleDuration(double seconds)
{
    m_visibleDuration = qMax(seconds, 2.0);
    update();
}

void MotionPreviewWidget::setInterpolationType(InterpolationType type)
{
    m_interpolationType = type;
    update();
}

QMap<int, QVector<QPair<double, double>>> MotionPreviewWidget::getAllSamples() const
{
    QMap<int, QVector<QPair<double, double>>> result;
    for (auto it = m_tracks.constBegin(); it != m_tracks.constEnd(); ++it) {
        result[it.key()] = it.value().samples;
    }
    return result;
}

void MotionPreviewWidget::setCurrentTime(double time)
{
    m_currentTime = qMax(0.0, time);
    update();
}

void MotionPreviewWidget::setP2PData(int axisNumber, const QString &axisName, const QVector<QPair<double, double>> &points,
                                      const QVector<QPair<double, double>> &originalPoints)
{
    if (!m_tracks.contains(axisNumber)) {
        AxisTrack track;
        track.name = axisName;
        track.color = nextColor();
        m_tracks[axisNumber] = track;
    }
    
    auto &track = m_tracks[axisNumber];
    track.name = axisName;
    track.samples = points;
    track.originalPoints = originalPoints;  // 원본 포인트 저장
    track.isP2PData = true;  // P2P 데이터로 표시
    
    // 시간 범위 계산
    if (!points.isEmpty()) {
        double maxTime = 0.0;
        for (const auto &pt : points) {
            if (pt.first > maxTime) maxTime = pt.first;
        }
        if (maxTime > m_visibleDuration) {
            m_visibleDuration = maxTime + 2.0;  // 여유 2초
        }
    }
    
    update();
}

void MotionPreviewWidget::setSessionData(int axisNumber, const QString &axisName, const QVector<QPair<double, double>> &points)
{
    if (!m_tracks.contains(axisNumber)) {
        AxisTrack track;
        track.name = axisName;
        track.color = nextColor();
        m_tracks[axisNumber] = track;
    }
    
    auto &track = m_tracks[axisNumber];
    track.name = axisName;
    track.samples = points;
    track.isP2PData = false;  // 녹화 중과 동일하게 표시 (포인트 표시 안 함)
    
    // 시간 범위 계산
    if (!points.isEmpty()) {
        double maxTime = 0.0;
        for (const auto &pt : points) {
            if (pt.first > maxTime) maxTime = pt.first;
        }
        if (maxTime > m_visibleDuration) {
            m_visibleDuration = maxTime + 2.0;  // 여유 2초
        }
    }
    
    update();
}

QPainterPath MotionPreviewWidget::createPath(const QVector<QPointF> &pts, InterpolationType type) const
{
    QPainterPath path;
    if (pts.isEmpty()) return path;
    
    path.moveTo(pts[0]);
    
    if (pts.size() == 1) return path;
    if (pts.size() == 2) {
        path.lineTo(pts[1]);
        return path;
    }
    
    switch (type) {
    case Linear: {
        // 일자 (직선)
        for (int i = 1; i < pts.size(); ++i) {
            path.lineTo(pts[i]);
        }
        break;
    }
    case Quadratic: {
        // 2차 곡선 (Quadratic Bezier)
        for (int i = 0; i < pts.size() - 1; ++i) {
            const QPointF &p1 = pts[i];
            const QPointF &p2 = pts[i + 1];
            
            if (i < pts.size() - 2) {
                const QPointF &p3 = pts[i + 2];
                // 중간점을 제어점으로 사용
                QPointF cp = (p1 + p2) * 0.5;
                path.quadTo(cp, p2);
            } else {
                path.lineTo(p2);
            }
        }
        break;
    }
    case Cubic: {
        // 3차 곡선 (Catmull-Rom → Cubic Bezier)
        for (int i = 0; i < pts.size() - 1; ++i) {
            const QPointF &p0 = pts[qMax(i - 1, 0)];
            const QPointF &p1 = pts[i];
            const QPointF &p2 = pts[qMin(i + 1, pts.size() - 1)];
            const QPointF &p3 = pts[qMin(i + 2, pts.size() - 1)];

            // Catmull-Rom → Cubic Bezier 제어점
            QPointF cp1(p1.x() + (p2.x() - p0.x()) / 6.0,
                        p1.y() + (p2.y() - p0.y()) / 6.0);
            QPointF cp2(p2.x() - (p3.x() - p1.x()) / 6.0,
                        p2.y() - (p3.y() - p1.y()) / 6.0);

            path.cubicTo(cp1, cp2, p2);
        }
        break;
    }
    case Bezier: {
        // 베지어 곡선 (더 부드러운 곡선)
        for (int i = 0; i < pts.size() - 1; ++i) {
            const QPointF &p1 = pts[i];
            const QPointF &p2 = pts[i + 1];
            
            if (i < pts.size() - 2) {
                const QPointF &p3 = pts[i + 2];
                // 제어점 계산
                QPointF cp1 = p1 + (p2 - p1) * 0.33;
                QPointF cp2 = p2 - (p3 - p2) * 0.33;
                path.cubicTo(cp1, cp2, p2);
            } else {
                path.lineTo(p2);
            }
        }
        break;
    }
    }
    
    return path;
}

// ── 스크럽 모드 설정 ────────────────────────────────
void MotionPreviewWidget::setScrubEnabled(bool enabled)
{
    m_scrubEnabled = enabled;
    if (!enabled && m_isDragging) {
        m_isDragging = false;
        emit scrubFinished();
    }
    setCursor(enabled ? Qt::OpenHandCursor : Qt::ArrowCursor);
}

// ── 시간↔X 좌표 변환 (공통 유틸) ────────────────────
double MotionPreviewWidget::timeFromX(double x) const
{
    const int marginL = 50;
    const int marginR = 12;
    const int graphW = width() - marginL - marginR;
    if (graphW <= 0) return 0.0;

    // P2P 데이터가 있는지 확인하여 시간 범위 계산
    bool hasP2PData = false;
    double p2pMaxTime = 0.0;
    for (auto it = m_tracks.constBegin(); it != m_tracks.constEnd(); ++it) {
        if (it.value().isP2PData && !it.value().samples.isEmpty()) {
            hasP2PData = true;
            for (const auto &s : it.value().samples) {
                if (s.first > p2pMaxTime) p2pMaxTime = s.first;
            }
        }
    }

    double timeEnd, timeStart;
    if (hasP2PData && p2pMaxTime > 0) {
        timeEnd = p2pMaxTime * 1.05;
        timeStart = 0.0;
    } else {
        timeEnd = qMax(m_elapsed, m_visibleDuration);
        timeStart = timeEnd - m_visibleDuration;
        if (timeStart < 0.0) timeStart = 0.0;
    }

    double ratio = (x - marginL) / graphW;
    ratio = qBound(0.0, ratio, 1.0);
    return timeStart + (timeEnd - timeStart) * ratio;
}

// ── 마우스 이벤트 ──────────────────────────────────
void MotionPreviewWidget::mousePressEvent(QMouseEvent *event)
{
    // ★ 범례 영역 좌클릭: 축 가시성 토글
    if (event->button() == Qt::LeftButton) {
        for (auto it = m_legendHitRects.constBegin(); it != m_legendHitRects.constEnd(); ++it) {
            if (it.value().contains(event->pos())) {
                int axisNum = it.key();
                bool newVisible = !m_tracks[axisNum].visible;
                m_tracks[axisNum].visible = newVisible;
                update();
                emit axisVisibilityChanged(axisNum, newVisible);
                return;  // 범례 클릭이면 스크럽/시간 이동 하지 않음
            }
        }
    }

    // ★ 범례 영역 우클릭: 컨텍스트 메뉴 (축 삭제 등)
    if (event->button() == Qt::RightButton) {
        for (auto it = m_legendHitRects.constBegin(); it != m_legendHitRects.constEnd(); ++it) {
            if (it.value().contains(event->pos())) {
                int axisNum = it.key();
                emit axisRightClicked(axisNum, mapToGlobal(event->pos()));
                return;
            }
        }
    }

    const int marginL = 50;
    const int marginR = 12;
    const int marginT = 24;
    const int marginB = 20;

    const int w = width();
    const int h = height();
    const int graphW = w - marginL - marginR;
    const int graphH = h - marginT - marginB;

    // 그래프 영역 내 클릭인지 확인
    QPointF pos = event->pos();
    if (pos.x() >= marginL && pos.x() <= marginL + graphW &&
        pos.y() >= marginT && pos.y() <= marginT + graphH) {

        if (m_scrubEnabled) {
            // 스크럽 모드: 드래그 시작 (현재 플레이헤드 위치에서 시작 — 점프 안 함!)
            m_isDragging = true;
            m_lastDragTime = m_currentTime;
            m_scrubElapsed.start();  // 경과 시간 측정 시작
            setCursor(Qt::ClosedHandCursor);
            emit scrubStarted();
        } else {
            // 기존 동작: 클릭한 위치로 시간 이동
            double clickedTime = timeFromX(pos.x());
            m_currentTime = clickedTime;
            emit timeClicked(clickedTime);
            update();
        }
    }

    QWidget::mousePressEvent(event);
}

void MotionPreviewWidget::mouseMoveEvent(QMouseEvent *event)
{
    // ★ 범례 위 호버 시 커서 변경 (손가락 포인터)
    if (!m_isDragging) {
        bool overLegend = false;
        for (auto it = m_legendHitRects.constBegin(); it != m_legendHitRects.constEnd(); ++it) {
            if (it.value().contains(event->pos())) {
                overLegend = true;
                break;
            }
        }
        if (overLegend) {
            setCursor(Qt::PointingHandCursor);
        } else if (!m_scrubEnabled) {
            setCursor(Qt::ArrowCursor);
        } else {
            setCursor(Qt::OpenHandCursor);
        }
    }

    if (m_isDragging && m_scrubEnabled) {
        QPointF pos = event->pos();
        double desiredTime = timeFromX(pos.x());

        // 실제 경과 시간 기반으로 최대 이동량 계산 (정확한 배속 제한)
        double elapsedSec = m_scrubElapsed.elapsed() / 1000.0;  // ms → sec
        m_scrubElapsed.restart();

        // 최소 1ms, 최대 50ms로 클램프 (극단적 값 방지)
        elapsedSec = qBound(0.001, elapsedSec, 0.05);

        // 최대 허용 이동량 = 실제 경과 시간 × 배속 배율
        double maxDelta = elapsedSec * m_maxScrubRate;

        double delta = desiredTime - m_lastDragTime;
        double clampedDelta = qBound(-maxDelta, delta, maxDelta);

        double newTime = m_lastDragTime + clampedDelta;
        newTime = qMax(0.0, newTime);

        // 시간이 실제로 변경된 경우에만 업데이트
        if (qAbs(newTime - m_lastDragTime) > 0.0001) {
            m_lastDragTime = newTime;
            m_currentTime = newTime;
            emit timeDragged(newTime);
            update();
        }
    }

    QWidget::mouseMoveEvent(event);
}

void MotionPreviewWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_isDragging) {
        m_isDragging = false;
        setCursor(m_scrubEnabled ? Qt::OpenHandCursor : Qt::ArrowCursor);
        emit scrubFinished();
    }

    QWidget::mouseReleaseEvent(event);
}

// ── 휠 이벤트 (스케일 변경) ────────────────────────
void MotionPreviewWidget::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ShiftModifier) {
        // SHIFT + 스크롤: X축 스케일 변경 (시간 범위)
        double delta = event->angleDelta().y() / 120.0;  // 일반적으로 120 = 1단계
        double scaleFactor = 1.0 + delta * 0.1;  // 10%씩 변경
        
        double newDuration = m_visibleDuration * scaleFactor;
        // 최소 1초, 최대 300초로 제한
        newDuration = qBound(1.0, newDuration, 300.0);
        
        if (qAbs(newDuration - m_visibleDuration) > 0.1) {
            m_visibleDuration = newDuration;
            update();
        }
        event->accept();
    } else if (event->modifiers() & Qt::ControlModifier) {
        // CTRL + 스크롤: Y축 스케일 변경 (위치 범위)
        double delta = event->angleDelta().y() / 120.0;
        double scaleFactor = 1.0 + delta * 0.1;  // 10%씩 변경
        
        // 현재 데이터 범위 계산 (Y축 중앙값 업데이트용)
        double globalMin = 1e18, globalMax = -1e18;
        bool hasAnyData = false;
        for (auto it = m_tracks.constBegin(); it != m_tracks.constEnd(); ++it) {
            for (const auto &s : it.value().samples) {
                hasAnyData = true;
                if (s.second < globalMin) globalMin = s.second;
                if (s.second > globalMax) globalMax = s.second;
            }
        }
        
        if (hasAnyData) {
            // 첫 번째 스케일 변경 시 중앙값 설정
            if (m_yScaleFactor == 1.0) {
                m_yCenter = (globalMin + globalMax) / 2.0;
            }
            
            // 스케일 팩터 업데이트 (0.1 ~ 10.0 범위로 제한)
            m_yScaleFactor *= scaleFactor;
            m_yScaleFactor = qBound(0.1, m_yScaleFactor, 10.0);
            
            update();
        }
        event->accept();
    } else {
        // 다른 키 조합이면 기본 동작
        QWidget::wheelEvent(event);
    }
}

// ── 페인트 ─────────────────────────────────────────
void MotionPreviewWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const int w = width();
    const int h = height();
    const int marginL = 50;   // 왼쪽 여백 (축 레이블 공간)
    const int marginR = 12;
    const int marginT = 24;   // 타이틀 영역
    const int marginB = 20;   // 하단 시간 눈금

    const int graphW = w - marginL - marginR;
    const int graphH = h - marginT - marginB;

    // ── 배경 ──
    p.fillRect(rect(), QColor(22, 22, 22));

    // 그래프 영역 배경 (약간 밝은 톤)
    QLinearGradient bgGrad(marginL, marginT, marginL, marginT + graphH);
    bgGrad.setColorAt(0.0, QColor(30, 32, 36));
    bgGrad.setColorAt(1.0, QColor(24, 24, 28));
    p.fillRect(marginL, marginT, graphW, graphH, bgGrad);

    // ── 타이틀 바 ──
    p.setPen(QColor(180, 180, 180));
    QFont titleFont("Segoe UI", 9, QFont::Bold);
    p.setFont(titleFont);

    QString titleText = m_recording
        ? QString("● 모션 프리뷰  —  녹화 중  %1s").arg(m_elapsed, 0, 'f', 1)
        : "모션 프리뷰";
    if (m_recording) {
        // 녹화 점멸 효과
        int blink = static_cast<int>(m_elapsed * 2) % 2;
        p.setPen(blink ? QColor(244, 67, 54) : QColor(180, 60, 60));
    }
    p.drawText(marginL, 4, graphW, marginT - 4, Qt::AlignLeft | Qt::AlignVCenter, titleText);

    if (graphW <= 0 || graphH <= 0) return;

    // ── P2P 데이터가 있는지 확인 ──
    bool hasP2PData = false;
    double p2pMaxTime = 0.0;
    for (auto it = m_tracks.constBegin(); it != m_tracks.constEnd(); ++it) {
        if (it.value().isP2PData && !it.value().samples.isEmpty()) {
            hasP2PData = true;
            for (const auto &s : it.value().samples) {
                if (s.first > p2pMaxTime) p2pMaxTime = s.first;
            }
        }
    }

    // ── 시간 범위 계산 ──
    double timeEnd, timeStart;
    if (hasP2PData && p2pMaxTime > 0) {
        // P2P 데이터가 있으면 P2P 데이터 범위에 맞춤 (5% 여유로 최대한 크게)
        timeEnd = p2pMaxTime * 1.05;
        timeStart = 0.0;
    } else {
        // 실시간 녹화 데이터만 있는 경우
        timeEnd = qMax(m_elapsed, m_visibleDuration);
        timeStart = timeEnd - m_visibleDuration;
        if (timeStart < 0.0) timeStart = 0.0;
    }

    // ── 그리드 ──
    p.setPen(QPen(QColor(50, 50, 55), 1));
    // 수직 그리드 (시간)
    int numVLines = 6;
    for (int i = 0; i <= numVLines; ++i) {
        int x = marginL + graphW * i / numVLines;
        p.drawLine(x, marginT, x, marginT + graphH);
    }
    // 수평 그리드
    int numHLines = 4;
    for (int i = 0; i <= numHLines; ++i) {
        int y = marginT + graphH * i / numHLines;
        p.drawLine(marginL, y, marginL + graphW, y);
    }

    // ── 시간 눈금 라벨 ──
    p.setPen(QColor(120, 120, 120));
    QFont smallFont("Segoe UI", 7);
    p.setFont(smallFont);
    for (int i = 0; i <= numVLines; ++i) {
        double t = timeStart + (timeEnd - timeStart) * i / numVLines;
        int x = marginL + graphW * i / numVLines;
        p.drawText(x - 20, marginT + graphH + 2, 40, 16, Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(t, 'f', 1) + "s");
    }

    // ── 데이터가 없으면 안내 문구 ──
    bool hasData = false;
    for (auto it = m_tracks.constBegin(); it != m_tracks.constEnd(); ++it) {
        if (!it.value().samples.isEmpty()) { hasData = true; break; }
    }
    if (!hasData) {
        p.setPen(QColor(100, 100, 100));
        QFont msgFont("Segoe UI", 10);
        p.setFont(msgFont);
        QString msg = m_recording ? "데이터 수신 대기 중..." : "녹화를 시작하면 실시간 그래프가 표시됩니다";
        p.drawText(marginL, marginT, graphW, graphH, Qt::AlignCenter, msg);
        return;
    }

    // ── Y축 범위 자동 계산 (전체 트랙 통합) ──
    double globalMin = 1e18, globalMax = -1e18;
    bool hasAnyData = false;
    for (auto it = m_tracks.constBegin(); it != m_tracks.constEnd(); ++it) {
        for (const auto &s : it.value().samples) {
            hasAnyData = true;
            if (s.second < globalMin) globalMin = s.second;
            if (s.second > globalMax) globalMax = s.second;
        }
    }
    
    if (!hasAnyData) {
        globalMin = -10.0;
        globalMax = 10.0;
    } else if (qAbs(globalMax - globalMin) < 0.1) {
        // 범위가 너무 작으면 고정 범위 사용
        globalMin -= 5.0;
        globalMax += 5.0;
    } else {
        // P2P 데이터만 있는 경우 여유를 최소화 (2%)
        // 실시간 녹화가 섞여 있으면 여유를 더 줌 (10%)
        double marginRatio = hasP2PData && !m_recording ? 0.02 : 0.1;
        double range = globalMax - globalMin;
        globalMin -= range * marginRatio;
        globalMax += range * marginRatio;
    }
    
    // Y축 스케일 팩터 적용
    if (m_yScaleFactor != 1.0 && hasAnyData) {
        double center = m_yCenter;
        double range = globalMax - globalMin;
        double newRange = range / m_yScaleFactor;  // 스케일 팩터가 작을수록 범위가 작아짐 (확대)
        globalMin = center - newRange / 2.0;
        globalMax = center + newRange / 2.0;
    }

    // ── Y축 라벨 ──
    p.setPen(QColor(100, 100, 100));
    p.setFont(smallFont);
    for (int i = 0; i <= numHLines; ++i) {
        double val = globalMax - (globalMax - globalMin) * i / numHLines;
        int y = marginT + graphH * i / numHLines;
        p.drawText(2, y - 7, marginL - 6, 14, Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(val, 'f', 1));
    }

    // ── 좌표 변환 람다 ──
    auto timeToX = [&](double t) -> double {
        if (timeEnd <= timeStart) return marginL;
        return marginL + graphW * (t - timeStart) / (timeEnd - timeStart);
    };
    auto posToY = [&](double pos) -> double {
        double ratio = (pos - globalMin) / (globalMax - globalMin);
        ratio = qBound(0.0, ratio, 1.0);
        return marginT + graphH * (1.0 - ratio);
    };

    // ── 현재 시간 위치 표시 (재생 헤드 또는 녹화 위치) ──
    double displayTime = m_recording ? m_elapsed : m_currentTime;
    if (displayTime >= timeStart && displayTime <= timeEnd) {
        double currentX = timeToX(displayTime);
        
        // 수직선 (재생 헤드)
        QPen playheadPen(m_recording ? QColor(244, 67, 54, 180) : QColor(244, 67, 54), 
                         m_recording ? 1.5 : 2.0,
                         m_recording ? Qt::DashLine : Qt::SolidLine);
        p.setPen(playheadPen);
        p.drawLine(QPointF(currentX, marginT), QPointF(currentX, marginT + graphH));
        
        // 삼각형 헤드 (재생 중일 때만)
        if (!m_recording && m_currentTime > 0) {
            QPolygonF triangle;
            triangle << QPointF(currentX, marginT - 8)
                     << QPointF(currentX - 6, marginT)
                     << QPointF(currentX + 6, marginT);
            p.setBrush(QColor(244, 67, 54));
            p.setPen(Qt::NoPen);
            p.drawPolygon(triangle);
            
            // 시간 라벨 (재생 중일 때만)
            p.setPen(QColor(244, 67, 54));
            QFont timeFont("Segoe UI", 8, QFont::Bold);
            p.setFont(timeFont);
            QString timeText = QString("%1s").arg(m_currentTime, 0, 'f', 2);
            QRectF timeRect(currentX - 25, marginT - 22, 50, 14);
            p.fillRect(timeRect, QColor(244, 67, 54));
            p.setPen(Qt::white);
            p.drawText(timeRect, Qt::AlignCenter, timeText);
        }
    }

    // ── 클립 영역 설정 ──
    p.setClipRect(marginL, marginT, graphW, graphH);

    // ── 각 트랙 그리기 ──
    int legendX = marginL + 8;
    int legendY = marginT + 4;

    for (auto it = m_tracks.constBegin(); it != m_tracks.constEnd(); ++it) {
        const AxisTrack &track = it.value();
        if (track.samples.size() < 2) continue;

        // ★ 숨김 축은 그래프를 그리지 않음
        if (!track.visible) continue;

        // 샘플 좌표 배열 준비
        QVector<QPointF> pts;
        pts.reserve(track.samples.size());
        for (const auto &s : track.samples) {
            pts.append(QPointF(timeToX(s.first), posToY(s.second)));
        }

        // 보간 방식에 따른 경로 생성
        QPainterPath path = createPath(pts, m_interpolationType);

        // ── 반드시 브러시 해제 후 path 그리기 (채워짐 방지) ──
        p.setBrush(Qt::NoBrush);

        // 글로우 효과를 위한 반투명 넓은 선
        QPen glowPen(track.color);
        glowPen.setWidthF(4.0);
        QColor glowColor = track.color;
        glowColor.setAlpha(40);
        glowPen.setColor(glowColor);
        p.setPen(glowPen);
        p.drawPath(path);

        // 메인 라인
        QPen mainPen(track.color, 1.8);
        p.setPen(mainPen);
        p.drawPath(path);

        // P2P 데이터인 경우 모든 포인트를 점으로 표시
        if (track.isP2PData) {
            // 원본 포인트의 시간 목록 생성 (빠른 검색을 위해)
            QSet<double> originalTimes;
            for (const auto &orig : track.originalPoints) {
                originalTimes.insert(orig.first);
            }
            
            // 먼저 일반 샘플링된 포인트들을 작은 원으로 표시
            for (const auto &s : track.samples) {
                double px = timeToX(s.first);
                double py = posToY(s.second);
                
                // 원본 포인트인지 확인 (시간만 비교)
                bool isOriginal = originalTimes.contains(s.first);
                
                if (!isOriginal) {
                    // 일반 샘플링된 포인트는 작은 원으로 표시
                    p.setBrush(Qt::NoBrush);
                    QPen dotGlow(track.color);
                    dotGlow.setWidthF(1.0);
                    QColor dotGlowColor = track.color;
                    dotGlowColor.setAlpha(80);
                    dotGlow.setColor(dotGlowColor);
                    p.setPen(dotGlow);
                    p.drawEllipse(QPointF(px, py), 3, 3);
                    
                    // 내곽 점
                    p.setBrush(track.color);
                    p.setPen(Qt::NoPen);
                    p.drawEllipse(QPointF(px, py), 2, 2);
                }
            }
            
            // 원본 포인트는 더 큰 원으로 표시
            for (const auto &orig : track.originalPoints) {
                double px = timeToX(orig.first);
                double py = posToY(orig.second);
                
                // 외곽 원 (글로우) - 더 두껍게
                p.setBrush(Qt::NoBrush);
                QPen dotGlow(track.color);
                dotGlow.setWidthF(2.5);
                QColor dotGlowColor = track.color;
                dotGlowColor.setAlpha(150);
                dotGlow.setColor(dotGlowColor);
                p.setPen(dotGlow);
                p.drawEllipse(QPointF(px, py), 6, 6);
                
                // 중간 원 (테두리)
                p.setBrush(Qt::NoBrush);
                QPen borderPen(Qt::white, 1.5);
                p.setPen(borderPen);
                p.drawEllipse(QPointF(px, py), 5, 5);
                
                // 내곽 점 (채워진 원)
                p.setBrush(track.color);
                p.setPen(Qt::NoPen);
                p.drawEllipse(QPointF(px, py), 4, 4);
            }
        } else {
            // 실시간 녹화인 경우 마지막 점만 표시
            const auto &last = track.samples.last();
            double lx = timeToX(last.first);
            double ly = posToY(last.second);

            // 외곽 원 (글로우)
            p.setBrush(Qt::NoBrush);
            QPen dotGlow(track.color);
            dotGlow.setWidthF(1.5);
            QColor dotGlowColor = track.color;
            dotGlowColor.setAlpha(80);
            dotGlow.setColor(dotGlowColor);
            p.setPen(dotGlow);
            p.drawEllipse(QPointF(lx, ly), 5, 5);

            // 내곽 점
            p.setBrush(track.color);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(lx, ly), 2.5, 2.5);
        }
    }

    p.setClipping(false);

    // ── 범례 (우상단, 클릭 가능한 축 토글) ──
    p.setFont(QFont("Segoe UI", 8));
    legendX = marginL + graphW - 10;
    legendY = marginT + 6;

    // 범례 히트 영역 초기화
    m_legendHitRects.clear();

    // 먼저 범례 폭 계산
    QVector<QPair<int, const AxisTrack*>> legendItems;
    for (auto it = m_tracks.constBegin(); it != m_tracks.constEnd(); ++it) {
        if (!it.value().samples.isEmpty()) {
            legendItems.append(qMakePair(it.key(), &it.value()));
        }
    }

    int legendItemW = 0;
    QFontMetrics fm(p.font());
    for (const auto &item : legendItems) {
        // OFF 텍스트가 들어갈 공간도 고려
        int tw = fm.horizontalAdvance(item.second->name + "  000.0");
        int twOff = fm.horizontalAdvance(item.second->name + "  (OFF)");
        if (tw > legendItemW) legendItemW = tw;
        if (twOff > legendItemW) legendItemW = twOff;
    }
    int legendRowH = 18;  // 각 행 높이 (약간 더 여유 — 클릭 영역)
    int legendTotalH = legendItems.size() * legendRowH + 8;
    int legendTotalW = legendItemW + 30;  // 체크박스 공간 추가

    int lx0 = marginL + graphW - legendTotalW - 4;
    int ly0 = marginT + 4;

    // 범례 배경
    QColor legendBg(22, 22, 22, 200);
    p.setBrush(legendBg);
    p.setPen(QPen(QColor(60, 60, 60), 1));
    p.drawRoundedRect(lx0, ly0, legendTotalW, legendTotalH, 3, 3);

    int lyy = ly0 + 5;
    for (const auto &item : legendItems) {
        int axisNum = item.first;
        const AxisTrack &track = *item.second;

        // ★ 히트 영역 저장 (클릭 감지용)
        QRect hitRect(lx0, lyy - 2, legendTotalW, legendRowH);
        m_legendHitRects[axisNum] = hitRect;

        if (track.visible) {
            // ── 활성 축: 색상 체크박스 ──
            // 체크박스 배경
            p.setBrush(track.color);
            p.setPen(Qt::NoPen);
            p.drawRoundedRect(lx0 + 5, lyy + 1, 13, 13, 2, 2);
            // 체크마크 (✓)
            p.setPen(QPen(Qt::white, 1.5));
            p.drawLine(lx0 + 8, lyy + 7, lx0 + 10, lyy + 10);
            p.drawLine(lx0 + 10, lyy + 10, lx0 + 15, lyy + 4);

            // 축 이름 + 현재 값
            p.setPen(QColor(200, 200, 200));
            double lastVal = track.samples.isEmpty() ? 0.0 : track.samples.last().second;
            p.drawText(lx0 + 22, lyy, legendTotalW - 26, 15, Qt::AlignLeft | Qt::AlignVCenter,
                       QString("%1  %2").arg(track.name).arg(lastVal, 0, 'f', 1));
        } else {
            // ── 비활성 축: 빈 체크박스 ──
            p.setBrush(QColor(40, 40, 44));
            p.setPen(QPen(QColor(80, 80, 80), 1));
            p.drawRoundedRect(lx0 + 5, lyy + 1, 13, 13, 2, 2);

            // 축 이름 + OFF 표시 (회색)
            p.setPen(QColor(90, 90, 90));
            p.drawText(lx0 + 22, lyy, legendTotalW - 26, 15, Qt::AlignLeft | Qt::AlignVCenter,
                       QString("%1  (OFF)").arg(track.name));
        }

        lyy += legendRowH;
    }

    // ── 테두리 ──
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(60, 60, 65), 1));
    p.drawRect(marginL, marginT, graphW, graphH);
}
