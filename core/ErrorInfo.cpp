#include "ErrorInfo.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QDebug>
#include <algorithm>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif

QJsonObject ErrorInfo::toJson() const
{
    QJsonObject obj;
    obj["errorCode"] = errorCode;
    obj["level"] = levelToString(level);
    obj["timestamp"] = timestamp.toString(Qt::ISODate);
    obj["recoverable"] = recoverable;
    obj["description"] = description;
    obj["recommendedAction"] = recommendedAction;
    obj["relatedAxisNumber"] = relatedAxisNumber;
    obj["relatedPage"] = relatedPage;
    return obj;
}

ErrorInfo ErrorInfo::fromJson(const QJsonObject &json)
{
    ErrorInfo info;
    info.errorCode = json["errorCode"].toInt(0);
    info.level = levelFromString(json["level"].toString());
    info.timestamp = QDateTime::fromString(json["timestamp"].toString(), Qt::ISODate);
    info.recoverable = json["recoverable"].toBool(true);
    info.description = json["description"].toString();
    info.recommendedAction = json["recommendedAction"].toString();
    info.relatedAxisNumber = json["relatedAxisNumber"].toInt(-1);
    info.relatedPage = json["relatedPage"].toString();
    return info;
}

QString ErrorInfo::levelToString(ErrorLevel lvl)
{
    switch (lvl) {
    case ErrorLevel::Info:     return "Info";
    case ErrorLevel::Warning:  return "Warning";
    case ErrorLevel::Error:    return "Error";
    case ErrorLevel::Critical: return "Critical";
    case ErrorLevel::Fatal:    return "Fatal";
    default:                   return "Info";
    }
}

ErrorLevel ErrorInfo::levelFromString(const QString &str)
{
    if (str == "Warning")  return ErrorLevel::Warning;
    if (str == "Error")    return ErrorLevel::Error;
    if (str == "Critical") return ErrorLevel::Critical;
    if (str == "Fatal")    return ErrorLevel::Fatal;
    return ErrorLevel::Info;
}

// LogEntry
QJsonObject LogEntry::toJson() const
{
    QJsonObject obj;
    obj["timestamp"] = timestamp.toString(Qt::ISODate);
    obj["level"] = ErrorInfo::levelToString(level);
    obj["source"] = source;
    obj["message"] = message;
    return obj;
}

LogEntry LogEntry::fromJson(const QJsonObject &json)
{
    LogEntry entry;
    entry.timestamp = QDateTime::fromString(json["timestamp"].toString(), Qt::ISODate);
    entry.level = ErrorInfo::levelFromString(json["level"].toString());
    entry.source = json["source"].toString();
    entry.message = json["message"].toString();
    return entry;
}

// LogStatistics
QJsonObject LogStatistics::toJson() const
{
    QJsonObject obj;
    obj["totalCount"] = totalCount;
    
    QJsonObject levelCounts;
    for (auto it = countByLevel.begin(); it != countByLevel.end(); ++it) {
        levelCounts[ErrorInfo::levelToString(it.key())] = it.value();
    }
    obj["countByLevel"] = levelCounts;
    
    obj["oldestLog"] = oldestLog.toString(Qt::ISODate);
    obj["newestLog"] = newestLog.toString(Qt::ISODate);
    
    QJsonArray sourcesArray;
    for (const auto &source : sources) {
        sourcesArray.append(source);
    }
    obj["sources"] = sourcesArray;
    
    return obj;
}

LogStatistics LogStatistics::fromJson(const QJsonObject &json)
{
    LogStatistics stats;
    stats.totalCount = json["totalCount"].toInt(0);
    
    QJsonObject levelCounts = json["countByLevel"].toObject();
    for (auto it = levelCounts.begin(); it != levelCounts.end(); ++it) {
        stats.countByLevel[ErrorInfo::levelFromString(it.key())] = it.value().toInt();
    }
    
    stats.oldestLog = QDateTime::fromString(json["oldestLog"].toString(), Qt::ISODate);
    stats.newestLog = QDateTime::fromString(json["newestLog"].toString(), Qt::ISODate);
    
    QJsonArray sourcesArray = json["sources"].toArray();
    for (const auto &value : sourcesArray) {
        stats.sources.append(value.toString());
    }
    
    return stats;
}

