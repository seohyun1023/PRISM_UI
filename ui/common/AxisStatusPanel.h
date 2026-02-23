#ifndef AXISSTATUSPANEL_H
#define AXISSTATUSPANEL_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QMap>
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

private:
    void setupUi();
    void updateAxisDisplay(int axisNumber);
    QString getStatusText(const MotorState &state) const;
    QString getStatusColor(const MotorState &state) const;

    QVBoxLayout *m_mainLayout;
    QScrollArea *m_scrollArea;
    QWidget *m_contentWidget;
    QVBoxLayout *m_contentLayout;

    AxisConfigModel *m_axisModel;
    QMap<int, MotorState> m_motorStates;
    QMap<int, QWidget*> m_axisWidgets;  // 각 축별 위젯 저장
};

#endif // AXISSTATUSPANEL_H
