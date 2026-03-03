#include "XTouchExtenderWidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QtMath>
#include <QDialog>
#include <QSlider>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>

// 실제 X-Touch Extender 스크리블 스트립 기본 색상 (채널별)
const QColor XTouchExtenderWidget::s_defaultScribbleColors[NUM_CHANNELS] = {
    QColor(220, 50, 50),     // CH1: 빨강
    QColor(40, 180, 40),     // CH2: 초록
    QColor(40, 120, 220),    // CH3: 파랑
    QColor(220, 160, 0),     // CH4: 주황/노랑
    QColor(180, 40, 180),    // CH5: 보라
    QColor(0, 190, 190),     // CH6: 시안
    QColor(220, 220, 40),    // CH7: 노랑
    QColor(220, 100, 40)     // CH8: 오렌지
};

XTouchExtenderWidget::XTouchExtenderWidget(QWidget *parent)
    : QWidget(parent)
    , m_channels(NUM_CHANNELS)
{
    // 8채널이 모두 한 화면에 들어오도록 최소 사이즈 조정
    setMinimumSize(580, 400);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setStyleSheet("background: transparent;");

    // 기본 채널 이름 및 색상 설정
    for (int i = 0; i < NUM_CHANNELS; ++i) {
        m_channels[i].channelName = QString("CH %1").arg(i + 1);
        m_channels[i].scribbleColor = s_defaultScribbleColors[i];
    }
}

void XTouchExtenderWidget::setFaderValue(int channel, int value)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;
    m_channels[channel].faderValue = qBound(0, value, 127);
    update();
}

void XTouchExtenderWidget::setKnobValue(int channel, int value)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;
    m_channels[channel].knobValue = qBound(0, value, 127);
    update();
}

void XTouchExtenderWidget::setVuLevel(int channel, int level)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;
    m_channels[channel].vuLevel = qBound(0, level, 8);
    update();
}

void XTouchExtenderWidget::setButtonState(int channel, const QString &button, bool on)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;
    if (button == "rec") m_channels[channel].recOn = on;
    else if (button == "solo") m_channels[channel].soloOn = on;
    else if (button == "mute") m_channels[channel].muteOn = on;
    else if (button == "select") m_channels[channel].selectOn = on;
    update();
}

void XTouchExtenderWidget::setChannelName(int channel, const QString &name)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;
    m_channels[channel].channelName = name;
    update();
}

void XTouchExtenderWidget::setMappedAxis(int channel, int axisNumber)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;
    m_channels[channel].mappedAxis = axisNumber;
    update();
}

void XTouchExtenderWidget::setCurrentPosition(int channel, double position)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;
    m_channels[channel].currentPosition = position;
    update();
}

void XTouchExtenderWidget::setAxisRange(int channel, double limitMin, double limitMax)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;
    m_channels[channel].limitMin = limitMin;
    m_channels[channel].limitMax = limitMax;
    update();
}

void XTouchExtenderWidget::setScribbleColor(int channel, const QColor &color)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;
    m_channels[channel].scribbleColor = color;
    update();
}

void XTouchExtenderWidget::setSmoothness(int channel, int value)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;
    m_channels[channel].smoothness = qBound(0, value, 13);
    update();
}

void XTouchExtenderWidget::setSlaveAxisChecker(std::function<bool(int axisNumber)> checker)
{
    m_slaveAxisChecker = checker;
}

const ChannelStripState &XTouchExtenderWidget::channelState(int ch) const
{
    return m_channels[qBound(0, ch, NUM_CHANNELS - 1)];
}

void XTouchExtenderWidget::onMidiCC(int channel, int cc, int value)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;

    // 일반적인 X-Touch CC 매핑
    if (cc >= 1 && cc <= 8) {
        setKnobValue(cc - 1, value);
    } else if (cc >= 70 && cc <= 77) {
        setFaderValue(cc - 70, value);
    } else {
        setFaderValue(channel, value);
    }
}

QSize XTouchExtenderWidget::minimumSizeHint() const
{
    return QSize(580, 400);
}

QSize XTouchExtenderWidget::sizeHint() const
{
    return QSize(800, 500);
}

