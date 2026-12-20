#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMetaObject>
#include <QStringList>
#include <QSqlDatabase>

class QLabel;
class QLineEdit;
class QListView;
class QStandardItemModel;
class QSortFilterProxyModel;
class QTimer;
class ShoppingListModel;
class ProgressWidget;
class QThread;
class QProgressBar;
class QComboBox;
class DataImporter;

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
    void editSelectedItem();
    void applyStatusFilter(int index);
    void showError(const QString &message);
    void saveList();
    void clearList();
    void importItems();
    void finishImport(const QStringList &items);

private:
    void updateProgress();
    void showNotification(const QString &message);
    bool initializeDatabase();
    void loadData();
    void saveData();
    void stopImporter();

    QSqlDatabase m_database;
    bool m_loadingData = false;
    ShoppingListModel *m_model;
    QStandardItemModel *m_itemModel;
    QSortFilterProxyModel *m_proxyModel;
    QLineEdit *m_itemEdit;
    QLineEdit *m_searchEdit;
    QComboBox *m_statusFilter;
    QLineEdit *m_quantityEdit;
    QListView *m_itemList;
    QLabel *m_countLabel;
    QLabel *m_statusLabel;
    ProgressWidget *m_progress;
    QProgressBar *m_importProgress;
    QThread *m_importThread = nullptr;
    DataImporter *m_importer = nullptr;
};

#endif // MAINWINDOW_H
