#include <QtTest>

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>

class SQLiteTests : public QObject
{
    Q_OBJECT

private slots:
    void createsStoresAndReadsItems()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());

        const QString connectionName = "sqlite_test_connection";
        {
            QSqlDatabase database = QSqlDatabase::addDatabase("QSQLITE", connectionName);
            database.setDatabaseName(directory.filePath("test.sqlite"));
            QVERIFY2(database.open(), qPrintable(database.lastError().text()));

            QSqlQuery query(database);
            QVERIFY2(query.exec(
                "CREATE TABLE shopping_items ("
                "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "name TEXT NOT NULL COLLATE NOCASE UNIQUE,"
                "quantity INTEGER NOT NULL CHECK(quantity BETWEEN 1 AND 999),"
                "bought INTEGER NOT NULL DEFAULT 0 CHECK(bought IN (0, 1))"
                ")"), qPrintable(query.lastError().text()));

            QVERIFY(database.transaction());
            query.prepare("INSERT INTO shopping_items (name, quantity, bought) "
                          "VALUES (?, ?, ?)");
            query.addBindValue("Milk");
            query.addBindValue(2);
            query.addBindValue(1);
            QVERIFY2(query.exec(), qPrintable(query.lastError().text()));
            QVERIFY(database.commit());

            QVERIFY(query.exec("SELECT name, quantity, bought FROM shopping_items"));
            QVERIFY(query.next());
            QCOMPARE(query.value(0).toString(), QString("Milk"));
            QCOMPARE(query.value(1).toInt(), 2);
            QCOMPARE(query.value(2).toInt(), 1);
            QVERIFY(!query.next());

            query.finish();
            QVERIFY(database.transaction());
            QVERIFY(query.exec("DELETE FROM shopping_items"));
            database.rollback();

            QVERIFY(query.exec("SELECT COUNT(*) FROM shopping_items"));
            QVERIFY(query.next());
            QCOMPARE(query.value(0).toInt(), 1);

            database.close();
        }
        QSqlDatabase::removeDatabase(connectionName);
    }
};

QTEST_GUILESS_MAIN(SQLiteTests)
#include "test_database.moc"