// ═════════════════════════════════════════════════════
//  기기 외곽 프레임
// ═════════════════════════════════════════════════════
void XTouchExtenderWidget::drawDeviceFrame(QPainter &painter, int w, int h)
{
    // 기기 외곽 배경 (실제 장비의 어두운 메탈릭 블랙)
    QLinearGradient bgGrad(0, 0, 0, h);
    bgGrad.setColorAt(0.0, QColor(28, 28, 32));
    bgGrad.setColorAt(0.3, QColor(20, 20, 23));
    bgGrad.setColorAt(0.7, QColor(16, 16, 18));
    bgGrad.setColorAt(1.0, QColor(12, 12, 14));
    painter.fillRect(rect(), bgGrad);

    // 미세한 메탈 텍스처 느낌 (수평선)
    painter.setPen(QPen(QColor(255, 255, 255, 5), 1));
    for (int y = 0; y < h; y += 3) {
        painter.drawLine(0, y, w, y);
    }

    // 외곽 테두리
    painter.setPen(QPen(QColor(50, 50, 55), 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(1, 1, w - 2, h - 2, 4, 4);
    painter.setPen(QPen(QColor(35, 35, 40), 1));
    painter.drawRoundedRect(3, 3, w - 6, h - 6, 3, 3);
}

// ═════════════════════════════════════════════════════
//  메인 페인트 이벤트
// ═════════════════════════════════════════════════════
void XTouchExtenderWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    int w = width();
    int h = height();

    // 기기 프레임
    drawDeviceFrame(painter, w, h);

    // ─── 상단 로고 ───
    painter.setPen(QColor(90, 90, 100));
    QFont logoFont;
    logoFont.setPixelSize(10);
    logoFont.setBold(true);
    logoFont.setLetterSpacing(QFont::AbsoluteSpacing, 3);
    painter.setFont(logoFont);

    int logoX = w * 5 / 8;
    int logoY = h - 32;
    painter.drawText(QRect(logoX, logoY, w - logoX - 8, 13), Qt::AlignCenter, "X  T O U C H   E X T E N D E R");

    painter.setPen(QColor(60, 60, 68));
    QFont brandFont;
    brandFont.setPixelSize(8);
    brandFont.setLetterSpacing(QFont::AbsoluteSpacing, 2);
    painter.setFont(brandFont);
    painter.drawText(QRect(logoX, logoY + 13, w - logoX - 8, 11), Qt::AlignCenter, "BEHRINGER");

    // ─── 채널 스트립 영역 (8채널 모두 표시되도록) ───
    int topMargin = 8;
    int bottomMargin = 8;
    int sideMargin = 4;
    int stripSpacing = 2;
    int availW = w - sideMargin * 2;
    int stripW = (availW - stripSpacing * (NUM_CHANNELS - 1)) / NUM_CHANNELS;
    int stripH = h - topMargin - bottomMargin;

    for (int i = 0; i < NUM_CHANNELS; ++i) {
        int sx = sideMargin + i * (stripW + stripSpacing);
        QRect stripRect(sx, topMargin, stripW, stripH);
        drawChannelStrip(painter, i, stripRect);
    }
}

// ═════════════════════════════════════════════════════
//  채널 스트립 하나 그리기 (VU 미터 제거, 버튼 확대)
// ═════════════════════════════════════════════════════
void XTouchExtenderWidget::drawChannelStrip(QPainter &painter, int index, const QRect &rect)
{
    const auto &ch = m_channels[index];
    int x = rect.x();
    int y = rect.y();
    int w = rect.width();
    int h = rect.height();

    // 채널 스트립 배경
    QLinearGradient stripBg(x, y, x, y + h);
    stripBg.setColorAt(0.0, QColor(25, 25, 28));
    stripBg.setColorAt(0.5, QColor(18, 18, 21));
    stripBg.setColorAt(1.0, QColor(14, 14, 16));
    painter.setBrush(stripBg);
    painter.setPen(QPen(QColor(40, 40, 45), 1));
    painter.drawRect(x, y, w, h);

    // SEL 활성화된 채널 하이라이트 (옅은 흰색/회색 글로우)
    if (ch.selectOn) {
        // 외곽 글로우
        painter.setPen(QPen(QColor(180, 180, 185, 90), 2));
        painter.setBrush(QColor(200, 200, 205, 14));
        painter.drawRect(x + 1, y + 1, w - 2, h - 2);

        // 내부 상단 밝기 오버레이
        QLinearGradient selGlow(x, y, x, y + h / 3);
        selGlow.setColorAt(0.0, QColor(200, 200, 205, 22));
        selGlow.setColorAt(1.0, QColor(200, 200, 205, 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(selGlow);
        painter.drawRect(x + 2, y + 2, w - 4, h / 3);
    }

    // 선택된 채널 하이라이트 (클릭 선택)
    if (index == m_selectedChannel) {
        painter.setPen(QPen(QColor(0x42, 0xA5, 0xF5, 180), 2));
        painter.setBrush(QColor(0x42, 0xA5, 0xF5, 15));
        painter.drawRect(x + 1, y + 1, w - 2, h - 2);
    }

    int margin = 3;
    int cx = x + w / 2;
    int currentY = y + 5;

    // VU 미터 제거 → 공간 재배분
    // 로터리 인코더: 15%, 스크리블: 10%, 버튼: 30%, 페이더: 45%
    int totalUsableH = h - 10;
    int knobAreaH = totalUsableH * 15 / 100;
    int scribbleAreaH = totalUsableH * 10 / 100;
    int buttonAreaH = totalUsableH * 30 / 100;   // 버튼 영역 대폭 확대
    // 나머지는 페이더

    // ────── 1) 로터리 인코더 + LED 링 ──────
    int knobRadius = qMin(w / 2 - 7, qMin(knobAreaH / 2 - 2, 18));
    int knobCY = currentY + knobAreaH / 2;
    // LED 링 클릭 감지를 위한 영역 저장
    m_knobRects[index] = QRect(cx - knobRadius - 6, knobCY - knobRadius - 6,
                                (knobRadius + 6) * 2, (knobRadius + 6) * 2);
    drawRotaryEncoder(painter, cx, knobCY, knobRadius, ch.smoothness, true);
    currentY += knobAreaH + 2;

    // ────── 2) 스크리블 스트립 (컬러 LCD) ──────
    int scribbleH = qMin(scribbleAreaH, 30);
    int scribbleX = x + margin + 1;
    int scribbleW = w - margin * 2 - 2;
    m_scribbleRects[index] = QRect(scribbleX, currentY, scribbleW, scribbleH);

    // 축 이름과 현재위치를 LCD에 표시
    QString displayName = ch.channelName;
    QString displayValue;
    if (ch.mappedAxis >= 0) {
        displayValue = QString::number(ch.currentPosition, 'f', 2);
    } else {
        displayValue = QString::number(ch.faderValue);
    }
    drawScribbleStrip(painter, scribbleX, currentY, scribbleW, scribbleH,
                      displayName, displayValue, ch.scribbleColor);
    currentY += scribbleH + 4;

    // ────── 3) 버튼 영역 (사각 스위치, 더 크게) ──────
    int btnW = w - margin * 2 - 2;
    int btnGap = 3;
    int btnH = (buttonAreaH - btnGap * 3) / 4;   // 4개 버튼에 균등 배분
    if (btnH < 18) btnH = 18;
    int btnX = x + margin + 1;

    drawButton(painter, btnX, currentY, btnW, btnH, "REC", ch.recOn, QColor(0xD3, 0x2F, 0x2F));
    currentY += btnH + btnGap;

    drawButton(painter, btnX, currentY, btnW, btnH, "SOLO", ch.soloOn, QColor(0xFF, 0xA0, 0x00));
    currentY += btnH + btnGap;

    drawButton(painter, btnX, currentY, btnW, btnH, "MUTE", ch.muteOn, QColor(0xEE, 0xCC, 0x00));
    currentY += btnH + btnGap;

    drawButton(painter, btnX, currentY, btnW, btnH, "SEL", ch.selectOn, QColor(170, 175, 180));
    m_selBtnRects[index] = QRect(btnX, currentY, btnW, btnH);
    currentY += btnH + 5;

    // ────── 4) 페이더 (모터라이즈드) ──────
    int faderH = y + h - currentY - 16;
    if (faderH < 40) faderH = 40;
    int faderW = w - margin * 2 - 4;
    int faderX = x + margin + 2;
    m_faderRects[index] = QRect(faderX, currentY, faderW, faderH);

    // SEL 활성 시 페이더 트랙에 활성화 글로우 표시
    if (ch.selectOn) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(200, 200, 205, 12));
        painter.drawRoundedRect(faderX - 3, currentY - 3, faderW + 6, faderH + 6, 4, 4);
        painter.setPen(QPen(QColor(180, 180, 185, 60), 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(faderX - 2, currentY - 2, faderW + 4, faderH + 4, 3, 3);
    }

    // SEL 활성 + 축 매핑 → 모터 레인지 페이더, 아니면 기본 MIDI 페이더
    if (ch.selectOn && ch.mappedAxis >= 0) {
        drawMotorFader(painter, faderX, currentY, faderW, faderH,
                       ch.currentPosition, ch.limitMin, ch.limitMax);
    } else {
        drawFader(painter, faderX, currentY, faderW, faderH, ch.faderValue);
    }

    // ────── 5) 매핑 축 정보 ──────
    if (ch.mappedAxis >= 0) {
        painter.setPen(QColor(0x42, 0xA5, 0xF5, 200));
        QFont axisFont;
        axisFont.setPixelSize(8);
        axisFont.setBold(true);
        painter.setFont(axisFont);
        painter.drawText(QRect(x, y + h - 13, w, 11), Qt::AlignCenter,
                         QString("AXIS %1").arg(ch.mappedAxis));
    }
}

// ═════════════════════════════════════════════════════
//  로터리 인코더 + LED 링  (value: 0~13 DAMPING LEVEL)
// ═════════════════════════════════════════════════════
void XTouchExtenderWidget::drawRotaryEncoder(QPainter &painter, int cx, int cy, int radius, int value, bool ledRing)
{
    // value는 이제 0~13 (DAMPING LEVEL)
    int activeLedCount = qBound(0, value, 13);

    // ─── LED 링 (외부 원형 LED) ───
    if (ledRing) {
        int ledRadius = radius + 5;
        int numLeds = 13;
        double startAngle = 225.0;
        double endAngle = -45.0;
        double arcSpan = startAngle - endAngle;

        for (int i = 0; i < numLeds; ++i) {
            double angle = startAngle - (arcSpan * i / (numLeds - 1));
            double rad = qDegreesToRadians(angle);
            int lx = cx + static_cast<int>(ledRadius * qCos(rad));
            int ly = cy - static_cast<int>(ledRadius * qSin(rad));

            QColor ledColor;
            if (i < activeLedCount) {
                // 활성 LED: 실제 장치의 주황/노란 LED
                ledColor = QColor(255, 160, 0, 255);
                // 글로우 효과
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(255, 160, 0, 50));
                painter.drawEllipse(QPoint(lx, ly), 4, 4);
            } else {
                // 비활성 LED: 어두운 색
                ledColor = QColor(35, 30, 25);
            }

            painter.setPen(Qt::NoPen);
            painter.setBrush(ledColor);
            painter.drawEllipse(QPoint(lx, ly), 2, 2);
        }
    }

    // ─── 노브 몸체 (메탈릭 블랙) ───
    QRadialGradient outerGrad(cx, cy - 1, radius + 1);
    outerGrad.setColorAt(0.0, QColor(55, 55, 60));
    outerGrad.setColorAt(1.0, QColor(25, 25, 28));
    painter.setBrush(outerGrad);
    painter.setPen(QPen(QColor(20, 20, 22), 1));
    painter.drawEllipse(QPoint(cx, cy), radius + 1, radius + 1);

    QRadialGradient knobGrad(cx, cy - 2, radius);
    knobGrad.setColorAt(0.0, QColor(65, 65, 72));
    knobGrad.setColorAt(0.4, QColor(40, 40, 46));
    knobGrad.setColorAt(0.8, QColor(28, 28, 32));
    knobGrad.setColorAt(1.0, QColor(22, 22, 25));
    painter.setBrush(knobGrad);
    painter.setPen(QPen(QColor(50, 50, 55), 1));
    painter.drawEllipse(QPoint(cx, cy), radius - 1, radius - 1);

    // 그립 텍스처
    painter.setPen(QPen(QColor(55, 55, 62), 1));
    for (int r = 3; r < radius - 3; r += 3) {
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPoint(cx, cy), r, r);
    }

    // ─── 노브 위치 인디케이터 (0~13 범위 매핑) ───
    double angle = (activeLedCount == 0) ? 225.0 : 225.0 - (270.0 * activeLedCount / 13.0);
    double rad = qDegreesToRadians(angle);
    int indicR = radius - 3;
    int ix = cx + static_cast<int>(indicR * qCos(rad));
    int iy = cy - static_cast<int>(indicR * qSin(rad));
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(200, 200, 210));
    painter.drawEllipse(QPoint(ix, iy), 2, 2);
}

