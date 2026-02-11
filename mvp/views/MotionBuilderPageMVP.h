#ifndef MOTIONBUILDERPAGE_MVP_H
#define MOTIONBUILDERPAGE_MVP_H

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
#include <QLineEdit>

#include "../../core/MotionData.h"
#include "../../core/AxisConfig.h"
#include "../../engine/EngineClient.h"
#include "IMotionBuilderView.h"
#include "TimelineWidget.h"
#include "../presenters/MotionBuilderPresenter.h"
#include "../models/MotionBuilderModel.h"

/**
 * @class MotionBuilderPageMVP
 * @brief MVP 패턴을 적용한 MotionBuilder UI
 * 
 * 이 클래스는 순수 UI 표시만 담당합니다.
 * 비즈니스 로직은 Presenter가 처리합니다.
 */
class MotionBuilderPageMVP : public QWidget, public IMotionBuilderView
{
    Q_OBJECT

public:
    explicit MotionBuilderPageMVP(EngineClient *engine, QWidget *parent = nullptr);
    ~MotionBuilderPageMVP();

    // Presenter와 Model 설정
    void setPresenter(MotionBuilderPresenter *presenter);
    void setModel(MotionBuilderModel *model);

    // IMotionBuilderView 구현
    void updateSessionList(SessionManager *sessionMgr) override;
    void updateAxisList(AxisConfigModel *model) override;
    void updatePointTable(const QVector<EditingPoint> &points) override;
    void updateTimeline(const QVector<EditingPoint> &points, double duration) override;
    void updateAxisEnableCheckboxes(const MotionData &motion) override;
    void updateDuration(double duration) override;
    void setMotionName(const QString &name) override;
    void setExportButtonEnabled(bool enabled) override;
    void setStatusText(const QString &text) override;
    void showValidationError(const QString &message) override;
    QString getMotionName() const override;

signals:
    void motionCreated(const QString &motionId);

private slots:
    // UI 이벤트 처리
    void onSessionComboChanged(int index);
    void onAxisComboChanged(int index);
    void onPointTableEdited(int row, int col);
    void onAddPointClicked();
    void onRemovePointClicked();
    void onSpeedSpinChanged(double value);
    void onAxisCheckBoxToggled(int axisNumber, bool enabled);
    void onExportButtonClicked();
    void onPreviewButtonClicked();
    void onMotionNameEdited(const QString &text);
    void onTimeSliderMoved(int value);

    // Presenter 신호 처리
    void onMotionCreated(const QString &motionId);
    void onPreviewRequested(const MotionData &motion);
    void onValidationError(const QString &message);

private:
    void setupUi();
    void connectSignals();
    int getCurrentAxisNumber() const;
    int getCurrentSelectedPointRow() const;

    // 멤버
    EngineClient *m_engine;
    MotionBuilderPresenter *m_presenter = nullptr;
    MotionBuilderModel *m_model = nullptr;

    // UI 컴포넌트
    QComboBox *m_sessionCombo;
    QComboBox *m_axisCombo;
    QGroupBox *m_axisEnableGroup;
    QMap<int, QCheckBox*> m_axisCheckBoxes;
    QTableWidget *m_pointTable;
    QPushButton *m_addPointBtn;
    QPushButton *m_removePointBtn;
    TimelineWidget *m_timeline;
    QSlider *m_timeSlider;
    QLabel *m_timeLabel;
    QDoubleSpinBox *m_speedSpin;
    QLineEdit *m_motionNameEdit;
    QPushButton *m_exportBtn;
    QPushButton *m_previewBtn;
    QLabel *m_statusLabel;

    // 상태
    bool m_uiLocked = false;  // 업데이트 중일 때 신호 무시
};

#endif // MOTIONBUILDERPAGE_MVP_H
