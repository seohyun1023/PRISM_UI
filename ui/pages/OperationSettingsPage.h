#ifndef OPERATIONSETTINGSPAGE_H
#define OPERATIONSETTINGSPAGE_H

#include <QWidget>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QListWidget>
#include <QTextEdit>
#include <QButtonGroup>
#include <QTimer>

#include "../../engine/EngineClient.h"
#include "../../core/MotionData.h"
#include "../../core/AxisConfig.h"
#include "../../ui/widgets/MotionPreviewWidget.h"

// 운용 모드
enum class OperationMode {
    Manual,     // 수동 운용
    Automatic   // 자동 운용
};

// 재생 순서
enum class PlaybackOrder {
    Sequential,  // 순차 재생
    Random,      // 무작위 재생
    Shuffle      // 셔플 재생
};

// 반복 모드
enum class RepeatMode {
    Once,        // 1회 실행
    Count,       // 횟수 지정
    Infinite     // 무한 반복
};

// 플레이리스트 항목
struct PlaylistItem {
    QString motionId;
    QString motionName;
    double duration;
    
    bool operator==(const PlaylistItem &other) const {
        return motionId == other.motionId;
    }
};

// 운용 설정 데이터
struct OperationSettings {
    OperationMode operationMode = OperationMode::Manual;
    PlaybackOrder playbackOrder = PlaybackOrder::Sequential;
    double motionDelay = 1.0;  // 모션 간 딜레이 (초)
    RepeatMode repeatMode = RepeatMode::Once;
    int repeatCount = 1;       // 반복 횟수
    
    QJsonObject toJson() const;
    static OperationSettings fromJson(const QJsonObject &json);
};

class OperationSettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit OperationSettingsPage(EngineClient *engine, QWidget *parent = nullptr);
    
    void setSessionManager(SessionManager *sessionMgr);
    void setAxisModel(AxisConfigModel *axisModel);
    
    OperationSettings currentSettings() const;
    void setSettings(const OperationSettings &settings);
    
    // 플레이리스트 관리
    void addMotionToPlaylist(const QString &motionId);
    void removeMotionFromPlaylist(int index);
    void clearPlaylist();
    QVector<PlaylistItem> getPlaylist() const;
    
    // 운용 상태 업데이트
    void updateSystemStatus(const QString &systemStatus, const QString &mode, 
                           const QString &playlistStatus, const QString &currentMotion, int loop);
    void updateReadyConditions(bool noFatalError, bool allAxesAtHome, bool initComplete);
    
    // 모션 프리뷰 갱신 (외부에서 호출 가능)
    void updateMotionPreview();
    
signals:
    void settingsChanged();
    void motorStateChanged(int axisNumber, const MotorState &state);
    void playlistChanged();

public slots:
    void onSystemStateChanged(SystemState state);

private slots:
    void onOperationModeChanged(int id);
    void onAddMotion();
    void onRemoveMotion();
    void onPlaylistItemSelectionChanged();
    void onPlaylistItemMoved(int from, int to);
    void onPlaybackOrderChanged(int index);
    void onMotionDelayChanged(double value);
    void onRepeatModeChanged(int id);
    void onRepeatCountChanged(int value);
    void onStartPlayback();
    void onStopPlayback();
    void onPausePlayback();
    void updatePlaybackStatus();
    void onPlayPreview();
    void onStopPreview();
    void updatePreviewPlayback();

private:
    void setupUi();
    void loadSettingsToForm(const OperationSettings &settings);
    void updatePlaylistDisplay();
    void startAutomaticPlayback();
    void stopAutomaticPlayback();
    void playNextMotion();
    void checkReadyConditions();
    
    EngineClient *m_engine;
    SessionManager *m_sessionMgr;
    AxisConfigModel *m_axisModel;
    OperationSettings m_settings;
    
    // UI 컴포넌트
    MotionPreviewWidget *m_motionPreview;
    
    // 운용 모드
    QGroupBox *m_operationModeGroup;
    QButtonGroup *m_operationModeGroupBtn;
    QRadioButton *m_manualModeRadio;
    QRadioButton *m_automaticModeRadio;
    
    // 현재 운용 상태
    QGroupBox *m_statusGroup;
    QLabel *m_systemStatusLabel;
    QLabel *m_modeLabel;
    QLabel *m_playlistStatusLabel;
    QLabel *m_currentMotionLabel;
    QLabel *m_loopLabel;
    
    // READY 조건
    QLabel *m_readyCondition1;
    QLabel *m_readyCondition2;
    QLabel *m_readyCondition3;
    QLabel *m_readyMessage;
    
    // 플레이리스트 관리
    QGroupBox *m_playlistGroup;
    QListWidget *m_playlistList;
    QPushButton *m_addMotionBtn;
    QPushButton *m_removeMotionBtn;
    QPushButton *m_moveUpBtn;
    QPushButton *m_moveDownBtn;
    QComboBox *m_playbackOrderCombo;
    QDoubleSpinBox *m_motionDelaySpin;
    
    // 반복 설정
    QGroupBox *m_repeatGroup;
    QButtonGroup *m_repeatModeGroupBtn;
    QRadioButton *m_repeatOnceRadio;
    QRadioButton *m_repeatCountRadio;
    QSpinBox *m_repeatCountSpin;
    QRadioButton *m_repeatInfiniteRadio;
    
    // 실행 조건
    QGroupBox *m_executionConditionGroup;
    QTextEdit *m_executionConditionText;
    
    // 재생 컨트롤
    QPushButton *m_playBtn;
    QPushButton *m_stopBtn;
    QLabel *m_playbackStatusLabel;
    QLabel *m_playbackTimerLabel;
    
    // 플레이리스트 데이터
    QVector<PlaylistItem> m_playlist;
    
    // 재생 관련
    QTimer *m_playbackTimer;
    QTimer *m_statusUpdateTimer;
    bool m_isPlaying;
    bool m_isPaused;
    int m_currentPlaylistIndex;
    double m_currentMotionElapsed;
    double m_currentMotionDuration;
    double m_playbackElapsed;
    double m_playbackDuration;
    int m_currentLoop;
    int m_totalLoops;
    QString m_currentMotionId;
    
    // 상태
    bool m_noFatalError;
    bool m_allAxesAtHome;
    bool m_initComplete;
};

#endif // OPERATIONSETTINGSPAGE_H
