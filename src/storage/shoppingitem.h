#ifndef SHOPPINGITEM_H
#define SHOPPINGITEM_H

#include <QString>

/** Доменная запись списка покупок, не зависящая от Qt Widgets. */
struct ShoppingItem
{
    QString name;
    int quantity = 1;
    bool bought = false;
};

#endif // SHOPPINGITEM_H
