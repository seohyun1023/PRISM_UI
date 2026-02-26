#ifndef MOTIONBUILDERPAGE_H
#define MOTIONBUILDERPAGE_H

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
#include <QUuid>
#include <QTimer>

#include "../../core/MotionData.h"
#include "../../core/AxisConfig.h"
#include "../../core/MotorState.h"
#include "../../engine/EngineClient.h"
#include "../../ui/widgets/MotionPreviewWidget.h"

// 타임라인 항목 구조체
struct TimelineItem {
    QString itemId;              // 항목 고유 ID
    QString sessionId;           // 원본 세션 ID
    QString name;               // 항목 이름
    RecordingMode type;          // MIDI 또는 P2P
    double startTime = 0.0;     // 시작 시간 (초)
    double duration = 0.0;      // 길이 (초)
    
    TimelineItem() {
        itemId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    }
};

class MotionBuilderPage : public QWidget
{
    Q_OBJECT

public:
    explicit MotionBuilderPage(EngineClient *engine, QWidget *parent = nullptr);

    void setAxisModel(AxisConfigModel *model);
    void setSessionManager(SessionManager *sessionMgr);
    void updateSessionList();  // 외부에서 세션 목록 갱신을 위한 public 메서드

signals:
    void motionCreated(const QString &motionId);
    void motorStateChanged(int axisNumber, const MotorState &state);  // 모션 재생 시 모터 상태 업데이트

private slots:
    // 세션 추가
    void onSessionDoubleClicked(QListWidgetItem *item);
    void onAddSessionToTimeline();
    
    // 타임라인 관리
    void onTimelineItemSelected();
    void onDeleteTimelineItem();
    void onSelectAllTimelineItems();
    void onDeleteAllTimelineItems();
    void onMoveTimelineItemUp();
    void onMoveTimelineItemDown();
    void onStartTimeChanged(double time);
    
    // 병합 및 정렬
    void onMergeItems();        // 병합 (동시 실행)
    void onSequentialSort();    // 순차 정렬
    
    // 모션 생성 및 관리
    void onGenerateMotion();
    void onDeleteMotion();
    void onDuplicateMotion();
    void onExportMotion();
    
    // 재생
    void onPlayMotion();
    void onPlayPreview();  // 좌측하단 재생 버튼 (모션프리뷰 데이터 재생)
    void onStopPlayback();  // 재생 정지
    void onPlaybackTimer();  // 재생 진행 타이머
    void onSystemStateChanged(SystemState state);  // 시스템 상태 변경
    
    // 모션 선택
    void onGeneratedMotionSelected();

private:
    void setupUi();
    void refreshSessionList();
    void refreshTimelineTable();
    void refreshGeneratedMotionList();
    void updateTotalDuration();
    void updateMotionPreview();
    
    // 타임라인 데이터를 모션 데이터로 변환
    MotionData buildMotionFromTimeline();
    
    // 시간 포맷팅
    QString formatTime(double seconds);

    EngineClient *m_engine;
    AxisConfigModel *m_axisModel = nullptr;
    SessionManager *m_sessionMgr = nullptr;

    // 왼쪽 패널: 세션 목록
    QListWidget *m_sessionList;
    QPushButton *m_addSessionBtn;
    
    // 타임라인 테이블
    QTableWidget *m_timelineTable;
    QPushButton *m_deleteTimelineBtn;
    QPushButton *m_selectAllTimelineBtn;
    QPushButton *m_deleteAllTimelineBtn;
    QPushButton *m_moveUpBtn;
    QPushButton *m_moveDownBtn;
    QDoubleSpinBox *m_startTimeSpin;
    QPushButton *m_mergeBtn;
    QPushButton *m_sequentialSortBtn;
    QLabel *m_totalTimeLabel;
    
    // 모션 프리뷰
    MotionPreviewWidget *m_motionPreview;
    QLabel *m_previewTimeLabel;
    
    // 모션 설정
    QLineEdit *m_motionNameEdit;
    QLineEdit *m_motionDescEdit;
    QCheckBox *m_repeatPlaybackCheck;
    QPushButton *m_generateMotionBtn;
    
    // 생성된 모션 리스트
    QListWidget *m_generatedMotionList;
    QPushButton *m_deleteMotionBtn;
    QPushButton *m_duplicateMotionBtn;
    QPushButton *m_exportMotionBtn;
    
    // 재생 컨트롤 (우측 패널)
    QPushButton *m_playBtn;
    QLabel *m_playbackTimeLabel;
    
    // 재생 컨트롤 (좌측하단 - 녹화허브와 동일)
    QPushButton *m_previewPlayBtn;  // PLAY 버튼
    QPushButton *m_previewStopBtn;  // STOP 버튼
    QLabel *m_previewStatusLabel;  // 상태 레이블
    QLabel *m_previewTimerLabel;  // 시간 레이블
    QTimer *m_playbackTimer;  // 재생 진행 타이머
    bool m_isPlaying = false;  // 재생 중 플래그
    double m_playbackElapsed = 0.0;  // 재생 경과 시간
    double m_playbackDuration = 0.0;  // 재생 총 시간
    QString m_currentMotionId;  // 현재 재생 중인 모션 ID
    
    // 데이터
    QVector<TimelineItem> m_timelineItems;
    QMap<int, MotorState> m_motorStates;  // 모터 상태 추적
};

#endif // MOTIONBUILDERPAGE_H
