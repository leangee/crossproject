#ifndef SHOPPINGLISTREPOSITORY_H
#define SHOPPINGLISTREPOSITORY_H

#include "shoppingitem.h"
#include <QList>
#include <QString>
#include <QSqlDatabase>

/** Отвечает только за долговременное хранение списка покупок в SQLite. */
class ShoppingListRepository final
{
public:
    ShoppingListRepository() = default;
    ~ShoppingListRepository();
    ShoppingListRepository(const ShoppingListRepository &) = delete;
    ShoppingListRepository &operator=(const ShoppingListRepository &) = delete;

    bool open(QString *error = nullptr);
    bool load(QList<ShoppingItem> *items, QString *error = nullptr) const;
    bool save(const QList<ShoppingItem> &items, QString *error = nullptr);
    void close();

private:
    bool createSchema(QString *error);
    void migrateLegacyJson();

    QSqlDatabase m_database;
    QString m_connectionName;
};

#endif // SHOPPINGLISTREPOSITORY_H
