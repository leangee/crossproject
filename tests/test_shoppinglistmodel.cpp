#include <QtTest>

#include "shoppinglistmodel.h"

class ShoppingListModelTests : public QObject
{
    Q_OBJECT

private slots:
    void startsEmpty()
    {
        ShoppingListModel model;
        QCOMPARE(model.count(), 0);
        QVERIFY(model.items().isEmpty());
    }

    void addsTrimmedItem()
    {
        ShoppingListModel model;
        QSignalSpy addedSpy(&model, &ShoppingListModel::itemAdded);

        model.addItem("  Milk  ");

        QCOMPARE(model.count(), 1);
        QCOMPARE(model.items().first(), QString("Milk"));
        QCOMPARE(addedSpy.count(), 1);
    }

    void rejectsEmptyItem()
    {
        ShoppingListModel model;
        QSignalSpy errorSpy(&model, &ShoppingListModel::errorOccurred);

        model.addItem("   ");

        QCOMPARE(model.count(), 0);
        QCOMPARE(errorSpy.count(), 1);
    }

    void rejectsDuplicateIgnoringCase()
    {
        ShoppingListModel model;
        QSignalSpy errorSpy(&model, &ShoppingListModel::errorOccurred);
        model.addItem("Milk");

        model.addItem("milk");

        QCOMPARE(model.count(), 1);
        QCOMPARE(errorSpy.count(), 1);
    }

    void removesExistingItem()
    {
        ShoppingListModel model;
        QSignalSpy removedSpy(&model, &ShoppingListModel::itemRemoved);
        model.addItem("Bread");

        model.removeItem("Bread");

        QCOMPARE(model.count(), 0);
        QCOMPARE(removedSpy.count(), 1);
    }

    void reportsMissingItemOnRemove()
    {
        ShoppingListModel model;
        QSignalSpy errorSpy(&model, &ShoppingListModel::errorOccurred);

        model.removeItem("Unknown");

        QCOMPARE(model.count(), 0);
        QCOMPARE(errorSpy.count(), 1);
    }

    void updatesItem()
    {
        ShoppingListModel model;
        QSignalSpy updatedSpy(&model, &ShoppingListModel::itemUpdated);
        model.addItem("Milk");

        model.updateItem("Milk", "Oat milk", 3);

        QCOMPARE(model.items().first(), QString("Oat milk"));
        QCOMPARE(updatedSpy.count(), 1);
        QCOMPARE(updatedSpy.first().at(2).toInt(), 3);
    }

    void rejectsInvalidUpdate()
    {
        ShoppingListModel model;
        QSignalSpy errorSpy(&model, &ShoppingListModel::errorOccurred);
        model.addItem("Milk");

        model.updateItem("Milk", "Milk", 0);

        QCOMPARE(model.items().first(), QString("Milk"));
        QCOMPARE(errorSpy.count(), 1);
    }

    void rejectsDuplicateUpdate()
    {
        ShoppingListModel model;
        QSignalSpy errorSpy(&model, &ShoppingListModel::errorOccurred);
        model.addItem("Milk");
        model.addItem("Bread");

        model.updateItem("Milk", "BREAD", 2);

        QCOMPARE(model.items().size(), 2);
        QCOMPARE(model.items().at(0), QString("Milk"));
        QCOMPARE(errorSpy.count(), 1);
    }
};

QTEST_GUILESS_MAIN(ShoppingListModelTests)
#include "test_shoppinglistmodel.moc"
