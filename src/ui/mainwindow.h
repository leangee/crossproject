#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <memory>
#include <QStringList>
#include <QCloseEvent>

class QLabel;
class QLineEdit;
class QListView;
class QStandardItemModel;
class QSortFilterProxyModel;
class ShoppingListModel;
class ProgressWidget;
class QThread;
class QProgressBar;
class QComboBox;
class DataImporter;
class ReminderManager;
class ShoppingListRepository;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;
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
    void showReminder(int pendingCount);

    std::unique_ptr<ShoppingListRepository> m_repository;
    bool m_loadingData = false;
    bool m_storageReady = false;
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
    ReminderManager *m_reminderManager = nullptr;
};

#endif // MAINWINDOW_H
