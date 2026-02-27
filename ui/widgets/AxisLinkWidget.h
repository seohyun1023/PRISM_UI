#ifndef AXISLINKWIDGET_H
#define AXISLINKWIDGET_H

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QTableWidget>
#include <QGroupBox>
#include <QLabel>
#include <QMap>
#include <QList>
#include "../../core/AxisConfig.h"
#include "../../engine/EngineClient.h"
#include "../../core/MotorState.h"

// 축 링크 정보 구조체 (마스터-슬레이브)
struct AxisLink {
    int masterAxis;      // 마스터 축 번호
    int slaveAxis;      // 슬레이브 축 번호
    double masterMin;   // 마스터 축 최소값
    double masterMax;   // 마스터 축 최대값
    double slaveMin;    // 슬레이브 축 최소값
    double slaveMax;    // 슬레이브 축 최대값
};

class AxisLinkWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AxisLinkWidget(EngineClient *engine, QWidget *parent = nullptr);
    
    void setAxisModel(AxisConfigModel *model);
    void updateMotorState(int axisNumber, const MotorState &state);
    
    // 레인지 설정 업데이트 (레인지 페이지에서 호출)
    void updateAxisRange(int axisNumber);
    
    // 슬레이브 축인지 확인하는 메서드
    bool isSlaveAxis(int axisNumber) const;
    int getMasterAxisForSlave(int slaveAxis) const;  // 슬레이브 축의 마스터 축 번호 반환
    AxisLink getLinkForSlave(int slaveAxis) const;  // 슬레이브 축의 링크 정보 반환
    double calculateMasterPositionFromSlave(const AxisLink &link, double slavePosition) const;  // 슬레이브 위치에서 마스터 위치 역계산

signals:
    void linkCreated(int sourceAxis, int targetAxis);
    void linkRemoved(int sourceAxis, int targetAxis);

private slots:
    void onAddLink();
    void onRemoveLink();
    void refreshAxisCombo();
    void refreshLinkTable();

private:
    void setupUi();
    double calculateLinkedPosition(const AxisLink &link, double masterPosition);
    QList<AxisLink> getSlaveLinksForMaster(int masterAxis);
    QList<int> getSlaveAxesForMaster(int masterAxis);
    
    EngineClient *m_engine;
    AxisConfigModel *m_model = nullptr;
    QList<AxisLink> m_links;  // 링크 목록
    
    QComboBox *m_masterAxisCombo;
    QComboBox *m_slaveAxisCombo;
    QPushButton *m_addLinkButton;
    QTableWidget *m_linkTable;
    
    QMap<int, MotorState> m_motorStates;  // 현재 모터 상태 저장
    bool m_isUpdating = false;  // 무한 루프 방지 플래그
};

#endif // AXISLINKWIDGET_H
