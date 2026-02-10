#ifndef MOTIONBUILDERPAGE_H
#define MOTIONBUILDERPAGE_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QListWidget>
#include <QSlider>

#include "../../core/MotionData.h"
#include "../../core/AxisConfig.h"
#include "../../engine/EngineClient.h"

// 간단한 타임라인 위젯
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

class MotionBuilderPage : public QWidget
{
    Q_OBJECT

public:
    explicit MotionBuilderPage(EngineClient *engine, QWidget *parent = nullptr);

    void setAxisModel(AxisConfigModel *model);
    void setSessionManager(SessionManager *sessionMgr);

signals:
    void motionCreated(const QString &motionId);

private slots:
    void onSessionSelected();
    void onAxisSelected(int index);
    void onPointEdited(int row, int col);
    void onAddPoint();
    void onRemovePoint();
    void onSpeedChanged(double value);
    void onAxisEnableToggled(int axisNumber, bool enabled);
    void onExportMotion();
    void onPreview();

private:
    void setupUi();
    void refreshSessionList();
    void refreshPointTable();
    void refreshAxisEnableList();
    void updateTimeline();

    EngineClient *m_engine;
    AxisConfigModel *m_axisModel = nullptr;
    SessionManager *m_sessionMgr = nullptr;

    // 세션 선택
    QComboBox *m_sessionCombo;

    // 축 선택
    QComboBox *m_axisCombo;

    // 축별 사용 여부
    QGroupBox *m_axisEnableGroup;
    QMap<int, QCheckBox*> m_axisCheckBoxes;

    // 포인트 편집 테이블
    QTableWidget *m_pointTable;
    QPushButton *m_addPointBtn;
    QPushButton *m_removePointBtn;

    // 타임라인
    TimelineWidget *m_timeline;
    QSlider *m_timeSlider;
    QLabel *m_timeLabel;

    // 속도/구간 편집
    QDoubleSpinBox *m_speedSpin;
    QDoubleSpinBox *m_startTimeSpin;
    QDoubleSpinBox *m_endTimeSpin;

    // 출력
    QLineEdit *m_motionNameEdit;
    QPushButton *m_exportBtn;
    QPushButton *m_previewBtn;

    QString m_currentSessionId;
    int m_currentAxisNum = -1;
    MotionData m_workingMotion;
};

#endif // MOTIONBUILDERPAGE_H