// ErrorManager
ErrorManager::ErrorManager(QObject *parent)
    : QObject(parent)
{
}

void ErrorManager::addError(const ErrorInfo &error)
{
    m_errors.append(error);
    emit errorAdded(error);
}

void ErrorManager::clearErrors()
{
    m_errors.clear();
    emit errorsCleared();
}

void ErrorManager::removeError(int index)
{
    if (index >= 0 && index < m_errors.size())
        m_errors.removeAt(index);
}

const QVector<ErrorInfo>& ErrorManager::errors() const
{
    return m_errors;
}

int ErrorManager::errorCount() const
{
    return m_errors.size();
}

bool ErrorManager::hasUnrecoverable() const
{
    for (const auto &err : m_errors) {
        if (!err.recoverable)
            return true;
    }
    return false;
}

ErrorInfo ErrorManager::latestError() const
{
    if (m_errors.isEmpty())
        return ErrorInfo();
    return m_errors.last();
}

void ErrorManager::addLog(const LogEntry &entry)
{
    if (m_logBufferSize > 0) {
        // 버퍼링 모드
        m_logBuffer.append(entry);
        flushBufferIfNeeded();
    } else {
        // 즉시 저장 모드
        m_logs.append(entry);
        trimLogsIfNeeded();
    }
    emit logAdded(entry);
}

void ErrorManager::clearLogs()
{
    m_logs.clear();
    m_logBuffer.clear();  // 버퍼도 함께 클리어
    emit logsCleared();
}

const QVector<LogEntry>& ErrorManager::logs() const
{
    return m_logs;
}

int ErrorManager::logCount() const
{
    return m_logs.size();
}

void ErrorManager::setMaxLogEntries(int maxEntries)
{
    m_maxLogEntries = qMax(100, maxEntries);  // 최소 100개는 유지
    trimLogsIfNeeded();
}

int ErrorManager::maxLogEntries() const
{
    return m_maxLogEntries;
}

void ErrorManager::trimLogsIfNeeded()
{
    if (m_logs.size() > m_maxLogEntries) {
        int removeCount = m_logs.size() - m_maxLogEntries;
        // 오래된 로그부터 삭제 (앞에서부터)
        m_logs.remove(0, removeCount);
    }
}

QVector<LogEntry> ErrorManager::searchLogs(const QString &keyword,
                                           ErrorLevel minLevel,
                                           const QDateTime &from,
                                           const QDateTime &to,
                                           const QString &source) const
{
    QVector<LogEntry> results;
    
    for (const auto &log : m_logs) {
        // 레벨 필터링
        if (static_cast<int>(log.level) < static_cast<int>(minLevel))
            continue;
        
        // 키워드 필터링
        if (!keyword.isEmpty()) {
            if (!log.message.contains(keyword, Qt::CaseInsensitive) &&
                !log.source.contains(keyword, Qt::CaseInsensitive))
                continue;
        }
        
        // 시간 범위 필터링
        if (from.isValid() && log.timestamp < from)
            continue;
        if (to.isValid() && log.timestamp > to)
            continue;
        
        // 소스 필터링
        if (!source.isEmpty() && log.source != source)
            continue;
        
        results.append(log);
    }
    
    return results;
}

int ErrorManager::logCount(ErrorLevel level) const
{
    int count = 0;
    for (const auto &log : m_logs) {
        if (log.level == level)
            count++;
    }
    return count;
}

QMap<ErrorLevel, int> ErrorManager::logCountByLevel() const
{
    QMap<ErrorLevel, int> counts;
    for (const auto &log : m_logs) {
        counts[log.level]++;
    }
    return counts;
}

void ErrorManager::clearLogsByLevel(ErrorLevel level)
{
    m_logs.erase(std::remove_if(m_logs.begin(), m_logs.end(),
                                [level](const LogEntry &log) {
                                    return log.level == level;
                                }),
                 m_logs.end());
    emit logsCleared();
}

void ErrorManager::clearLogsOlderThan(const QDateTime &before)
{
    m_logs.erase(std::remove_if(m_logs.begin(), m_logs.end(),
                                [before](const LogEntry &log) {
                                    return log.timestamp < before;
                                }),
                 m_logs.end());
    emit logsCleared();
}

