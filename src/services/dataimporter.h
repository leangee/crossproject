#ifndef DATAIMPORTER_H
#define DATAIMPORTER_H

#include <QObject>
#include <QStringList>
#include <atomic>

/** Читает текстовый файл в рабочем потоке и передаёт результат сигналами.
 * Класс не обращается к GUI: это сохраняет потокобезопасность интерфейса.
 */
class DataImporter : public QObject
{
    Q_OBJECT
public:
    explicit DataImporter(QObject *parent = nullptr);
    void cancel();

public slots:
    void importTextFile(const QString &path);

signals:
    void progressChanged(int value);
    void itemsReady(const QStringList &items);
    void errorOccurred(const QString &message);

private:
    // Импортер одноразовый: флаг не сбрасывается в рабочем методе, чтобы не терять раннюю отмену.
    std::atomic_bool m_cancelled{false};
};

#endif
