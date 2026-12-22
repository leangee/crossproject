#ifndef SHOPPINGLISTMODEL_H
#define SHOPPINGLISTMODEL_H

#include <QObject>
#include <QStringList>

/** Доменная модель названий товаров и проверок CRUD.
 * Количество и флаг покупки представлены в слое отображения/хранения.
 * Сигналы позволяют UI реагировать на изменения, не связывая модель с виджетами.
 */
class ShoppingListModel : public QObject
{
    Q_OBJECT

public:
    explicit ShoppingListModel(QObject *parent = nullptr);

    QStringList items() const;
    int count() const;

public slots:
    void addItem(const QString &name);
    void removeItem(const QString &name);
    void updateItem(const QString &oldName, const QString &newName, int quantity);

signals:
    void itemAdded(const QString &name);
    void itemRemoved(const QString &name);
    void itemUpdated(const QString &oldName, const QString &newName, int quantity);
    void itemCountChanged(int count);
    void errorOccurred(const QString &message);

private:
    QStringList m_items;
};

#endif // SHOPPINGLISTMODEL_H
