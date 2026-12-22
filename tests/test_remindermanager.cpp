#include <QtTest>
#include <QTimer>
#include "remindermanager.h"

class ReminderManagerTests : public QObject
{
    Q_OBJECT
private slots:
    void intervalControlsTimer();
};

void ReminderManagerTests::intervalControlsTimer()
{
    ReminderManager manager;
    QTimer *timer = manager.findChild<QTimer *>();
    QVERIFY(timer);

    manager.setIntervalMinutes(15);
    QCOMPARE(manager.intervalMinutes(), 15);
    QVERIFY(timer->isActive());
    QCOMPARE(timer->interval(), 15 * 60 * 1000);

    manager.setIntervalMinutes(0);
    QVERIFY(!timer->isActive());

    manager.setIntervalMinutes(9999);
    QCOMPARE(manager.intervalMinutes(), 24 * 60);
    QCOMPARE(timer->interval(), 24 * 60 * 60 * 1000);
}

QTEST_GUILESS_MAIN(ReminderManagerTests)
#include "test_remindermanager.moc"