void ErrorManager::clearLogsBySource(const QString &source)
{
    m_logs.erase(std::remove_if(m_logs.begin(), m_logs.end(),
                                [source](const LogEntry &log) {
                                    return log.source == source;
                                }),
                 m_logs.end());
    emit logsCleared();
}

void ErrorManager::clearLogsByTimeRange(const QDateTime &from, const QDateTime &to)
{
    m_logs.erase(std::remove_if(m_logs.begin(), m_logs.end(),
                                [from, to](const LogEntry &log) {
                                    return log.timestamp >= from && log.timestamp <= to;
                                }),
                 m_logs.end());
    emit logsCleared();
}

LogStatistics ErrorManager::getLogStatistics() const
{
    LogStatistics stats;
    stats.totalCount = m_logs.size();
    
    if (m_logs.isEmpty()) {
        return stats;
    }
    
    // 레벨별 개수 및 oldest/newest 찾기 (한 번의 순회로 처리)
    stats.oldestLog = m_logs.first().timestamp;
    stats.newestLog = m_logs.first().timestamp;
    QStringList sourceList;
    
    for (const auto &log : m_logs) {
        // 레벨별 개수
        stats.countByLevel[log.level]++;
        
        // oldest/newest 찾기
        if (log.timestamp < stats.oldestLog)
            stats.oldestLog = log.timestamp;
        if (log.timestamp > stats.newestLog)
            stats.newestLog = log.timestamp;
        
        // 소스 목록 (중복 제거)
        if (!sourceList.contains(log.source))
            sourceList.append(log.source);
    }
    
    stats.sources = sourceList;
    
    return stats;
}

bool ErrorManager::exportLogsToFile(const QString &filepath,
                                    const QDateTime &from,
                                    const QDateTime &to,
                                    ErrorLevel minLevel) const
{
    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Failed to open file for writing:" << filepath;
        return false;
    }
    
    QTextStream out(&file);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    out.setCodec("UTF-8");
#else
    out.setEncoding(QStringConverter::Utf8);
#endif
    
    // 헤더
    out << "=== 로그 내보내기 ===\n";
    out << "내보내기 시간: " << QDateTime::currentDateTime().toString(Qt::ISODate) << "\n";
    if (from.isValid())
        out << "시작 시간: " << from.toString(Qt::ISODate) << "\n";
    if (to.isValid())
        out << "종료 시간: " << to.toString(Qt::ISODate) << "\n";
    out << "최소 레벨: " << ErrorInfo::levelToString(minLevel) << "\n";
    out << "========================================\n\n";
    
    // 로그 검색
    QVector<LogEntry> exportLogs = searchLogs(QString(), minLevel, from, to);
    
    // 로그 출력
    for (const auto &log : exportLogs) {
        out << "[" << log.timestamp.toString("yyyy-MM-dd hh:mm:ss.zzz") << "] ";
        out << "[" << ErrorInfo::levelToString(log.level) << "] ";
        out << "[" << log.source << "] ";
        out << log.message << "\n";
    }
    
    out << "\n=== 총 " << exportLogs.size() << "개의 로그 ===\n";
    
    file.close();
    return true;
}

bool ErrorManager::rotateLogs(const QString &archiveDir, int daysToKeep)
{
    // 버퍼에 있는 로그 먼저 플러시
    flushLogBuffer();
    
    if (m_logs.isEmpty())
        return true;
    
    QDir dir;
    if (!dir.exists(archiveDir)) {
        if (!dir.mkpath(archiveDir)) {
            qWarning() << "Failed to create archive directory:" << archiveDir;
            return false;
        }
    }
    
    QDateTime cutoffDate = QDateTime::currentDateTime().addDays(-daysToKeep);
    QVector<LogEntry> logsToArchive;
    QVector<LogEntry> logsToKeep;
    
    // 아카이브할 로그와 유지할 로그 분리
    for (const auto &log : m_logs) {
        if (log.timestamp < cutoffDate) {
            logsToArchive.append(log);
        } else {
            logsToKeep.append(log);
        }
    }
    
    if (logsToArchive.isEmpty())
        return true;
    
    // 아카이브 파일명 생성
    QString archiveFile = archiveDir + "/logs_" + 
                          cutoffDate.toString("yyyyMMdd") + ".json";
    
    // 아카이브 파일에 저장
    QJsonArray logsArray;
    for (const auto &log : logsToArchive) {
        logsArray.append(log.toJson());
    }
    
    QJsonObject archiveObj;
    archiveObj["archivedDate"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    archiveObj["logs"] = logsArray;
    
    QFile file(archiveFile);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Failed to create archive file:" << archiveFile;
        return false;
    }
    
    QJsonDocument doc(archiveObj);
    file.write(doc.toJson());
    file.close();
    
    // 메모리에서 오래된 로그 제거
    m_logs = logsToKeep;
    emit logsCleared();
    
    return true;
}

