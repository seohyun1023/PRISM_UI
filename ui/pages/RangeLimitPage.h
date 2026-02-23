#ifndef RANGELIMITPAGE_H
#define RANGELIMITPAGE_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QProgressBar>
#include <QGroupBox>
#include <QComboBox>
#include <QGridLayout>
#include <QTimer>
#include <QPainter>
#include <QVector>
#include <QPaintEvent>

#include "../../core/AxisConfig.h"
#include "../../engine/EngineClient.h"

// ─── 토크 실시간 그래프 위젯 ───
class TorqueGraphWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TorqueGraphWidget(QWidget *parent = nullptr);

    void addTorqueValue(double torque);
    void clear();
    void setMaxSamples(int n) { m_maxSamples = n; update(); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<double> m_torqueHistory;
    int m_maxSamples = 200;          // 화면에 보여줄 최대 샘플 수
    double m_minTorque = -5.0;       // Y축 최소
    double m_maxTorque =  5.0;       // Y축 최대
};

// ─── 범위 게이지 위젯 (리미트점, 초기위치, 현재위치 표시) ───
class RangeGaugeWidget : public QWidget
{
    Q_OBJECT
public:
    explicit RangeGaugeWidget(QWidget *parent = nullptr);

    void setRange(double min, double max);
    void setCurrentPosition(double pos);
    void setInitialPosition(double pos);
    void setLimitMin(double min);
    void setLimitMax(double max);

signals:
    void limitMinChanged(double value);
    void limitMaxChanged(double value);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    enum DragHandle { None, MinHandle, MaxHandle };
    double m_rangeMin = 0.0;
    double m_rangeMax = 100.0;
    double m_currentPos = 0.0;
    double m_initialPos = 0.0;
    double m_limitMin = 0.0;
    double m_limitMax = 100.0;
    
    DragHandle m_dragHandle = None;
    QPoint m_lastMousePos;
    
    DragHandle getHandleAt(const QPoint &pos);
    double valueFromX(int x);
    int xFromValue(double value);
};

class RangeLimitPage : public QWidget
{
    Q_OBJECT

public:
    explicit RangeLimitPage(EngineClient *engine, QWidget *parent = nullptr);

    void setAxisModel(AxisConfigModel *model);
    void updateMotorState(int axisNumber, const MotorState &state);

signals:
    void rangeConfigured(int axisNumber);
    void motorStateChanged(int axisNumber, const MotorState &state);

private slots:
    void onAxisSelected(int row, int col);
    void onZeroSet();
    void onMoveToInitialPosition();
    void onMoveToLimitMin();
    void onMoveToLimitMax();
    void onSaveInitialPosition();
    void onSaveLimitMin();
    void onSaveLimitMax();
    void onApplyRange();
    void onJogCW();
    void onJogCCW();
    void onJogStop();
    void onJogCWReleased();
    void onJogCCWReleased();
    void onJogSimulationTimer();
    void onMockTorqueTimer();

private:
    void setupUi();
    void refreshTable();
    void updatePositionDisplay(int axisNumber);

    EngineClient *m_engine;
    AxisConfigModel *m_model = nullptr;
    int m_selectedAxis = -1;

    QTableWidget *m_axisTable;
    QLabel *m_selectedAxisLabel;

    // 위치 표시
    QLabel *m_currentPosLabel;
    QLabel *m_currentTorqueLabel;
    RangeGaugeWidget *m_rangeGauge;
    QLabel *m_rangeWarningLabel;

    // 토크 그래프
    TorqueGraphWidget *m_torqueGraph;

    // 설정 입력
    QDoubleSpinBox *m_limitMinSpin;
    QDoubleSpinBox *m_limitMaxSpin;
    QDoubleSpinBox *m_initialPosSpin;

    QPushButton *m_zeroSetBtn;
    QPushButton *m_moveLimitMinBtn;     // 리미트 Min 이동 버튼
    QPushButton *m_moveLimitMaxBtn;     // 리미트 Max 이동 버튼
    QPushButton *m_moveInitPosBtn;      // 초기위치 이동 버튼
    QPushButton *m_saveLimitMinBtn;     // 리미트 Min 저장 버튼
    QPushButton *m_saveLimitMaxBtn;    // 리미트 Max 저장 버튼
    QPushButton *m_saveInitPosBtn;      // 초기위치 저장 버튼
    QPushButton *m_applyBtn;

    // 조그운전 UI
    QPushButton *m_jogCWBtn;
    QPushButton *m_jogCCWBtn;
    QPushButton *m_jogStopBtn;
    QDoubleSpinBox *m_jogVelocitySpin;

    QMap<int, MotorState> m_motorStates;
    
    // 조그 시뮬레이션
    QTimer *m_jogSimulationTimer;
    enum class JogDirection { None, CW, CCW };
    JogDirection m_currentJogDirection = JogDirection::None;
    qint64 m_lastJogUpdateTime = 0;

    // Mock 토크 데이터
    QTimer *m_mockTorqueTimer;
    double m_mockTorquePhase = 0.0;

    // 경고 및 정지 관리
    bool m_limitWarningAcknowledged = false;  // 리미트 경고 확인 여부
    bool m_torqueWarningAcknowledged = false;  // 토크 경고 확인 여부
    bool m_isLimitExceeded = false;            // 리미트 초과 여부
    bool m_isTorqueExceeded = false;           // 토크 초과 여부
    
    void checkLimitAndTorque(int axisNumber);
    void stopAllMotion(int axisNumber);
};

#endif // RANGELIMITPAGE_H
