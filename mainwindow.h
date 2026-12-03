#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMetaObject>

class QLabel;
class QLineEdit;
class QListView;
class QStandardItemModel;
class QSortFilterProxyModel;
class QTimer;
class ShoppingListModel;
class ProgressWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void addCurrentItem();
    void removeSelectedItem();
    void showError(const QString &message);
    void saveList();
    void clearList();

private:
    void updateProgress();
    void showNotification(const QString &message);

    ShoppingListModel *m_model;
    QStandardItemModel *m_itemModel;
    QSortFilterProxyModel *m_proxyModel;
    QLineEdit *m_itemEdit;
    QLineEdit *m_searchEdit;
    QLineEdit *m_quantityEdit;
    QListView *m_itemList;
    QLabel *m_countLabel;
    QLabel *m_statusLabel;
    ProgressWidget *m_progress;
};

#endif // MAINWINDOW_H