// ═════════════════════════════════════════════════════
//  VU 미터 (유지 - drawVuMeter 는 남겨둠, 호출하지 않음)
// ═════════════════════════════════════════════════════
void XTouchExtenderWidget::drawVuMeter(QPainter &painter, int x, int y, int w, int h, int level)
{
    Q_UNUSED(painter); Q_UNUSED(x); Q_UNUSED(y); Q_UNUSED(w); Q_UNUSED(h); Q_UNUSED(level);
    // VU 미터 제거됨 - 함수는 인터페이스 호환성을 위해 남김
}

// ═════════════════════════════════════════════════════
//  모터라이즈드 페이더
// ═════════════════════════════════════════════════════
void XTouchExtenderWidget::drawFader(QPainter &painter, int x, int y, int w, int h, int value)
{
    int trackW = 5;
    int trackX = x + (w - trackW) / 2;

    // ─── 페이더 트랙 배경 ───
    QLinearGradient slotGrad(trackX - 2, y, trackX + trackW + 2, y);
    slotGrad.setColorAt(0.0, QColor(5, 5, 7));
    slotGrad.setColorAt(0.3, QColor(12, 12, 15));
    slotGrad.setColorAt(0.7, QColor(12, 12, 15));
    slotGrad.setColorAt(1.0, QColor(5, 5, 7));
    painter.setBrush(slotGrad);
    painter.setPen(QPen(QColor(8, 8, 10), 1));
    painter.drawRoundedRect(trackX - 2, y - 2, trackW + 4, h + 4, 3, 3);

    // 트랙 중앙
    painter.setBrush(QColor(18, 18, 22));
    painter.setPen(Qt::NoPen);
    painter.drawRect(trackX, y, trackW, h);

    // ─── 눈금 ───
    painter.setPen(QPen(QColor(50, 50, 55), 1));
    int numTicks = 11;
    for (int i = 0; i <= numTicks; ++i) {
        int ty = y + h * i / numTicks;
        bool major = (i == 0 || i == numTicks || i == numTicks / 2);
        int tickLen = major ? w / 3 : w / 5;

        painter.drawLine(x, ty, x + tickLen, ty);
        painter.drawLine(x + w - tickLen, ty, x + w, ty);
    }

    // ─── 페이더 캡 ───
    double normalizedValue = value / 127.0;
    int capH = 20;
    int capW = w;
    int capY = y + h - static_cast<int>(normalizedValue * (h - capH)) - capH;
    int capX = x;

    // 캡 그림자
    painter.setBrush(QColor(0, 0, 0, 80));
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(capX + 1, capY + 2, capW, capH, 2, 2);

    // 캡 몸체 (실버 메탈릭)
    QLinearGradient capGrad(capX, capY, capX, capY + capH);
    capGrad.setColorAt(0.00, QColor(140, 140, 150));
    capGrad.setColorAt(0.15, QColor(100, 100, 110));
    capGrad.setColorAt(0.35, QColor(120, 120, 132));
    capGrad.setColorAt(0.50, QColor(135, 135, 148));
    capGrad.setColorAt(0.65, QColor(120, 120, 132));
    capGrad.setColorAt(0.85, QColor(100, 100, 110));
    capGrad.setColorAt(1.00, QColor(80, 80, 90));
    painter.setBrush(capGrad);
    painter.setPen(QPen(QColor(60, 60, 68), 1));
    painter.drawRoundedRect(capX, capY, capW, capH, 2, 2);

    // 캡 그립 라인
    int lineY = capY + capH / 2;
    painter.setPen(QPen(QColor(75, 75, 82), 1));
    painter.drawLine(capX + 3, lineY - 3, capX + capW - 3, lineY - 3);
    painter.drawLine(capX + 3, lineY, capX + capW - 3, lineY);
    painter.drawLine(capX + 3, lineY + 3, capX + capW - 3, lineY + 3);

    // 밝은 반사광
    painter.setPen(QPen(QColor(160, 160, 175, 80), 1));
    painter.drawLine(capX + 3, lineY - 4, capX + capW - 3, lineY - 4);
    painter.drawLine(capX + 3, lineY - 1, capX + capW - 3, lineY - 1);
    painter.drawLine(capX + 3, lineY + 2, capX + capW - 3, lineY + 2);
}

