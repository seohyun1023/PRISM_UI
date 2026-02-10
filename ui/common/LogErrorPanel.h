#ifndef LOGERRORPANEL_H
#define LOGERRORPANEL_H

#include <QWidget>
#include <QTableWidget>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>

#include "../../core/ErrorInfo.h"

class LogErrorPanel : public QWidget
{
    Q_OBJECT

public:
    explicit LogErrorPanel(QWidget *parent = nullptr);

    void addError(const ErrorInfo &error);
    void addLog(const LogEntry &entry);
    void clearAll();

signals:
    void pageNavigationRequested(const QString &pageName);

private:
    void setupUi();
    void updateErrorTable();
    void updateLogTable();
    void applyFilter();

    QTabWidget *m_tabWidget;
    QTableWidget *m_errorTable;
    QTableWidget *m_logTable;
    QComboBox *m_filterCombo;
    QPushButton *m_clearButton;
    QPushButton *m_collapseButton;

    QVector<ErrorInfo> m_errors;
    QVector<LogEntry> m_logs;
    ErrorLevel m_filterLevel = ErrorLevel::Info;
    bool m_collapsed = false;
};

#endif // LOGERRORPANEL_H
