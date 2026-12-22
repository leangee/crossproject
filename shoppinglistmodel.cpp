#include "shoppinglistmodel.h"

#include <QDebug>

ShoppingListModel::ShoppingListModel(QObject *parent)
    : QObject(parent)
{
    qDebug() << "ShoppingListModel created";
}

QStringList ShoppingListModel::items() const
{
    return m_items;
}

int ShoppingListModel::count() const
{
    return m_items.size();
}

void ShoppingListModel::addItem(const QString &name)
{
    const QString cleanedName = name.trimmed();

    if (cleanedName.isEmpty()) {
        emit errorOccurred("Введите название товара.");
        return;
    }

    for (const QString &item : m_items) {
        if (item.compare(cleanedName, Qt::CaseInsensitive) == 0) {
            emit errorOccurred("Такой товар уже есть в списке.");
            return;
        }
    }

    m_items.append(cleanedName);
    qDebug() << "Товар добавлен:" << cleanedName;
    emit itemAdded(cleanedName);
    emit itemCountChanged(m_items.size());
}

void ShoppingListModel::removeItem(const QString &name)
{
    const int index = m_items.indexOf(name);
    if (index < 0) {
        emit errorOccurred("Выберите товар для удаления.");
        return;
    }

    const QString removedName = m_items.takeAt(index);
    qDebug() << "Товар удалён:" << removedName;
    emit itemRemoved(removedName);
    emit itemCountChanged(m_items.size());
}


void ShoppingListModel::updateItem(const QString &oldName, const QString &newName, int quantity)
{
    const QString cleanedName = newName.trimmed();
    if (cleanedName.isEmpty() || quantity < 1 || quantity > 999) {
        emit errorOccurred("Введите корректное название и количество от 1 до 999.");
        return;
    }
    const int index = m_items.indexOf(oldName);
    if (index < 0) {
        emit errorOccurred("Товар для редактирования не найден.");
        return;
    }
    for (int i = 0; i < m_items.size(); ++i) {
        if (i != index && m_items.at(i).compare(cleanedName, Qt::CaseInsensitive) == 0) {
            emit errorOccurred("Товар с таким названием уже есть в списке.");
            return;
        }
    }
    m_items[index] = cleanedName;
    emit itemUpdated(oldName, cleanedName, quantity);
}