// ═════════════════════════════════════════════════════
//  모터 레인지 페이더 (위치 직접 표현)
// ═════════════════════════════════════════════════════
void XTouchExtenderWidget::drawMotorFader(QPainter &painter, int x, int y, int w, int h,
                                           double position, double limitMin, double limitMax)
{
    int trackW = 5;
    int trackX = x + (w - trackW) / 2;

    // ─── 페이더 트랙 배경 ───
    QLinearGradient slotGrad(trackX - 2, y, trackX + trackW + 2, y);
    slotGrad.setColorAt(0.0, QColor(5, 5, 7));
    slotGrad.setColorAt(0.3, QColor(12, 12, 15));
    slotGrad.setColorAt(0.7, QColor(12, 12, 15));
    slotGrad.setColorAt(1.0, QColor(5, 5, 7));
    painter.setBrush(slotGrad);
    painter.setPen(QPen(QColor(8, 8, 10), 1));
    painter.drawRoundedRect(trackX - 2, y - 2, trackW + 4, h + 4, 3, 3);

    // 트랙 중앙
    painter.setBrush(QColor(18, 18, 22));
    painter.setPen(Qt::NoPen);
    painter.drawRect(trackX, y, trackW, h);

    // ─── 눈금 + 모터 레인지 라벨 ───
    double range = limitMax - limitMin;
    int numTicks = 11;
    QFont tickFont;
    tickFont.setPixelSize(7);
    tickFont.setFamily("Consolas");
    painter.setFont(tickFont);

    for (int i = 0; i <= numTicks; ++i) {
        int ty = y + h * i / numTicks;
        bool major = (i == 0 || i == numTicks || i == numTicks / 2);
        int tickLen = major ? w / 3 : w / 5;

        painter.setPen(QPen(major ? QColor(80, 80, 90) : QColor(50, 50, 55), 1));
        painter.drawLine(x, ty, x + tickLen, ty);
        painter.drawLine(x + w - tickLen, ty, x + w, ty);

        // 주요 눈금에 위치값 라벨 표시 (상단=max, 중앙=center, 하단=min)
        if (major) {
            double tickPos = limitMax - (range * i / numTicks);
            QString label = QString::number(tickPos, 'f', 2);
            painter.setPen(QColor(170, 170, 178, 180));
            painter.drawText(QRect(x + w + 2, ty - 5, 30, 10), Qt::AlignLeft | Qt::AlignVCenter, label);
        }
    }

    // ─── 페이더 캡 (모터 위치 기반) ───
    double normalized = 0.0;
    if (range > 0.0001) {
        normalized = (position - limitMin) / range;
    }
    normalized = qBound(0.0, normalized, 1.0);

    int capH = 20;
    int capW = w;
    int capY = y + h - static_cast<int>(normalized * (h - capH)) - capH;
    int capX = x;

    // 캡 그림자
    painter.setBrush(QColor(0, 0, 0, 80));
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(capX + 1, capY + 2, capW, capH, 2, 2);

    // 캡 몸체 (밝은 실버 - 활성화 강조)
    QLinearGradient capGrad(capX, capY, capX, capY + capH);
    capGrad.setColorAt(0.00, QColor(160, 160, 168));
    capGrad.setColorAt(0.15, QColor(125, 125, 133));
    capGrad.setColorAt(0.35, QColor(140, 140, 148));
    capGrad.setColorAt(0.50, QColor(155, 155, 163));
    capGrad.setColorAt(0.65, QColor(140, 140, 148));
    capGrad.setColorAt(0.85, QColor(125, 125, 133));
    capGrad.setColorAt(1.00, QColor(100, 100, 108));
    painter.setBrush(capGrad);
    painter.setPen(QPen(QColor(80, 80, 88), 1));
    painter.drawRoundedRect(capX, capY, capW, capH, 2, 2);

    // 캡 그립 라인
    int lineY = capY + capH / 2;
    painter.setPen(QPen(QColor(95, 95, 103), 1));
    painter.drawLine(capX + 3, lineY - 3, capX + capW - 3, lineY - 3);
    painter.drawLine(capX + 3, lineY, capX + capW - 3, lineY);
    painter.drawLine(capX + 3, lineY + 3, capX + capW - 3, lineY + 3);

    // 밝은 반사광
    painter.setPen(QPen(QColor(180, 180, 190, 80), 1));
    painter.drawLine(capX + 3, lineY - 4, capX + capW - 3, lineY - 4);
    painter.drawLine(capX + 3, lineY - 1, capX + capW - 3, lineY - 1);
    painter.drawLine(capX + 3, lineY + 2, capX + capW - 3, lineY + 2);

    // ─── 현재 위치값 표시 (캡 옆) ───
    painter.setPen(QColor(210, 210, 218));
    QFont posFont;
    posFont.setPixelSize(8);
    posFont.setBold(true);
    posFont.setFamily("Consolas");
    painter.setFont(posFont);
    painter.drawText(QRect(capX - 2, capY - 10, capW + 4, 10),
                     Qt::AlignCenter, QString::number(position, 'f', 2));
}

