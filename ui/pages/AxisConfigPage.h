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

#include "../../core/AxisConfig.h"
#include "../../engine/EngineClient.h"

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
    void onApplyChanges();
    void onSendToEngine();

private:
    void setupUi();
    void refreshTable();
    void loadAxisToForm(int index);
    void saveFormToAxis(int index);
    bool validateForm();
    void showDiff();

    EngineClient *m_engine;
    AxisConfigModel *m_model = nullptr;

    // 축 리스트
    QTableWidget *m_axisTable;
    QPushButton *m_addButton;
    QPushButton *m_removeButton;

    // 상세 편집 폼
    QLineEdit *m_nameEdit;
    QSpinBox *m_numberSpin;
    QComboBox *m_typeCombo;
    QDoubleSpinBox *m_gearRatioSpin;
    QCheckBox *m_sensorCheck;
    QComboBox *m_controlModeCombo;
    QComboBox *m_stopErrorLevelCombo;
    QSpinBox *m_initOrderSpin;
    QDoubleSpinBox *m_allowedTorquePercentSpin;
    QDoubleSpinBox *m_brakeDelaySpin;
    QDoubleSpinBox *m_limitMinSpin;
    QDoubleSpinBox *m_limitMaxSpin;
    QDoubleSpinBox *m_initialPosSpin;

    QPushButton *m_applyButton;
    QPushButton *m_sendButton;
    QLabel *m_diffLabel;
    QLabel *m_validationLabel;

    int m_selectedIndex = -1;
};

#endif // AXISCONFIGPAGE_H
