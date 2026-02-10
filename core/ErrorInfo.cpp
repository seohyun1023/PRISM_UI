#include "ErrorInfo.h"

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

// ErrorManager
void ErrorManager::addError(const ErrorInfo &error)
{
    m_errors.append(error);
}

void ErrorManager::clearErrors()
{
    m_errors.clear();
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
    m_logs.append(entry);
}

void ErrorManager::clearLogs()
{
    m_logs.clear();
}

const QVector<LogEntry>& ErrorManager::logs() const
{
    return m_logs;
}