// ═════════════════════════════════════════════════════
//  버튼 (사각 스위치 스타일 - 크게)
// ═════════════════════════════════════════════════════
void XTouchExtenderWidget::drawButton(QPainter &painter, int x, int y, int w, int h, const QString &label, bool on, const QColor &onColor)
{
    // 사각 스위치 외곽 (눌린 느낌의 인셋 효과)
    painter.setPen(QPen(QColor(10, 10, 12), 1));
    painter.setBrush(QColor(15, 15, 18));
    painter.drawRect(x - 1, y - 1, w + 2, h + 2);

    // 버튼 본체
    QLinearGradient btnGrad(x, y, x, y + h);
    if (on) {
        // 켜진 상태: 밝은 색상 + 글로우
        btnGrad.setColorAt(0.0, onColor.lighter(140));
        btnGrad.setColorAt(0.3, onColor.lighter(110));
        btnGrad.setColorAt(0.7, onColor);
        btnGrad.setColorAt(1.0, onColor.darker(130));

        // 외부 글로우
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(onColor.red(), onColor.green(), onColor.blue(), 35));
        painter.drawRect(x - 2, y - 2, w + 4, h + 4);
    } else {
        // 꺼진 상태: 어두운 사각 스위치
        btnGrad.setColorAt(0.0, QColor(52, 52, 58));
        btnGrad.setColorAt(0.2, QColor(42, 42, 48));
        btnGrad.setColorAt(0.8, QColor(32, 32, 36));
        btnGrad.setColorAt(1.0, QColor(26, 26, 30));
    }

    QColor borderColor = on ? onColor.darker(150) : QColor(55, 55, 60);
    painter.setBrush(btnGrad);
    painter.setPen(QPen(borderColor, 1));
    painter.drawRect(x, y, w, h);

    // 상단 엣지 하이라이트 (3D 입체감)
    if (on) {
        painter.setPen(QPen(QColor(255, 255, 255, 60), 1));
    } else {
        painter.setPen(QPen(QColor(70, 70, 75), 1));
    }
    painter.drawLine(x + 1, y + 1, x + w - 1, y + 1);

    // 하단 그림자
    painter.setPen(QPen(QColor(0, 0, 0, 60), 1));
    painter.drawLine(x + 1, y + h - 1, x + w - 1, y + h - 1);

    // 버튼 텍스트
    painter.setPen(on ? QColor(255, 255, 255) : QColor(120, 120, 128));
    QFont btnFont;
    btnFont.setPixelSize(qMax(qMin(h - 6, 11), 8));
    btnFont.setBold(true);
    btnFont.setFamily("Arial");
    painter.setFont(btnFont);
    painter.drawText(QRect(x, y, w, h), Qt::AlignCenter, label);

    // 켜진 상태 LED 인디케이터 (작은 점)
    if (on) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 255, 255, 200));
        painter.drawEllipse(QPoint(x + w - 5, y + 5), 2, 2);
    }
}

