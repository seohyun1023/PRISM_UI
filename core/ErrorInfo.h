#ifndef ERRORINFO_H
#define ERRORINFO_H

#include <QString>
#include <QDateTime>
#include <QJsonObject>
#include <QVector>
#include <QMap>
#include <QObject>
#include <QStringList>

// 에러 레벨 열거형
enum class ErrorLevel {
    Info = 0,
    Warning,
    Error,
    Critical,
    Fatal
};

// 에러 정보 데이터
struct ErrorInfo {
    int errorCode = 0;              // 에러 코드
    ErrorLevel level = ErrorLevel::Info; // 에러 레벨
    QDateTime timestamp;            // 발생 시각
    bool recoverable = true;        // 복구 가능 여부
    QString description;            // 에러 설명
    QString recommendedAction;      // 권장 조치
    int relatedAxisNumber = -1;     // 관련 축 번호 (-1: 전체)
    QString relatedPage;            // 관련 페이지 이름

    QJsonObject toJson() const;
    static ErrorInfo fromJson(const QJsonObject &json);

    static QString levelToString(ErrorLevel lvl);
    static ErrorLevel levelFromString(const QString &str);
};

// 로그 항목
struct LogEntry {
    QDateTime timestamp;
    ErrorLevel level;
    QString source;
    QString message;

    QJsonObject toJson() const;
    static LogEntry fromJson(const QJsonObject &json);
};

// 로그 통계 정보
struct LogStatistics {
    int totalCount = 0;
    QMap<ErrorLevel, int> countByLevel;
    QDateTime oldestLog;
    QDateTime newestLog;
    QStringList sources;
    
    QJsonObject toJson() const;
    static LogStatistics fromJson(const QJsonObject &json);
};

// 에러 리스트 관리
class ErrorManager : public QObject {
    Q_OBJECT

public:
    explicit ErrorManager(QObject *parent = nullptr);
    
    // 에러 관리
    void addError(const ErrorInfo &error);
    void clearErrors();
    void removeError(int index);
    const QVector<ErrorInfo>& errors() const;
    int errorCount() const;
    bool hasUnrecoverable() const;
    ErrorInfo latestError() const;

    // 로그 관리 - 기본 기능
    void addLog(const LogEntry &entry);
    void clearLogs();
    const QVector<LogEntry>& logs() const;
    int logCount() const;
    
    // 로그 최대 개수 설정
    void setMaxLogEntries(int maxEntries);
    int maxLogEntries() const;
    
    // 로그 검색
    QVector<LogEntry> searchLogs(const QString &keyword = QString(),
                                 ErrorLevel minLevel = ErrorLevel::Info,
                                 const QDateTime &from = QDateTime(),
                                 const QDateTime &to = QDateTime(),
                                 const QString &source = QString()) const;
    
    // 로그 레벨별 개수
    int logCount(ErrorLevel level) const;
    QMap<ErrorLevel, int> logCountByLevel() const;
    
    // 조건부 로그 삭제
    void clearLogsByLevel(ErrorLevel level);
    void clearLogsOlderThan(const QDateTime &before);
    void clearLogsBySource(const QString &source);
    void clearLogsByTimeRange(const QDateTime &from, const QDateTime &to);
    
    // 로그 통계
    LogStatistics getLogStatistics() const;
    
    // 로그 파일 내보내기
    bool exportLogsToFile(const QString &filepath,
                         const QDateTime &from = QDateTime(),
                         const QDateTime &to = QDateTime(),
                         ErrorLevel minLevel = ErrorLevel::Info) const;
    
    // 로그 회전 (오래된 로그를 별도 파일로 저장 후 삭제)
    bool rotateLogs(const QString &archiveDir, int daysToKeep = 30);
    
    // 로그 정렬
    void sortLogs(bool ascending = true);  // true: 오래된 순, false: 최신 순
    
    // 로그 버퍼링 및 배치 저장
    void setLogBufferSize(int bufferSize);  // 버퍼 크기 설정 (0이면 버퍼링 비활성화)
    void flushLogBuffer();  // 버퍼에 있는 로그를 즉시 저장
    
    // CSV 형식으로 내보내기
    bool exportLogsToCSV(const QString &filepath,
                        const QDateTime &from = QDateTime(),
                        const QDateTime &to = QDateTime(),
                        ErrorLevel minLevel = ErrorLevel::Info) const;
    
    // 저장/불러오기
    QJsonObject toJson() const;
    void fromJson(const QJsonObject &json);

signals:
    void logAdded(const LogEntry &entry);
    void logsCleared();
    void errorAdded(const ErrorInfo &error);
    void errorsCleared();

private:
    void trimLogsIfNeeded();
    void flushBufferIfNeeded();
    
    QVector<ErrorInfo> m_errors;
    QVector<LogEntry> m_logs;
    QVector<LogEntry> m_logBuffer;  // 로그 버퍼
    int m_maxLogEntries = 10000;  // 기본 최대 로그 개수
    int m_logBufferSize = 0;  // 0이면 버퍼링 비활성화
};

#endif // ERRORINFO_H
