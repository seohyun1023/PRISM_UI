#ifndef ERRORINFO_H
#define ERRORINFO_H

#include <QString>
#include <QDateTime>
#include <QJsonObject>
#include <QVector>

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

// 에러 리스트 관리
class ErrorManager {
public:
    void addError(const ErrorInfo &error);
    void clearErrors();
    void removeError(int index);
    const QVector<ErrorInfo>& errors() const;
    int errorCount() const;
    bool hasUnrecoverable() const;
    ErrorInfo latestError() const;

    void addLog(const LogEntry &entry);
    void clearLogs();
    const QVector<LogEntry>& logs() const;

private:
    QVector<ErrorInfo> m_errors;
    QVector<LogEntry> m_logs;
};

#endif // ERRORINFO_H