// ═════════════════════════════════════════════════════
//  스크리블 스트립 (컬러 LCD 디스플레이)
// ═════════════════════════════════════════════════════
void XTouchExtenderWidget::drawScribbleStrip(QPainter &painter, int x, int y, int w, int h,
                                              const QString &text, const QString &valueText, const QColor &bgColor)
{
    // LCD 외곽 프레임
    painter.setBrush(QColor(5, 5, 5));
    painter.setPen(QPen(QColor(40, 40, 45), 1));
    painter.drawRoundedRect(x - 1, y - 1, w + 2, h + 2, 2, 2);

    // 채널별 다른 배경색
    QColor darkBg(bgColor.red() / 5, bgColor.green() / 5, bgColor.blue() / 5);
    QLinearGradient lcdGrad(x, y, x, y + h);
    lcdGrad.setColorAt(0.0, darkBg.lighter(130));
    lcdGrad.setColorAt(0.5, darkBg);
    lcdGrad.setColorAt(1.0, darkBg.darker(130));
    painter.setBrush(lcdGrad);
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(x, y, w, h, 1, 1);

    // LCD 스캔라인
    painter.setPen(QPen(QColor(0, 0, 0, 25), 1));
    for (int ly = y; ly < y + h; ly += 2) {
        painter.drawLine(x, ly, x + w, ly);
    }

    // 축 이름 (상단) - CH1 대신 축 이름 표시
    QColor textColor = bgColor.lighter(180);
    painter.setPen(textColor);
    QFont lcdFont;
    lcdFont.setPixelSize(qMin(h * 4 / 10, 11));
    lcdFont.setBold(true);
    lcdFont.setFamily("Consolas");
    painter.setFont(lcdFont);
    painter.drawText(QRect(x + 2, y + 1, w - 4, h / 2), Qt::AlignCenter, text);

    // 현재 위치 (하단) - 현재위치 값 표시
    QColor valueColor = bgColor.lighter(120);
    painter.setPen(valueColor);
    lcdFont.setPixelSize(qMin(h * 3 / 10, 9));
    lcdFont.setBold(false);
    painter.setFont(lcdFont);
    painter.drawText(QRect(x + 2, y + h / 2, w - 4, h / 2), Qt::AlignCenter, valueText);
}

