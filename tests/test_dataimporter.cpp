#include <QtTest>

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

#include "dataimporter.h"

class DataImporterTests : public QObject
{
    Q_OBJECT

private slots:
    void importsTextFile()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath("items.txt");

        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        file.write("Milk\nBread\nCheese\n");
        file.close();

        DataImporter importer;
        QSignalSpy readySpy(&importer, &DataImporter::itemsReady);
        QSignalSpy errorSpy(&importer, &DataImporter::errorOccurred);
        QSignalSpy progressSpy(&importer, &DataImporter::progressChanged);

        importer.importTextFile(path);

        QCOMPARE(readySpy.count(), 1);
        QCOMPARE(errorSpy.count(), 0);
        const QStringList imported = readySpy.takeFirst().at(0).toStringList();
        QCOMPARE(imported, QStringList({"Milk", "Bread", "Cheese"}));
        QVERIFY(!progressSpy.isEmpty());
        QCOMPARE(progressSpy.last().at(0).toInt(), 100);
    }

    void ignoresEmptyLines()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath("items.txt");

        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        file.write("Milk\n\n  \nBread\n");
        file.close();

        DataImporter importer;
        QSignalSpy readySpy(&importer, &DataImporter::itemsReady);

        importer.importTextFile(path);

        QCOMPARE(readySpy.count(), 1);
        QCOMPARE(readySpy.first().at(0).toStringList(),
                 QStringList({"Milk", "Bread"}));
    }

    void reportsMissingFile()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());

        DataImporter importer;
        QSignalSpy readySpy(&importer, &DataImporter::itemsReady);
        QSignalSpy errorSpy(&importer, &DataImporter::errorOccurred);

        importer.importTextFile(directory.filePath("missing.txt"));

        QCOMPARE(readySpy.count(), 0);
        QCOMPARE(errorSpy.count(), 1);
    }
};

QTEST_GUILESS_MAIN(DataImporterTests)
#include "test_dataimporter.moc"
