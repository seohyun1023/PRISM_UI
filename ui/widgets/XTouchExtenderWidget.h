#ifndef XTOUCHEXTENDERWIDGET_H
#define XTOUCHEXTENDERWIDGET_H

#include <QWidget>
#include <QPaintEvent>
#include <QVector>
#include <QMap>
#include <QTimer>
#include <QColor>

// 채널 스트립 하나의 상태
struct ChannelStripState {
    int faderValue = 0;       // 0~127 MIDI 값
    int knobValue = 64;       // 0~127 로터리 인코더 값
    int vuLevel = 0;          // 0~8 VU 미터 레벨
    bool recOn = false;       // Rec 버튼
    bool soloOn = false;      // Solo 버튼
    bool muteOn = false;      // Mute 버튼
    bool selectOn = false;    // Select 버튼
    QString channelName;      // 스크리블 스트립 표시 이름
    int mappedAxis = -1;      // 매핑된 축 번호 (-1이면 미매핑)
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
    void setScribbleColor(int channel, const QColor &color);

    // 전체 상태 접근
    const ChannelStripState &channelState(int ch) const;

    // MIDI CC 데이터 수신 처리
    void onMidiCC(int channel, int cc, int value);

signals:
    void faderMoved(int channel, int value);
    void knobTurned(int channel, int value);
    void buttonPressed(int channel, const QString &button);
    void channelClicked(int channel);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    QSize minimumSizeHint() const override;
    QSize sizeHint() const override;

private:
    void drawChannelStrip(QPainter &painter, int index, const QRect &rect);
    void drawRotaryEncoder(QPainter &painter, int cx, int cy, int radius, int value, bool ledRing);
    void drawVuMeter(QPainter &painter, int x, int y, int w, int h, int level);
    void drawFader(QPainter &painter, int x, int y, int w, int h, int value);
    void drawButton(QPainter &painter, int x, int y, int w, int h, const QString &label, bool on, const QColor &onColor);
    void drawScribbleStrip(QPainter &painter, int x, int y, int w, int h, const QString &text, int value, const QColor &bgColor);
    void drawDeviceFrame(QPainter &painter, int w, int h);
    int channelAtPos(const QPoint &pos) const;

    QVector<ChannelStripState> m_channels;
    int m_selectedChannel = -1;

    // 채널별 기본 스크리블 색상 (실제 X-Touch 처럼)
    static const QColor s_defaultScribbleColors[NUM_CHANNELS];
};

#endif // XTOUCHEXTENDERWIDGET_H