// ═════════════════════════════════════════════════════
//  마우스 클릭 이벤트
// ═════════════════════════════════════════════════════
void XTouchExtenderWidget::mousePressEvent(QMouseEvent *event)
{
    int ch = channelAtPos(event->pos());
    if (ch >= 0) {
        m_selectedChannel = ch;
        emit channelClicked(ch);

        // 로터리 인코더 (LED 링) 영역 클릭 감지 → 부드러움 팝업
        if (m_knobRects[ch].contains(event->pos())) {
            showSmoothnessPopup(ch);
            update();
            return;
        }

        // LCD 스크리블 스트립 영역 클릭 감지
        if (m_scribbleRects[ch].contains(event->pos())) {
            emit scribbleClicked(ch);
        }

        // SEL 버튼 영역 클릭 감지 → 토글
        if (m_selBtnRects[ch].contains(event->pos())) {
            m_channels[ch].selectOn = !m_channels[ch].selectOn;
            emit selectToggled(ch, m_channels[ch].selectOn);
        }

        // 페이더 영역 드래그 시작 (SEL이 활성화된 채널만, 슬레이브 축은 제외)
        if (m_faderRects[ch].contains(event->pos()) && m_channels[ch].selectOn) {
            // 슬레이브 축인지 확인 (슬레이브 축은 터치 불가)
            if (m_channels[ch].mappedAxis >= 0 && m_slaveAxisChecker && m_slaveAxisChecker(m_channels[ch].mappedAxis)) {
                // 슬레이브 축은 드래그 불가 - 무시
                return;
            }
            
            m_draggingFader = true;
            m_draggingChannel = ch;

            // 클릭 위치에서 모터 위치 직접 계산
            const QRect &fr = m_faderRects[ch];
            double normalizedY = 1.0 - double(event->pos().y() - fr.y()) / double(fr.height());
            normalizedY = qBound(0.0, normalizedY, 1.0);

            if (m_channels[ch].mappedAxis >= 0) {
                // 매핑된 축: 모터 위치 직접 계산
                double lMin = m_channels[ch].limitMin;
                double lMax = m_channels[ch].limitMax;
                double targetPos = lMin + normalizedY * (lMax - lMin);
                m_channels[ch].currentPosition = targetPos;
                emit faderPositionChanged(ch, targetPos);
            } else {
                // 미매핑: 기존 MIDI 값
                int newValue = static_cast<int>(normalizedY * 127);
                m_channels[ch].faderValue = newValue;
                emit faderDragged(ch, newValue);
            }
            update();
        }

        update();
    }
    QWidget::mousePressEvent(event);
}

void XTouchExtenderWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_draggingFader && m_draggingChannel >= 0 && m_draggingChannel < NUM_CHANNELS) {
        const QRect &fr = m_faderRects[m_draggingChannel];
        double normalizedY = 1.0 - double(event->pos().y() - fr.y()) / double(fr.height());
        normalizedY = qBound(0.0, normalizedY, 1.0);

        auto &chan = m_channels[m_draggingChannel];
        if (chan.mappedAxis >= 0 && chan.selectOn) {
            // 매핑된 축: 모터 위치 직접 계산
            double targetPos = chan.limitMin + normalizedY * (chan.limitMax - chan.limitMin);
            if (qAbs(targetPos - chan.currentPosition) > 0.01) {
                chan.currentPosition = targetPos;
                emit faderPositionChanged(m_draggingChannel, targetPos);
                update();
            }
        } else {
            // 미매핑: MIDI 값
            int newValue = static_cast<int>(normalizedY * 127);
            if (newValue != chan.faderValue) {
                chan.faderValue = newValue;
                emit faderDragged(m_draggingChannel, newValue);
                update();
            }
        }
    }
    QWidget::mouseMoveEvent(event);
}

void XTouchExtenderWidget::mouseReleaseEvent(QMouseEvent *event)
{
    m_draggingFader = false;
    m_draggingChannel = -1;

    // 마우스를 놓으면 선택 하이라이트(파란 테두리) 해제
    // → 누르고 있을 때 / 축 매핑 메뉴가 열려 있을 때만 표시됨
    if (m_selectedChannel >= 0) {
        m_selectedChannel = -1;
        update();
    }

    QWidget::mouseReleaseEvent(event);
}

int XTouchExtenderWidget::channelAtPos(const QPoint &pos) const
{
    int w = width();
    int sideMargin = 4;
    int stripSpacing = 2;
    int availW = w - sideMargin * 2;
    int stripW = (availW - stripSpacing * (NUM_CHANNELS - 1)) / NUM_CHANNELS;

    int px = pos.x() - sideMargin;
    if (px < 0) return -1;

    int ch = px / (stripW + stripSpacing);
    if (ch >= 0 && ch < NUM_CHANNELS) return ch;
    return -1;
}

