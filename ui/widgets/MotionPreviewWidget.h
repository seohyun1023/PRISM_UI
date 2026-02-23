#ifndef MOTIONPREVIEWWIDGET_H
#define MOTIONPREVIEWWIDGET_H

#include <QWidget>
#include <QMap>
#include <QVector>
#include <QPair>
#include <QColor>
#include <QTimer>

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
    explicit MotionPreviewWidget(QWidget *parent = nullptr);

    /** 녹화 시작 – 데이터 초기화 및 그래프 리셋 */
    void startRecording();

    /** 녹화 정지 – 최종 상태 유지 */
    void stopRecording();

    /** 축별 실시간 위치 값 추가 (100ms 주기로 호출) */
    void addSample(int axisNumber, const QString &axisName, double position);

    /** 축 이름 및 색상 사전 등록 (옵션) */
    void setAxisInfo(int axisNumber, const QString &name, const QColor &color);

    /** 전체 리셋 */
    void clearAll();

    /** 현재 녹화 경과 시간 설정 */
    void setElapsed(double seconds);

    /** 표시 시간 범위 설정 (초) – 기본 15초 */
    void setVisibleDuration(double seconds);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    struct AxisTrack {
        QString name;
        QColor color;
        QVector<QPair<double, double>> samples;   // (time, position)
    };

    QMap<int, AxisTrack> m_tracks;  // key = axisNumber
    bool m_recording = false;
    double m_elapsed = 0.0;
    double m_visibleDuration = 15.0;  // 화면에 보이는 시간 범위(초)

    // 축별 자동 색상
    static const QVector<QColor>& defaultColors();
    QColor nextColor() const;
};

#endif // MOTIONPREVIEWWIDGET_H
