#ifndef STATUSBAR_H
#define STATUSBAR_H

#include <QWidget>
#include <QLabel>
#include <QHBoxLayout>
#include "../../engine/EngineClient.h"

class StatusBarWidget : public QWidget
{
    Q_OBJECT

public:
    explicit StatusBarWidget(QWidget *parent = nullptr);

    void setConnectionState(ConnectionState state);
    void setSystemState(SystemState state);
    void setEStopActive(bool active);
    void setLatestError(const QString &errorSummary);

private:
    void setupUi();
    void updateStyles();

    QLabel *m_connectionLabel;
    QLabel *m_connectionIndicator;
    QLabel *m_systemStateLabel;
    QLabel *m_estopLabel;
    QLabel *m_errorSummaryLabel;

    ConnectionState m_connectionState = ConnectionState::Disconnected;
    SystemState m_systemState = SystemState::Idle;
    bool m_estopActive = false;
};

#endif // STATUSBAR_H
