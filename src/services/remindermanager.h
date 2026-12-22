#ifndef REMINDERMANAGER_H
#define REMINDERMANAGER_H

#include <QObject>

class QTimer;

/** Управляет периодическими напоминаниями о незавершённых покупках. */
class ReminderManager final : public QObject
{
    Q_OBJECT
public:
    explicit ReminderManager(QObject *parent = nullptr);

    // Интервал задаётся в минутах; 0 отключает напоминания.
    void setIntervalMinutes(int minutes);
    int intervalMinutes() const;
    void setPendingCount(int count);

signals:
    void reminderDue(int pendingCount);

private:
    QTimer *m_timer;
    int m_pendingCount = 0;
    int m_intervalMinutes = 0;
};

#endif // REMINDERMANAGER_H