void ErrorManager::sortLogs(bool ascending)
{
    if (m_logs.size() <= 1)
        return;
    
    std::sort(m_logs.begin(), m_logs.end(),
              [ascending](const LogEntry &a, const LogEntry &b) {
                  if (ascending) {
                      return a.timestamp < b.timestamp;
                  } else {
                      return a.timestamp > b.timestamp;
                  }
              });
}

void ErrorManager::setLogBufferSize(int bufferSize)
{
    m_logBufferSize = qMax(0, bufferSize);
    if (m_logBufferSize == 0) {
        // 버퍼링 비활성화 시 버퍼 내용 즉시 저장
        flushLogBuffer();
    }
}

void ErrorManager::flushLogBuffer()
{
    if (m_logBuffer.isEmpty())
        return;
    
    m_logs.append(m_logBuffer);
    m_logBuffer.clear();
    trimLogsIfNeeded();
}

void ErrorManager::flushBufferIfNeeded()
{
    if (m_logBufferSize > 0 && m_logBuffer.size() >= m_logBufferSize) {
        flushLogBuffer();
    }
}

bool ErrorManager::exportLogsToCSV(const QString &filepath,
                                  const QDateTime &from,
                                  const QDateTime &to,
                                  ErrorLevel minLevel) const
{
    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Failed to open file for writing:" << filepath;
        return false;
    }
    
    QTextStream out(&file);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    out.setCodec("UTF-8");
#else
    out.setEncoding(QStringConverter::Utf8);
#endif
    
    // CSV 헤더
    out << "Timestamp,Level,Source,Message\n";
    
    // 로그 검색
    QVector<LogEntry> exportLogs = searchLogs(QString(), minLevel, from, to);
    
    // CSV 형식으로 출력 (쉼표와 따옴표 처리)
    for (const auto &log : exportLogs) {
        QString timestamp = log.timestamp.toString("yyyy-MM-dd hh:mm:ss.zzz");
        QString level = ErrorInfo::levelToString(log.level);
        QString source = log.source;
        QString message = log.message;
        
        // CSV 형식: 쉼표나 따옴표가 있으면 따옴표로 감싸고 내부 따옴표는 두 개로
        auto escapeCSV = [](const QString &str) -> QString {
            if (str.contains(',') || str.contains('"') || str.contains('\n')) {
                QString escaped = str;
                escaped.replace("\"", "\"\"");  // 따옴표 두 개로
                return "\"" + escaped + "\"";
            }
            return str;
        };
        
        out << escapeCSV(timestamp) << ","
            << escapeCSV(level) << ","
            << escapeCSV(source) << ","
            << escapeCSV(message) << "\n";
    }
    
    file.close();
    return true;
}

// ErrorManager 저장/불러오기
QJsonObject ErrorManager::toJson() const
{
    QJsonObject obj;
    
    // 에러 배열
    QJsonArray errorsArray;
    for (const auto &error : m_errors) {
        errorsArray.append(error.toJson());
    }
    obj["errors"] = errorsArray;
    
    // 로그 배열
    QJsonArray logsArray;
    for (const auto &log : m_logs) {
        logsArray.append(log.toJson());
    }
    obj["logs"] = logsArray;
    
    return obj;
}

void ErrorManager::fromJson(const QJsonObject &json)
{
    m_errors.clear();
    m_logs.clear();
    m_logBuffer.clear();  // 버퍼도 클리어
    
    // 에러 불러오기
    QJsonArray errorsArray = json["errors"].toArray();
    for (const auto &value : errorsArray) {
        m_errors.append(ErrorInfo::fromJson(value.toObject()));
    }
    
    // 로그 불러오기
    QJsonArray logsArray = json["logs"].toArray();
    for (const auto &value : logsArray) {
        m_logs.append(LogEntry::fromJson(value.toObject()));
    }
}