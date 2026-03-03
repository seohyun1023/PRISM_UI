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
#include <QSet>
#include <QKeyEvent>
#include <QEvent>
#include <QCheckBox>
#include <QDialog>
#include <QDoubleSpinBox>

#include "../../core/MotionData.h"
#include "../../core/AxisConfig.h"
#include "../../engine/EngineClient.h"
#include "../widgets/MotionPreviewWidget.h"

class XTouchExtenderWidget;

class RecordingHubPage : public QWidget
{
    Q_OBJECT

public:
    explicit RecordingHubPage(EngineClient *engine, QWidget *parent = nullptr);

    void setAxisModel(AxisConfigModel *model);
    void setSessionManager(SessionManager *sessionMgr);
    void setLinkWidget(class AxisLinkWidget *linkWidget);  // 슬레이브 축 체크용
    void updateMotorState(int axisNumber, const MotorState &state);
    void updateAxisRange(int axisNumber);  // 레인지 설정 변경 시 호출
    
    bool eventFilter(QObject *obj, QEvent *event) override;

signals:
    void recordingStarted(const QString &sessionId);
    void recordingStopped(const QString &sessionId);
    void motorStateChanged(int axisNumber, const MotorState &state);  // 조그운전 시뮬레이션용
    void sessionListChanged();  // 세션 목록이 변경되었을 때 (생성/삭제)

private slots:
    void onCreateSession();
    void onDuplicateSession();
    void onDeleteSession();
    void onSessionSelected();
    void onStartRecording();
    void onStopRecording();
    void onAddP2PPoint();
    void onRemoveP2PPoint();
    void onCaptureCurrentPosition();
    void onCaptureInitialPosition();
    void onP2PTableCellChanged(int row, int column);
    void onPlotP2PGraph();
    void onUpdateTimer();
    void onPlaybackTimer();  // 재생 진행 타이머
    void onSaveP2PData();
    void onSaveMidiData();
    void onPlayRecording();
    void onSystemStateChanged(SystemState state);
    void onJogSwitchToggled(bool checked);
    void onJogCW();
    void onJogCCW();
    void onJogStop();
    void onJogSimulationTimer();
    void onScrubSwitchToggled(bool checked);
    void onScrubTimeDragged(double time);
    void onScrubStarted();
    void onScrubFinished();
    void onAxisRightClicked(int axisNumber, const QPoint &globalPos);
    void onDeleteAxisData(int axisNumber);

private:
    void setupUi();
    void setupMidiTab();
    void setupP2PTab();
    void setupSessionPanel();
    void refreshSessionList();
    void refreshP2PTable();
    
    // 보간 곡선 샘플링 헬퍼 함수들
    double interpolatePosition(const QVector<QPair<double, double>> &points, 
                               double time,
                               MotionPreviewWidget::InterpolationType interpType);
    QVector<QPair<double, double>> sampleInterpolatedCurve(
        const QVector<QPair<double, double>> &points,
        MotionPreviewWidget::InterpolationType interpType,
        double sampleInterval = 0.01);

    EngineClient *m_engine;
    AxisConfigModel *m_axisModel = nullptr;
    SessionManager *m_sessionMgr = nullptr;

    // 세션 관리
    QListWidget *m_sessionList;
    QLineEdit *m_sessionNameEdit;
    QPushButton *m_createSessionBtn;
    QPushButton *m_duplicateSessionBtn;
    QPushButton *m_deleteSessionBtn;

    // 녹화 컨트롤
    QPushButton *m_startRecordBtn;  // REC 버튼
    QPushButton *m_stopRecordBtn;   // STOP 버튼
    QPushButton *m_playBtn;         // PLAY 버튼
    QPushButton *m_saveP2PBtn;      // P2P 모드용 저장 버튼
    QPushButton *m_saveMidiBtn;     // MIDI 모드용 저장 버튼 (SAVE)
    QLabel *m_recordStatusLabel;
    QLabel *m_recordTimerLabel;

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

    // MIDI 녹화 모드 (병합/덮어쓰기)
    QComboBox *m_midiRecordModeCombo;
    QLabel *m_midiRecordModeLabel;

    // P2P 모드
    QComboBox *m_p2pAxisCombo;
    QTableWidget *m_p2pPointTable;
    QComboBox *m_p2pInterpolationCombo;  // 보간 방식 선택
    QPushButton *m_captureCurrentBtn;  // 현재 위치 캡처 버튼
    QPushButton *m_captureInitialBtn;  // 초기 위치 캡처 버튼
    QPushButton *m_addPointBtn;
    QPushButton *m_removePointBtn;
    QPushButton *m_plotGraphBtn;  // 그래프 그리기 버튼
    
    // P2P 스크럽 이동
    QCheckBox *m_scrubSwitch = nullptr;  // 스크럽 이동 스위치
    bool m_isScrubbing = false;          // 스크럽 중 플래그

    // 조그운전
    QCheckBox *m_jogSwitch;  // 조그운전 스위치
    QDialog *m_jogDialog;  // 조그운전 팝업 다이얼로그
    QComboBox *m_jogAxisCombo;  // 축 선택
    QDoubleSpinBox *m_jogSpeedSpinBox;  // 속도 입력
    QPushButton *m_jogCWBtn;  // CW 버튼
    QPushButton *m_jogCCWBtn;  // CCW 버튼
    int m_currentJogAxis = -1;  // 현재 조그운전 중인 축
    
    // 조그 시뮬레이션
    QTimer *m_jogSimulationTimer;
    enum class JogDirection { None, CW, CCW };
    JogDirection m_currentJogDirection = JogDirection::None;
    qint64 m_lastJogUpdateTime = 0;

    // 모션 프리뷰 (실시간 녹화 그래프)
    MotionPreviewWidget *m_motionPreview;

    // 실시간 모니터링
    QTableWidget *m_motorStatusTable;

    QTimer *m_updateTimer;
    QTimer *m_playbackTimer;  // 재생 진행 타이머
    bool m_isRecording = false;
    bool m_isPlaying = false;
    QString m_currentSessionId;
    QString m_currentMotionId;  // 현재 재생 중인 모션 ID
    QMap<int, MotorState> m_motorStates;
    double m_recordingElapsed = 0.0;
    double m_playbackElapsed = 0.0;  // 재생 경과 시간
    double m_playbackDuration = 0.0;  // 재생 총 시간

    // MIDI 덮어쓰기 모드 추적
    MidiRecordMethod m_currentRecordMethod = MidiRecordMethod::NewLayer;
    QSet<int> m_overwriteActiveAxes;  // 현재 녹화 패스에서 실제로 움직인 축 번호
};

#endif // RECORDINGHUBPAGE_H
