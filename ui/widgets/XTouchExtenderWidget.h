#ifndef XTOUCHEXTENDERWIDGET_H
#define XTOUCHEXTENDERWIDGET_H

#include <QWidget>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QVector>
#include <QMap>
#include <QTimer>
#include <QColor>
#include <functional>

// 채널 스트립 하나의 상태
struct ChannelStripState {
    int faderValue = 0;       // 0~127 MIDI 값
    int knobValue = 64;       // 0~127 로터리 인코더 값
    int smoothness = 0;       // 0~13 DAMPING LEVEL (LED 링 표시)
    int vuLevel = 0;          // 0~8 VU 미터 레벨
    bool recOn = false;       // Rec 버튼
    bool soloOn = false;      // Solo 버튼
    bool muteOn = false;      // Mute 버튼
    bool selectOn = false;    // Select 버튼
    QString channelName;      // 스크리블 스트립 표시 이름 (축 이름)
    int mappedAxis = -1;      // 매핑된 축 번호 (-1이면 미매핑)
    double currentPosition = 0.0; // 매핑된 축의 현재 위치
    double limitMin = -90.0;  // 모터 레인지 최소값
    double limitMax = 90.0;   // 모터 레인지 최대값
    QColor scribbleColor;     // 스크리블 스트립 배경색
};

class XTouchExtenderWidget : public QWidget
{
    Q_OBJECT

public:
    static constexpr int NUM_CHANNELS = 8;

    explicit XTouchExtenderWidget(QWidget *parent = nullptr);

    // 채널 상태 업데이트
    void setFaderValue(int channel, int value);      // 0~127
    void setKnobValue(int channel, int value);        // 0~127
    void setVuLevel(int channel, int level);           // 0~8
    void setButtonState(int channel, const QString &button, bool on);
    void setChannelName(int channel, const QString &name);
    void setMappedAxis(int channel, int axisNumber);
    void setCurrentPosition(int channel, double position);
    void setAxisRange(int channel, double limitMin, double limitMax);
    void setScribbleColor(int channel, const QColor &color);
    void setSmoothness(int channel, int value);    // 0~13 DAMPING LEVEL

    // 전체 상태 접근
    const ChannelStripState &channelState(int ch) const;

    // MIDI CC 데이터 수신 처리
    void onMidiCC(int channel, int cc, int value);
    
    // 슬레이브 축 체크 콜백 설정 (슬레이브 축은 터치 불가)
    void setSlaveAxisChecker(std::function<bool(int axisNumber)> checker);

signals:
    void faderMoved(int channel, int value);
    void knobTurned(int channel, int value);
    void buttonPressed(int channel, const QString &button);
    void selectToggled(int channel, bool on);   // SEL 버튼 토글
    void faderDragged(int channel, int value);   // 페이더 드래그로 MIDI 값 변경 (0~127)
    void faderPositionChanged(int channel, double position); // 페이더 → 모터 위치 직접 전달
    void channelClicked(int channel);
    void scribbleClicked(int channel);  // LCD 스크리블 스트립 클릭
    void smoothnessChanged(int channel, int value); // 0~13 DAMPING LEVEL 변경

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    QSize minimumSizeHint() const override;
    QSize sizeHint() const override;

private:
    void drawChannelStrip(QPainter &painter, int index, const QRect &rect);
    void drawRotaryEncoder(QPainter &painter, int cx, int cy, int radius, int value, bool ledRing);
    void drawVuMeter(QPainter &painter, int x, int y, int w, int h, int level);
    void drawFader(QPainter &painter, int x, int y, int w, int h, int value);
    void drawMotorFader(QPainter &painter, int x, int y, int w, int h,
                        double position, double limitMin, double limitMax);
    void drawButton(QPainter &painter, int x, int y, int w, int h, const QString &label, bool on, const QColor &onColor);
    void drawScribbleStrip(QPainter &painter, int x, int y, int w, int h, const QString &text, const QString &valueText, const QColor &bgColor);
    void drawDeviceFrame(QPainter &painter, int w, int h);
    int channelAtPos(const QPoint &pos) const;
    void showSmoothnessPopup(int channel);

    QVector<ChannelStripState> m_channels;
    int m_selectedChannel = -1;

    // 채널별 로터리 인코더(LED 링) 영역 (클릭 감지용)
    QRect m_knobRects[NUM_CHANNELS];

    // 채널별 스크리블 스트립 영역 (클릭 감지용)
    QRect m_scribbleRects[NUM_CHANNELS];

    // 채널별 SEL 버튼 영역 (클릭 감지용)
    QRect m_selBtnRects[NUM_CHANNELS];

    // 채널별 페이더 영역 (드래그 감지용)
    QRect m_faderRects[NUM_CHANNELS];

    // 페이더 드래그 상태
    bool m_draggingFader = false;
    int m_draggingChannel = -1;

    // 채널별 기본 스크리블 색상 (실제 X-Touch 처럼)
    static const QColor s_defaultScribbleColors[NUM_CHANNELS];
    
    // 슬레이브 축 체크 콜백
    std::function<bool(int axisNumber)> m_slaveAxisChecker;
};

#endif // XTOUCHEXTENDERWIDGET_H
