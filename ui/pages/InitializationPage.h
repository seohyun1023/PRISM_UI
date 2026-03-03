#ifndef INITIALIZATIONPAGE_H
#define INITIALIZATIONPAGE_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QTextEdit>
#include <QGroupBox>
#include <QListWidget>
#include <QCheckBox>
#include <QSpinBox>

#include "../../core/AxisConfig.h"
#include "../../core/InitOptions.h"
#include "../../engine/EngineClient.h"

// 축 초기화 상태
struct AxisInitState {
    int axisNumber = -1;
    QString axisName;
    int initOrder = 0;          // 초기화 순서
    bool sensorEnabled = false; // 센서 사용 여부 (개요 표시용)
    int currentStep = 0;
    int totalSteps = 7;  // 7단계 프로세스
    double progress = 0.0;
    bool completed = false;
    bool failed = false;
    bool skipped = false;       // 에러 건너뛰기로 건너뛴 축
    int retryCount = 0;         // 재시도 횟수
    QString failReason;
    QString currentStepName;  // 현재 단계 이름
};

class InitializationPage : public QWidget
{
    Q_OBJECT

public:
    explicit InitializationPage(EngineClient *engine, QWidget *parent = nullptr);

    void setAxisModel(AxisConfigModel *model);
    void setInitProgress(int axisNumber, int step, double progress);
    void setInitCompleted(int axisNumber);
    void setInitFailed(int axisNumber, const QString &reason);
    bool allInitialized() const;

signals:
    void initializationComplete();

private slots:
    void onInitAll();
    void onInitSelected();
    void onForceInit();
    void onMoveUp();
    void onMoveDown();

private:
    void setupUi();
    void refreshAxisList();
    void updateProgressDisplay();
    void updateOverviewDisplay();

    EngineClient *m_engine;
    AxisConfigModel *m_model = nullptr;

    // 시퀀스 순서
    QListWidget *m_sequenceList;
    QPushButton *m_moveUpBtn;
    QPushButton *m_moveDownBtn;

    // 초기화 단계 개요 테이블
    QTableWidget *m_overviewTable;

    // 초기화 상태 표시
    QTableWidget *m_statusTable;
    QLabel *m_overallProgressLabel;
    QProgressBar *m_overallProgressBar;

    // 실패 정보
    QTextEdit *m_logTextEdit;

    // 명령 버튼
    QPushButton *m_initAllBtn;
    QPushButton *m_initSelectedBtn;
    QPushButton *m_forceInitBtn;

    // 초기화 옵션 UI
    QGroupBox *m_optionsGroup;
    QCheckBox *m_parallelInitCheck;
    QCheckBox *m_autoRetryCheck;
    QCheckBox *m_skipOnErrorCheck;
    QCheckBox *m_skipInitializedCheck;
    QCheckBox *m_detailedLogCheck;
    QCheckBox *m_parallelBrakeCheck;
    QSpinBox *m_maxRetrySpin;
    QSpinBox *m_retryDelaySpin;

    QMap<int, AxisInitState> m_initStates;
    InitOptions m_currentOptions;
    
    InitOptions getInitOptions() const;
};

#endif // INITIALIZATIONPAGE_H