// ═════════════════════════════════════════════════════
//  DAMPING LEVEL 팝업 다이얼로그
// ═════════════════════════════════════════════════════
void XTouchExtenderWidget::showSmoothnessPopup(int channel)
{
    if (channel < 0 || channel >= NUM_CHANNELS) return;

    int oldValue = m_channels[channel].smoothness;

    QDialog dialog(this);
    dialog.setWindowTitle(QString("DAMPING LEVEL - %1").arg(m_channels[channel].channelName));
    dialog.setFixedSize(340, 200);
    dialog.setStyleSheet(
        "QDialog { background: #1a1a1e; border: 2px solid #444; }"
        "QLabel { color: #ddd; }"
        "QSlider::groove:horizontal {"
        "  background: #2a2a30; height: 10px; border-radius: 5px;"
        "  border: 1px solid #3a3a40;"
        "}"
        "QSlider::handle:horizontal {"
        "  background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #FFB840, stop:0.5 #FFA000, stop:1 #E08C00);"
        "  width: 20px; height: 20px; margin: -6px 0;"
        "  border-radius: 10px; border: 1px solid #CC8800;"
        "}"
        "QSlider::sub-page:horizontal {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "    stop:0 #CC7000, stop:1 #FFA000);"
        "  border-radius: 5px;"
        "}"
        "QPushButton {"
        "  background: #2a2a30; color: #ddd; border: 1px solid #555;"
        "  padding: 7px 22px; border-radius: 4px; font-weight: bold;"
        "}"
        "QPushButton:hover { background: #3a3a42; border: 1px solid #FFA000; }"
        "QPushButton:pressed { background: #444; }"
    );

    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(8);

    // 타이틀
    auto *titleLabel = new QLabel(
        QString("🎛  DAMPING LEVEL"), &dialog);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(
        "font-weight: bold; font-size: 14px; color: #FFA000;"
        "padding: 4px; background: transparent;");
    layout->addWidget(titleLabel);

    // 채널 이름
    auto *chLabel = new QLabel(
        QString("CH %1 : %2").arg(channel + 1).arg(m_channels[channel].channelName), &dialog);
    chLabel->setAlignment(Qt::AlignCenter);
    chLabel->setStyleSheet("font-size: 11px; color: #999; background: transparent;");
    layout->addWidget(chLabel);

    layout->addSpacing(6);

    // 슬라이더 행: [0] ═══●═══ [13]
    auto *sliderLayout = new QHBoxLayout();
    sliderLayout->setSpacing(8);

    auto *minLabel = new QLabel("0", &dialog);
    minLabel->setStyleSheet("font-weight: bold; font-size: 13px; color: #888; background: transparent;");
    minLabel->setFixedWidth(18);
    minLabel->setAlignment(Qt::AlignCenter);

    auto *slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(0, 13);
    slider->setValue(m_channels[channel].smoothness);
    slider->setTickPosition(QSlider::TicksBelow);
    slider->setTickInterval(1);
    slider->setMinimumHeight(28);

    auto *maxLabel = new QLabel("13", &dialog);
    maxLabel->setStyleSheet("font-weight: bold; font-size: 13px; color: #888; background: transparent;");
    maxLabel->setFixedWidth(22);
    maxLabel->setAlignment(Qt::AlignCenter);

    sliderLayout->addWidget(minLabel);
    sliderLayout->addWidget(slider, 1);
    sliderLayout->addWidget(maxLabel);
    layout->addLayout(sliderLayout);

    // 현재 값 표시 (큰 숫자)
    auto *valueLabel = new QLabel(QString::number(m_channels[channel].smoothness), &dialog);
    valueLabel->setAlignment(Qt::AlignCenter);
    valueLabel->setStyleSheet(
        "font-size: 28px; font-weight: bold; color: #FFA000;"
        "background: transparent; padding: 2px;");
    layout->addWidget(valueLabel);

    // 슬라이더 값 변경 시 실시간 미리보기
    connect(slider, &QSlider::valueChanged, this, [this, channel, valueLabel](int val) {
        valueLabel->setText(QString::number(val));
        m_channels[channel].smoothness = val;
        this->update();  // LED 링 실시간 미리보기
    });

    layout->addSpacing(4);

    // 확인/취소 버튼
    auto *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    auto *okBtn = new QPushButton("확인", &dialog);
    auto *cancelBtn = new QPushButton("취소", &dialog);
    okBtn->setFixedWidth(80);
    cancelBtn->setFixedWidth(80);
    connect(okBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    btnLayout->addWidget(okBtn);
    btnLayout->addSpacing(8);
    btnLayout->addWidget(cancelBtn);
    btnLayout->addStretch();
    layout->addLayout(btnLayout);

    // 팝업 위치: 노브 근처
    QPoint globalPos = mapToGlobal(m_knobRects[channel].center());
    dialog.move(globalPos.x() - dialog.width() / 2, globalPos.y() + 20);

    if (dialog.exec() == QDialog::Accepted) {
        emit smoothnessChanged(channel, m_channels[channel].smoothness);
    } else {
        // 취소 시 원래 값 복원
        m_channels[channel].smoothness = oldValue;
        update();
    }
}
