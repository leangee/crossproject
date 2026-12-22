#include <QtTest>
#include <QStandardPaths>
#include "shoppinglistrepository.h"

class ShoppingListRepositoryTest : public QObject
{
    Q_OBJECT
private slots:
    void roundTripAndReplace();
};

void ShoppingListRepositoryTest::roundTripAndReplace()
{
    QStandardPaths::setTestModeEnabled(true);
    ShoppingListRepository repository;
    QString error;
    QVERIFY2(repository.open(&error), qPrintable(error));

    const QList<ShoppingItem> initial = {
        {QStringLiteral("Молоко"), 2, false},
        {QStringLiteral("Хлеб"), 1, true}
    };
    QVERIFY2(repository.save(initial, &error), qPrintable(error));

    QList<ShoppingItem> loaded;
    QVERIFY2(repository.load(&loaded, &error), qPrintable(error));
    QCOMPARE(loaded.size(), 2);
    int milkIndex = -1;
    int breadIndex = -1;
    for (int i = 0; i < loaded.size(); ++i) {
        if (loaded.at(i).name == QStringLiteral("Молоко")) milkIndex = i;
        if (loaded.at(i).name == QStringLiteral("Хлеб")) breadIndex = i;
    }
    QVERIFY(milkIndex >= 0);
    QVERIFY(breadIndex >= 0);
    QCOMPARE(loaded.at(milkIndex).quantity, 2);
    QVERIFY(loaded.at(breadIndex).bought);

    // Ошибка уникальности должна откатить транзакцию и сохранить старый список.
    const QList<ShoppingItem> invalid = {
        {QStringLiteral("Дубликат"), 1, false},
        {QStringLiteral("Дубликат"), 2, true}
    };
    QVERIFY(!repository.save(invalid, &error));
    loaded.clear();
    QVERIFY2(repository.load(&loaded, &error), qPrintable(error));
    QCOMPARE(loaded.size(), 2);

    const QList<ShoppingItem> replacement = {{QStringLiteral("Яблоки"), 5, false}};
    QVERIFY2(repository.save(replacement, &error), qPrintable(error));
    loaded.clear();
    QVERIFY2(repository.load(&loaded, &error), qPrintable(error));
    QCOMPARE(loaded.size(), 1);
    QCOMPARE(loaded.first().name, QStringLiteral("Яблоки"));
}

QTEST_GUILESS_MAIN(ShoppingListRepositoryTest)
#include "test_shoppinglistrepository.moc"
