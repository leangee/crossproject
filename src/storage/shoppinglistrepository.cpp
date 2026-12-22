#include "shoppinglistrepository.h"

#include <QDir>
#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

ShoppingListRepository::~ShoppingListRepository()
{
    close();
}

bool ShoppingListRepository::open(QString *error)
{
    if (m_database.isOpen())
        return true;

    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!QDir().mkpath(directory)) {
        if (error) *error = QStringLiteral("Не удалось создать каталог данных: %1").arg(directory);
        return false;
    }

    // Уникальное имя исключает конфликт соединений при повторном создании окна/репозитория.
    m_connectionName = QStringLiteral("shopping_list_%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    m_database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_database.setDatabaseName(QDir(directory).filePath(QStringLiteral("shopping-list.sqlite")));
    if (!m_database.open()) {
        if (error) *error = m_database.lastError().text();
        close();
        return false;
    }

    if (!createSchema(error)) {
        close();
        return false;
    }
    migrateLegacyJson();
    return true;
}

bool ShoppingListRepository::createSchema(QString *error)
{
    QSqlQuery query(m_database);
    const QString sql = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS shopping_items ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL COLLATE NOCASE UNIQUE,"
        "quantity INTEGER NOT NULL CHECK(quantity BETWEEN 1 AND 999),"
        "bought INTEGER NOT NULL DEFAULT 0 CHECK(bought IN (0, 1)))");
    if (query.exec(sql))
        return true;
    if (error) *error = query.lastError().text();
    return false;
}

void ShoppingListRepository::migrateLegacyJson()
{
    QSqlQuery countQuery(m_database);
    if (!countQuery.exec(QStringLiteral("SELECT COUNT(*) FROM shopping_items")) ||
        !countQuery.next() || countQuery.value(0).toInt() != 0)
        return;
    countQuery.finish();

    const QString path = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                             .filePath(QStringLiteral("shopping-list.json"));
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return;

    if (!m_database.transaction())
        return;
    QSqlQuery insert(m_database);
    insert.prepare(QStringLiteral("INSERT OR IGNORE INTO shopping_items(name, quantity, bought) VALUES(?, ?, ?)"));
    const QJsonArray rows = document.object().value(QStringLiteral("items")).toArray();
    for (const QJsonValue &value : rows) {
        const QJsonObject object = value.toObject();
        const QString name = object.value(QStringLiteral("name")).toString().trimmed();
        if (name.isEmpty()) continue;
        insert.bindValue(0, name);
        insert.bindValue(1, qBound(1, object.value(QStringLiteral("quantity")).toInt(1), 999));
        insert.bindValue(2, object.value(QStringLiteral("bought")).toBool() ? 1 : 0);
        if (!insert.exec())
            qWarning() << "Пропущена некорректная запись старого JSON:" << insert.lastError().text();
    }
    insert.finish();
    if (!m_database.commit()) {
        m_database.rollback();
        qWarning() << "Не удалось завершить перенос старого JSON:" << m_database.lastError().text();
    }
}

bool ShoppingListRepository::load(QList<ShoppingItem> *items, QString *error) const
{
    if (!items || !m_database.isOpen()) {
        if (error) *error = QStringLiteral("Хранилище не открыто или список назначения не задан.");
        return false;
    }
    QList<ShoppingItem> result;
    QSqlQuery query(m_database);
    if (!query.exec(QStringLiteral("SELECT name, quantity, bought FROM shopping_items ORDER BY name COLLATE NOCASE"))) {
        if (error) *error = query.lastError().text();
        return false;
    }
    while (query.next()) {
        result.append({query.value(0).toString(), qBound(1, query.value(1).toInt(), 999),
                       query.value(2).toInt() != 0});
    }
    *items = result; // Не меняем выходной список, если SQL-запрос завершился ошибкой.
    return true;
}

bool ShoppingListRepository::save(const QList<ShoppingItem> &items, QString *error)
{
    if (!m_database.isOpen()) {
        if (error) *error = QStringLiteral("Хранилище не открыто.");
        return false;
    }
    if (!m_database.transaction()) {
        if (error) *error = m_database.lastError().text();
        return false;
    }
    QSqlQuery clear(m_database);
    if (!clear.exec(QStringLiteral("DELETE FROM shopping_items"))) {
        if (error) *error = clear.lastError().text();
        m_database.rollback();
        return false;
    }
    clear.finish();
    QSqlQuery insert(m_database);
    insert.prepare(QStringLiteral("INSERT INTO shopping_items(name, quantity, bought) VALUES(:name, :quantity, :bought)"));
    for (const ShoppingItem &item : items) {
        insert.bindValue(QStringLiteral(":name"), item.name.trimmed());
        insert.bindValue(QStringLiteral(":quantity"), qBound(1, item.quantity, 999));
        insert.bindValue(QStringLiteral(":bought"), item.bought ? 1 : 0);
        if (!insert.exec()) {
            if (error) *error = insert.lastError().text();
            insert.finish();
            m_database.rollback();
            return false;
        }
    }
    insert.finish();
    if (!m_database.commit()) {
        if (error) *error = m_database.lastError().text();
        m_database.rollback();
        return false;
    }
    return true;
}

void ShoppingListRepository::close()
{
    if (m_connectionName.isEmpty())
        return;
    const QString name = m_connectionName;
    if (m_database.isValid()) {
        if (m_database.isOpen()) m_database.close();
        m_database = QSqlDatabase();
    }
    QSqlDatabase::removeDatabase(name);
    m_connectionName.clear();
}
