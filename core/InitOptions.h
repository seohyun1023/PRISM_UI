#ifndef INITOPTIONS_H
#define INITOPTIONS_H

#include <QString>
#include <QJsonObject>

// 초기화 모드 열거형
enum class InitMode {
    Sequential = 0,    // 순차 초기화 (기본값)
    Parallel,          // 모든 축 동시 초기화
    Grouped            // 그룹별 초기화
};

// 초기화 단계 열거형
enum class InitStep {
    CommunicationCheck = 1,    // 통신연결 확인
    MotorResponseCheck = 2,     // 모터응답확인 (앱솔루트값 읽기)
    BrakeRelease = 3,          // 브레이크해제
    SensorCheck = 4,            // 센서 확인
    Homing = 5,                 // 원점이동
    MoveToInitial = 6,          // 초기위치 이동
    ForceInit = 7,              // 강제 초기화 (현재 위치에서)
    Ready = 8                   // READY상태
};

// 초기화 옵션 구조체
struct InitOptions {
    // 초기화 모드
    InitMode mode = InitMode::Sequential;
    
    // 타임아웃 설정 (ms)
    int communicationTimeoutMs = 5000;      // 통신 연결 타임아웃
    int motorResponseTimeoutMs = 3000;      // 모터 응답 타임아웃
    int brakeReleaseTimeoutMs = 2000;       // 브레이크 해제 타임아웃
    int sensorCheckTimeoutMs = 2000;        // 센서 확인 타임아웃
    int homingTimeoutMs = 30000;            // 원점이동 타임아웃
    int moveTimeoutMs = 30000;              // 이동 타임아웃
    
    // 재시도 설정
    bool enableRetry = true;                // 실패 시 재시도 활성화
    int maxRetryCount = 3;                  // 최대 재시도 횟수
    int retryDelayMs = 1000;                // 재시도 지연 시간
    
    // 안전 설정
    bool skipOnError = false;               // 에러 발생 시 해당 축 건너뛰기
    bool stopOnCriticalError = true;        // 치명적 에러 시 전체 중단
    bool verifyAfterEachStep = true;         // 각 단계 후 검증 수행
    
    // 편의 기능
    bool autoDetectEncoderType = true;       // 엔코더 타입 자동 감지
    bool skipIfAlreadyInitialized = false;  // 이미 초기화된 축 건너뛰기
    bool showDetailedLog = true;             // 상세 로그 표시
    
    // 고급 옵션
    bool parallelBrakeRelease = false;      // 브레이크 동시 해제
    bool parallelHoming = false;            // 원점이동 동시 수행 (안전한 경우만)
    int maxParallelAxes = 3;               // 동시 초기화 최대 축 수
    
    // JSON 변환
    QJsonObject toJson() const;
    static InitOptions fromJson(const QJsonObject &json);
    
    // 문자열 변환
    static QString initModeToString(InitMode mode);
    static InitMode initModeFromString(const QString &str);
    static QString initStepToString(InitStep step);
};

#endif // INITOPTIONS_H
