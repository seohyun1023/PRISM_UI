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

#include "../../core/AxisConfig.h"
#include "../../engine/EngineClient.h"

// 축 초기화 상태
struct AxisInitState {
    int axisNumber = -1;
    QString axisName;
    int currentStep = 0;
    int totalSteps = 3;
    double progress = 0.0;
    bool completed = false;
    bool failed = false;
    QString failReason;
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
    void onHomeReturn();
    void onLimitSearch();
    void onMoveUp();
    void onMoveDown();

private:
    void setupUi();
    void refreshAxisList();
    void updateProgressDisplay();

    EngineClient *m_engine;
    AxisConfigModel *m_model = nullptr;

    // 시퀀스 순서
    QListWidget *m_sequenceList;
    QPushButton *m_moveUpBtn;
    QPushButton *m_moveDownBtn;

    // 초기화 상태 표시
    QTableWidget *m_statusTable;
    QLabel *m_overallProgressLabel;
    QProgressBar *m_overallProgressBar;

    // 실패 정보
    QTextEdit *m_logTextEdit;

    // 명령 버튼
    QPushButton *m_initAllBtn;
    QPushButton *m_initSelectedBtn;
    QPushButton *m_homeReturnBtn;
    QPushButton *m_limitSearchBtn;

    QMap<int, AxisInitState> m_initStates;
};

#endif // INITIALIZATIONPAGE_H
