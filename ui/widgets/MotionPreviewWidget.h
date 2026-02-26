#ifndef MOTIONPREVIEWWIDGET_H
#define MOTIONPREVIEWWIDGET_H

#include <QWidget>
#include <QMap>
#include <QVector>
#include <QPair>
#include <QColor>
#include <QTimer>
#include <QWheelEvent>

/**
 * @class MotionPreviewWidget
 * @brief 녹화 중 실시간 모터 위치를 스트립 차트(오실로스코프)로 시각화하는 위젯
 *
 * 각 축별로 다른 색상의 선을 그리며, 시간이 지남에 따라 자동 스크롤합니다.
 * 녹화 시작/정지에 맞춰 데이터를 누적/초기화합니다.
 */
class MotionPreviewWidget : public QWidget
{
    Q_OBJECT

public:
    enum InterpolationType {
        Linear,      // 일자 (직선)
        Quadratic,  // 2차 곡선
        Cubic,      // 3차 곡선 (Catmull-Rom)
        Bezier      // 베지어 곡선
    };
    Q_ENUM(InterpolationType)

    explicit MotionPreviewWidget(QWidget *parent = nullptr);

    /** 녹화 시작
     *  @param clearData true면 기존 데이터 초기화 (덮어쓰기),
     *                   false면 기존 데이터 유지 (새 레이어/병합) */
    void startRecording(bool clearData = true);

    /** 녹화 정지 – 최종 상태 유지 */
    void stopRecording();

    /** 축별 실시간 위치 값 추가 (100ms 주기로 호출) */
    void addSample(int axisNumber, const QString &axisName, double position);

    /** 축 이름 및 색상 사전 등록 (옵션) */
    void setAxisInfo(int axisNumber, const QString &name, const QColor &color);

    /** 전체 리셋 */
    void clearAll();

    /** 특정 축의 트랙 데이터만 클리어 (덮어쓰기 시 해당 축만 초기화) */
    void clearAxisTrack(int axisNumber);

    /** 현재 녹화 경과 시간 설정 */
    void setElapsed(double seconds);

    /** 표시 시간 범위 설정 (초) – 기본 15초 */
    void setVisibleDuration(double seconds);

    /** 보간 방식 설정 */
    void setInterpolationType(InterpolationType type);
    InterpolationType interpolationType() const { return m_interpolationType; }

    /** P2P 데이터를 그래프에 추가 
     *  @param points 샘플링된 모든 포인트
     *  @param originalPoints 사용자가 입력한 원본 포인트 (더 큰 원으로 표시됨) */
    void setP2PData(int axisNumber, const QString &axisName, const QVector<QPair<double, double>> &points, 
                    const QVector<QPair<double, double>> &originalPoints = QVector<QPair<double, double>>());
    
    /** 세션 데이터를 그래프에 추가 (녹화 중과 동일한 표시 방식) */
    void setSessionData(int axisNumber, const QString &axisName, const QVector<QPair<double, double>> &points);

    /** 축별 샘플 데이터 가져오기 (time, position) */
    QMap<int, QVector<QPair<double, double>>> getAllSamples() const;

    /** 현재 시간 위치 설정 (재생 헤드 위치) */
    void setCurrentTime(double time);

    /** 현재 시간 위치 가져오기 */
    double currentTime() const { return m_currentTime; }

signals:
    /** 시간바 클릭 시 발생 (클릭한 시간 위치) */
    void timeClicked(double time);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    struct AxisTrack {
        QString name;
        QColor color;
        QVector<QPair<double, double>> samples;   // (time, position) - 샘플링된 모든 포인트
        QVector<QPair<double, double>> originalPoints;  // (time, position) - 사용자가 입력한 원본 포인트
        bool isP2PData = false;  // P2P 데이터인지 여부 (모든 포인트 표시)
    };

    QMap<int, AxisTrack> m_tracks;  // key = axisNumber
    bool m_recording = false;
    double m_elapsed = 0.0;
    double m_visibleDuration = 15.0;  // 화면에 보이는 시간 범위(초)
    double m_currentTime = 0.0;  // 현재 시간 위치 (재생 헤드)
    InterpolationType m_interpolationType = Cubic;  // 기본값: 3차 곡선
    double m_yScaleFactor = 1.0;  // Y축 스케일 팩터 (1.0 = 자동, < 1.0 = 확대, > 1.0 = 축소)
    double m_yCenter = 0.0;  // Y축 중앙값 (스케일 변경 시 기준점)

    // 축별 자동 색상
    static const QVector<QColor>& defaultColors();
    QColor nextColor() const;

    // 보간 방식에 따른 경로 생성
    QPainterPath createPath(const QVector<QPointF> &pts, InterpolationType type) const;
};

#endif // MOTIONPREVIEWWIDGET_H
