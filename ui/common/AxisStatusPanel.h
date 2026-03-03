#ifndef AXISSTATUSPANEL_H
#define AXISSTATUSPANEL_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QMap>
#include <QTimer>
#include "../../core/MotorState.h"
#include "../../core/AxisConfig.h"

class AxisStatusPanel : public QWidget
{
    Q_OBJECT

public:
    explicit AxisStatusPanel(QWidget *parent = nullptr);

    void setAxisModel(AxisConfigModel *model);
    void updateMotorState(int axisNumber, const MotorState &state);
    void clearStates();

private slots:
    void onUpdateTimer();

private:
    void setupUi();
    void rebuildAxisWidgets();
    void updateAxisDisplay(int axisNumber);
    void updateAllAxisDisplays();

    QVBoxLayout *m_mainLayout;
    QWidget *m_contentWidget;
    QGridLayout *m_gridLayout;
    QTimer *m_updateTimer;

    AxisConfigModel *m_axisModel;
    QMap<int, MotorState> m_motorStates;

    // 각 축별 라벨 저장
    struct AxisLabels {
        QLabel *posValue;
        QLabel *torqueValue;
    };
    QMap<int, AxisLabels> m_axisLabels;
};

#endif // AXISSTATUSPANEL_H
