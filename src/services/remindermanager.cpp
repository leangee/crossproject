#include "remindermanager.h"

#include <QTimer>

namespace {
constexpr int kMillisecondsPerMinute = 60 * 1000;
}

ReminderManager::ReminderManager(QObject *parent)
    : QObject(parent), m_timer(new QTimer(this))
{
    m_timer->setTimerType(Qt::CoarseTimer); // Для напоминаний миллисекундная точность не нужна.
    connect(m_timer, &QTimer::timeout, this, [this] {
        if (m_pendingCount > 0)
            emit reminderDue(m_pendingCount);
    });
}

void ReminderManager::setIntervalMinutes(int minutes)
{
    m_intervalMinutes = qBound(0, minutes, 24 * 60);
    if (m_intervalMinutes == 0) {
        m_timer->stop();
        return;
    }
    m_timer->start(m_intervalMinutes * kMillisecondsPerMinute);
}

int ReminderManager::intervalMinutes() const
{
    return m_intervalMinutes;
}

void ReminderManager::setPendingCount(int count)
{
    m_pendingCount = qMax(0, count);
}
