#ifndef RECORDINGHUBPAGE_H
#define RECORDINGHUBPAGE_H

#include <QWidget>
#include <QTabWidget>
#include <QPushButton>
#include <QLabel>
#include <QTableWidget>
#include <QComboBox>
#include <QListWidget>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QTimer>
#include <QScrollArea>

#include "../../core/MotionData.h"
#include "../../core/AxisConfig.h"
#include "../../engine/EngineClient.h"

class XTouchExtenderWidget;
class MotionPreviewWidget;

class RecordingHubPage : public QWidget
{
    Q_OBJECT

public:
    explicit RecordingHubPage(EngineClient *engine, QWidget *parent = nullptr);

    void setAxisModel(AxisConfigModel *model);
    void setSessionManager(SessionManager *sessionMgr);
    void updateMotorState(int axisNumber, const MotorState &state);

signals:
    void recordingStarted(const QString &sessionId);
    void recordingStopped(const QString &sessionId);

private slots:
    void onCreateSession();
    void onDeleteSession();
    void onSessionSelected();
    void onStartRecording();
    void onStopRecording();
    void onAddP2PPoint();
    void onRemoveP2PPoint();
    void onUpdateTimer();

private:
    void setupUi();
    void setupMidiTab();
    void setupP2PTab();
    void setupSessionPanel();
    void refreshSessionList();
    void refreshP2PTable();

    EngineClient *m_engine;
    AxisConfigModel *m_axisModel = nullptr;
    SessionManager *m_sessionMgr = nullptr;

    // 세션 관리
    QListWidget *m_sessionList;
    QLineEdit *m_sessionNameEdit;
    QComboBox *m_modeCombo;
    QPushButton *m_createSessionBtn;
    QPushButton *m_deleteSessionBtn;

    // 녹화 컨트롤
    QPushButton *m_startRecordBtn;
    QPushButton *m_stopRecordBtn;
    QLabel *m_recordStatusLabel;
    QLabel *m_recordTimerLabel;

    // E-Stop (상시 노출)
    QPushButton *m_estopButton;

    // 탭 위젯
    QTabWidget *m_modeTab;

    // MIDI 모드
    QLabel *m_midiStatusLabel;
    QTableWidget *m_midiMonitorTable;
    XTouchExtenderWidget *m_xtouchWidget;
    QTableWidget *m_midiMappingTable;
    QComboBox *m_midiDeviceCombo;
    QPushButton *m_midiRefreshBtn;
    QPushButton *m_midiConnectBtn;

    // P2P 모드
    QComboBox *m_p2pAxisCombo;
    QTableWidget *m_p2pPointTable;
    QDoubleSpinBox *m_p2pTimeSpin;
    QDoubleSpinBox *m_p2pPosSpin;
    QPushButton *m_addPointBtn;
    QPushButton *m_removePointBtn;
    QPushButton *m_captureCurrentBtn;

    // 모션 프리뷰 (실시간 녹화 그래프)
    MotionPreviewWidget *m_motionPreview;

    // 실시간 모니터링
    QTableWidget *m_motorStatusTable;

    QTimer *m_updateTimer;
    bool m_isRecording = false;
    QString m_currentSessionId;
    QMap<int, MotorState> m_motorStates;
    double m_recordingElapsed = 0.0;
};

#endif // RECORDINGHUBPAGE_H
