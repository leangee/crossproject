#include "dataimporter.h"

#include <QFile>
#include <QTextStream>

DataImporter::DataImporter(QObject *parent) : QObject(parent) {}

void DataImporter::cancel()
{
    m_cancelled.store(true);
}

void DataImporter::importTextFile(const QString &path)
{
    m_cancelled.store(false);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit errorOccurred("Не удалось открыть файл импорта: " + file.errorString());
        return;
    }

    const qint64 size = qMax<qint64>(1, file.size());
    QStringList items;
    QTextStream stream(&file);
    while (!stream.atEnd()) {
        if (m_cancelled.load()) {
            emit errorOccurred("Импорт отменён.");
            return;
        }
        const QString line = stream.readLine().trimmed();
        if (!line.isEmpty())
            items.append(line);
        emit progressChanged(qBound(0, int(100.0 * file.pos() / size), 100));
    }
    emit progressChanged(100);
    emit itemsReady(items);
}
