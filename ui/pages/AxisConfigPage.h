#ifndef AXISCONFIGPAGE_H
#define AXISCONFIGPAGE_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QSplitter>
#include <QDialog>
#include <QDialogButtonBox>

#include "../../core/AxisConfig.h"
#include "../../engine/EngineClient.h"
#include "../widgets/AxisLinkWidget.h"

// 축 상세 편집 팝업 다이얼로그 클래스
class AxisDetailDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AxisDetailDialog(QWidget *parent = nullptr);
    void loadAxis(const AxisConfig &axis);
    AxisConfig getAxis() const;
    bool validateForm();

signals:
    void applyRequested();

private slots:
    void onApply();

private:
    void setupUi();

    QLineEdit *m_nameEdit;
    QSpinBox *m_numberSpin;
    QComboBox *m_typeCombo;
    QDoubleSpinBox *m_gearRatioSpin;
    QCheckBox *m_sensorCheck;
    QComboBox *m_sensorDirectionCombo;
    QComboBox *m_controlModeCombo;
    QComboBox *m_stopErrorLevelCombo;
    QSpinBox *m_initOrderSpin;
    QDoubleSpinBox *m_allowedTorquePercentSpin;
    QDoubleSpinBox *m_maxTorqueSpin;  // 모터 최대 토크 입력 필드
    QDoubleSpinBox *m_brakeDelaySpin;
    QDoubleSpinBox *m_limitMinSpin;
    QDoubleSpinBox *m_limitMaxSpin;
    QDoubleSpinBox *m_initialPosSpin;
    QLabel *m_validationLabel;
};

class AxisConfigPage : public QWidget
{
    Q_OBJECT

public:
    explicit AxisConfigPage(EngineClient *engine, QWidget *parent = nullptr);

    void setAxisModel(AxisConfigModel *model);
    AxisConfigModel* axisModel() const;
    
    // 링크 위젯 접근 (슬레이브 축 체크용)
    AxisLinkWidget* linkWidget() const { return m_linkWidget; }
    
    // 레인지 설정 업데이트 (레인지 페이지에서 호출)
    void updateAxisRange(int axisNumber);

signals:
    void configurationChanged();

private slots:
    void onAddAxis();
    void onRemoveAxis();
    void onAxisSelected(int row, int col);
    void onDetailDialogApply();

private:
    void setupUi();
    void refreshTable();
    void applyChanges();  // 임시 모델을 실제 모델에 적용

    EngineClient *m_engine;
    AxisConfigModel *m_model = nullptr;
    AxisConfigModel m_tempModel;  // 임시 모델 (적용 전까지 변경사항 저장)

    // 축 리스트
    QTableWidget *m_axisTable;
    QPushButton *m_addButton;
    QPushButton *m_removeButton;

    // 상세 편집 팝업
    AxisDetailDialog *m_detailDialog;

    // 축 링크 위젯
    AxisLinkWidget *m_linkWidget;

    int m_selectedIndex = -1;
};

#endif // AXISCONFIGPAGE_H
