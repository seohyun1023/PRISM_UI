#ifndef SAFETYCONTROL_H
#define SAFETYCONTROL_H

#include <QWidget>
#include <QPushButton>
#include <QVBoxLayout>

class SafetyControlWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SafetyControlWidget(QWidget *parent = nullptr);

    void setLocked(bool locked);
    bool isLocked() const;

signals:
    void emergencyStopClicked();
    void stopClicked();
    void disableAllMotorsClicked();

private:
    void setupUi();

    QPushButton *m_estopButton;
    QPushButton *m_stopButton;
    QPushButton *m_disableButton;
    bool m_locked = false;
};

#endif // SAFETYCONTROL_H
