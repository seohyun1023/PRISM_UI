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

    EngineClient *m_engine;
    AxisConfigModel *m_model = nullptr;

    // 축 리스트
    QTableWidget *m_axisTable;
    QPushButton *m_addButton;
    QPushButton *m_removeButton;

    // 상세 편집 팝업
    AxisDetailDialog *m_detailDialog;

    int m_selectedIndex = -1;
};

#endif // AXISCONFIGPAGE_H
