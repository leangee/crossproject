#include "mainwindow.h"
#include "../models/shoppinglistmodel.h"
#include "../services/dataimporter.h"
#include "../services/remindermanager.h"
#include "../storage/shoppinglistrepository.h"
#include "labfeatures.h"


#include <QStyleFactory>
#include <QAbstractAnimation>
#include <QAbstractItemView>
#include <QApplication>
#include <QDebug>
#include <QComboBox>
#include <QDialog>
#include <QInputDialog>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QSettings>
#include <QSignalBlocker>
#include <QActionGroup>
#include <QList>
#include <QPair>
#include <QThread>
#include <QProgressBar>
#include <QMetaObject>
#include <QFont>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMessageBox>
#include <QMenu>
#include <QMenuBar>
#include <QAction>
#include <QToolBar>
#include <QStatusBar>
#include <QPainter>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSortFilterProxyModel>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QTextStream>
#include <QVBoxLayout>
#include <QWidget>

namespace {
// Данные записи хранятся в ролях модели, а не извлекаются из форматированной подписи.
constexpr int ItemNameRole = Qt::UserRole + 1;
constexpr int ItemQuantityRole = Qt::UserRole + 2;
}

// Прокси-модель объединяет текстовый поиск, фильтр покупки и сортировку.
class StatusFilterProxyModel : public QSortFilterProxyModel
{
public:
    explicit StatusFilterProxyModel(QObject *parent = nullptr)
        : QSortFilterProxyModel(parent)
    {
    }

    void setStatusFilter(int status)
    {
        m_status = status;
        invalidateFilter();
    }

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override
    {
        // Сначала учитываем обычный текстовый поиск.
        if (!QSortFilterProxyModel::filterAcceptsRow(sourceRow, sourceParent))
            return false;

        if (m_status == 0)
            return true;

        const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
        const bool bought = index.data(Qt::CheckStateRole).toInt() == Qt::Checked;
        return m_status == 2 ? bought : !bought;
    }

private:
    int m_status = 0; // 0 — все товары, 1 — не куплено, 2 — куплено
};

// Прогресс списка рисуется средствами QPainter.
class ProgressWidget : public QWidget
{
public:
    explicit ProgressWidget(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumHeight(24);
    }

    void setProgress(int done, int total)
    {
        m_done = done;
        m_total = total;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QRect bar(0, 4, width(), 14);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#e5e7eb"));
        painter.drawRoundedRect(bar, 7, 7);

        const int percent = m_total > 0 ? (width() * m_done / m_total) : 0;
        painter.setBrush(QColor("#36a269"));
        painter.drawRoundedRect(QRect(0, 4, percent, 14), 7, 7);
    }

private:
    int m_done = 0;
    int m_total = 0;
};

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_repository(std::make_unique<ShoppingListRepository>()),
      m_model(new ShoppingListModel(this)),
      m_itemModel(new QStandardItemModel(this)),
      m_proxyModel(nullptr),
      m_reminderManager(new ReminderManager(this))
{
    setWindowTitle("Список покупок");
    resize(620, 680);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);

    auto *title = new QLabel("Мой список покупок", central);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 3);
    titleFont.setBold(true);
    title->setFont(titleFont);
    layout->addWidget(title);

    auto *addLayout = new QHBoxLayout;
    m_itemEdit = new QLineEdit(central);
    m_itemEdit->setPlaceholderText("Название товара");
    m_itemEdit->setMaxLength(80);
    m_itemEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression("[^\\r\\n]{1,80}"), m_itemEdit));
    m_quantityEdit = new QLineEdit(central);
    m_quantityEdit->setPlaceholderText("Кол-во");
    m_quantityEdit->setMaximumWidth(85);
    m_quantityEdit->setText("1");
    m_quantityEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression("[1-9][0-9]{0,2}"), m_quantityEdit));
    auto *addButton = new QPushButton("Добавить", central);
    addLayout->addWidget(m_itemEdit, 1);
    addLayout->addWidget(m_quantityEdit);
    addLayout->addWidget(addButton);
    layout->addLayout(addLayout);

    auto *filterLayout = new QHBoxLayout;
    m_searchEdit = new QLineEdit(central);
    m_searchEdit->setPlaceholderText("Поиск по списку...");
    m_searchEdit->setMaxLength(80);
    filterLayout->addWidget(m_searchEdit, 1);
    m_statusFilter = new QComboBox(central);
    m_statusFilter->addItems({ "Все товары", "Не куплено", "Куплено" });
    filterLayout->addWidget(m_statusFilter);
    layout->addLayout(filterLayout);

    m_proxyModel = new StatusFilterProxyModel(this);
    m_proxyModel->setSourceModel(m_itemModel);
    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxyModel->setFilterKeyColumn(0);
    m_proxyModel->sort(0, Qt::AscendingOrder);

    m_itemList = new QListView(central);
    m_itemList->setModel(m_proxyModel);

    // Используем единый стиль Qt для корректного отображения флажков.
    m_itemList->setStyle(QStyleFactory::create("Fusion"));

    m_itemList->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_itemList->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(m_itemList, 1);

    auto *actions = new QHBoxLayout;
    auto *editButton = new QPushButton("Изменить выбранный", central);
    auto *removeButton = new QPushButton("Удалить выбранный", central);
    auto *clearButton = new QPushButton("Очистить список", central);
    auto *importButton = new QPushButton("Импорт TXT", central);
    auto *aboutButton = new QPushButton("О программе", central);
    actions->addWidget(editButton);
    actions->addWidget(removeButton);
    actions->addWidget(clearButton);
    actions->addWidget(importButton);
    actions->addWidget(aboutButton);
    layout->addLayout(actions);
    m_importProgress = new QProgressBar(central);
    m_importProgress->setRange(0, 100);
    m_importProgress->setValue(0);
    m_importProgress->setFormat("Импорт: %p%");
    layout->addWidget(m_importProgress);

    m_countLabel = new QLabel("Куплено: 0 из 0", central);
    layout->addWidget(m_countLabel);
    m_progress = new ProgressWidget(central);
    layout->addWidget(m_progress);

    m_statusLabel = new QLabel("Готово  |  Ctrl+S — сохранить  |  Ctrl+N — очистить  |  Ctrl+F — поиск", central);
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

    setCentralWidget(central);

    auto *fileMenu = menuBar()->addMenu("Файл");
    auto *exportAction = fileMenu->addAction("Экспорт в TXT");
    auto *importAction = fileMenu->addAction("Импорт TXT/CSV");
    fileMenu->addSeparator();
    auto *exitAction = fileMenu->addAction("Выход");

    auto *editMenu = menuBar()->addMenu("Правка");
    auto *clearAction = editMenu->addAction("Очистить список");
    auto *searchAction = editMenu->addAction("Поиск");

    auto *helpMenu = menuBar()->addMenu("Справка");
    auto *aboutAction = helpMenu->addAction("О программе");

    // Напоминания настраиваются пользователем и сохраняются между запусками.
    auto *reminderMenu = menuBar()->addMenu("Напоминания");
    auto *reminderGroup = new QActionGroup(reminderMenu);
    reminderGroup->setExclusive(true);
    const QList<QPair<QString, int>> reminderOptions = {
        {"Выключены", 0}, {"Каждые 15 минут", 15},
        {"Каждые 30 минут", 30}, {"Каждый час", 60}
    };
    for (const auto &option : reminderOptions) {
        QAction *action = reminderMenu->addAction(option.first);
        action->setCheckable(true);
        action->setData(option.second);
        reminderGroup->addAction(action);
        connect(action, &QAction::triggered, this, [this, action] {
            const int minutes = action->data().toInt();
            m_reminderManager->setIntervalMinutes(minutes);
            QSettings().setValue("reminders/intervalMinutes", minutes);
            showNotification(minutes == 0 ? "Напоминания отключены"
                                          : QString("Напоминания: каждые %1 мин.").arg(minutes));
        });
    }
    int savedInterval = QSettings().value("reminders/intervalMinutes", 30).toInt();
    if (savedInterval != 0 && savedInterval != 15 && savedInterval != 30 && savedInterval != 60)
        savedInterval = 30;
    m_reminderManager->setIntervalMinutes(savedInterval);
    for (QAction *action : reminderGroup->actions())
        action->setChecked(action->data().toInt() == savedInterval);
    connect(m_reminderManager, &ReminderManager::reminderDue,
            this, &MainWindow::showReminder);
    auto *extraMenu = menuBar()->addMenu("Дополнительно");
    auto *labFeaturesAction = extraMenu->addAction("Лабораторные функции");
    connect(labFeaturesAction, &QAction::triggered, this, [this] {
        auto *dialog = new QDialog(this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle("Дополнительные лабораторные функции");
        dialog->resize(760, 560);
        auto *dialogLayout = new QVBoxLayout(dialog);
        dialogLayout->addWidget(new LabFeaturesWidget(dialog));
        dialog->show();
    });

    auto *toolBar = addToolBar("Основные действия");
    toolBar->addAction(importAction);
    toolBar->addAction(exportAction);
    toolBar->addAction(clearAction);
    toolBar->addAction(aboutAction);

    statusBar()->showMessage("Готово");

    connect(exportAction, &QAction::triggered, this, &MainWindow::saveList);
    connect(importAction, &QAction::triggered, this, &MainWindow::importItems);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
    connect(clearAction, &QAction::triggered, this, &MainWindow::clearList);
    connect(searchAction, &QAction::triggered, this, [this] {
        m_searchEdit->setFocus();
        m_searchEdit->selectAll();
    });
    connect(aboutAction, &QAction::triggered, aboutButton, &QPushButton::click);

    connect(addButton, &QPushButton::clicked, this, &MainWindow::addCurrentItem);
    connect(m_itemEdit, &QLineEdit::returnPressed, this, &MainWindow::addCurrentItem);
    connect(editButton, &QPushButton::clicked, this, &MainWindow::editSelectedItem);
    connect(removeButton, &QPushButton::clicked, this, &MainWindow::removeSelectedItem);
    connect(m_statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::applyStatusFilter);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::clearList);
    connect(importButton, &QPushButton::clicked, this, &MainWindow::importItems);
    connect(aboutButton, &QPushButton::clicked, this, [this] {
        QFile resource(QStringLiteral(":/assets/about.txt"));
        if (resource.open(QIODevice::ReadOnly | QIODevice::Text))
            QMessageBox::about(this, QStringLiteral("О программе"), QString::fromUtf8(resource.readAll()));
        else
            showError(QStringLiteral("Не удалось прочитать встроенный ресурс"));
    });
    connect(m_searchEdit, &QLineEdit::textChanged,
            m_proxyModel, &QSortFilterProxyModel::setFilterFixedString);

    // MainWindow синхронизирует доменную модель с Qt-представлением; данные сохраняются в SQLite.
    connect(m_model, &ShoppingListModel::itemAdded, this, [this](const QString &name) {
        bool quantityOk = false;
        const int quantity = m_quantityEdit->text().toInt(&quantityOk);
        auto *item = new QStandardItem(
            name + "  × " + QString::number(quantityOk ? quantity : 1));

        item->setData(name, ItemNameRole);
        item->setData(quantityOk ? qBound(1, quantity, 999) : 1, ItemQuantityRole);

        item->setCheckable(true);
        item->setCheckState(Qt::Unchecked);
        item->setEditable(false);

        m_itemModel->appendRow(item);
        updateProgress();
        if (!m_loadingData) {
            qInfo().noquote() << "Добавлен товар:" << name;
            showNotification("Добавлен товар: " + name);
            saveData();
        }
    });
    connect(m_model, &ShoppingListModel::itemRemoved, this, [this](const QString &name) {
        for (int row = 0; row < m_itemModel->rowCount(); ++row) {
            if (m_itemModel->item(row)->data(ItemNameRole).toString() == name) {
                m_itemModel->removeRow(row);
                break;
            }
        }
        updateProgress();
        saveData();
        showNotification("Товар удалён: " + name);
    });
    connect(m_model, &ShoppingListModel::itemUpdated, this,
            [this](const QString &oldName, const QString &newName, int quantity) {
        for (int row = 0; row < m_itemModel->rowCount(); ++row) {
            QStandardItem *item = m_itemModel->item(row);
            if (item->data(ItemNameRole).toString() == oldName) {
                const QSignalBlocker blocker(m_itemModel);
                item->setText(newName + "  × " + QString::number(quantity));
                item->setData(newName, ItemNameRole);
                item->setData(quantity, ItemQuantityRole);
                break;
            }
        }
        saveData();
        showNotification("Данные товара изменены");
    });
    connect(m_model, &ShoppingListModel::errorOccurred, this, &MainWindow::showError);
    connect(m_itemModel, &QStandardItemModel::itemChanged,
            this, [this](QStandardItem *) {
        updateProgress();
        saveData();
        if (!m_loadingData)
            showNotification("Статус покупки обновлён");
    });

    qApp->installEventFilter(this);
    if (initializeDatabase()) {
        loadData();
    } else {
        showError("Не удалось открыть базу данных SQLite.");
    }
    updateProgress();
}

MainWindow::~MainWindow()
{
    stopImporter();
    qApp->removeEventFilter(this);
    // unique_ptr закрывает SQLite-соединение через деструктор репозитория.
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Данные сохраняются до закрытия соединения, незавершённый импорт останавливается.
    saveData();
    stopImporter();
    event->accept();
}

void MainWindow::showReminder(int pendingCount)
{
    const QString message = QString("В списке осталось непокупленных товаров: %1.").arg(pendingCount);
    showNotification(message);
    QMessageBox::information(this, "Напоминание о покупках", message);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    Q_UNUSED(watched);
    if (event->type() != QEvent::KeyPress)
        return QMainWindow::eventFilter(watched, event);

    auto *key = static_cast<QKeyEvent *>(event);
    if (!(key->modifiers() & Qt::ControlModifier))
        return QMainWindow::eventFilter(watched, event);

    if (key->key() == Qt::Key_S) {
        saveList();
        return true;
    }
    if (key->key() == Qt::Key_N) {
        clearList();
        return true;
    }
    if (key->key() == Qt::Key_F) {
        m_searchEdit->setFocus();
        m_searchEdit->selectAll();
        return true;
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::addCurrentItem()
{
    const QString name = m_itemEdit->text().trimmed();
    if (name.isEmpty()) {
        showError("Введите название товара.");
        return;
    }
    m_model->addItem(name);
    m_itemEdit->clear();
    m_itemEdit->setFocus();
}

void MainWindow::editSelectedItem()
{
    const QModelIndex proxyIndex = m_itemList->currentIndex();
    if (!proxyIndex.isValid()) {
        showError("Сначала выберите товар.");
        return;
    }
    const QModelIndex sourceIndex = m_proxyModel->mapToSource(proxyIndex);
    QStandardItem *item = m_itemModel->itemFromIndex(sourceIndex);
    if (!item) {
        showError("Не удалось получить выбранный товар.");
        return;
    }
    const QString oldName = item->data(ItemNameRole).toString();
    const int oldQuantity = item->data(ItemQuantityRole).toInt();

    bool nameAccepted = false;
    const QString newName = QInputDialog::getText(
        this, "Изменение товара", "Название:", QLineEdit::Normal,
        oldName, &nameAccepted).trimmed();
    if (!nameAccepted) return;

    bool quantityAccepted = false;
    const int quantity = QInputDialog::getInt(
        this, "Изменение товара", "Количество:", oldQuantity,
        1, 999, 1, &quantityAccepted);
    if (!quantityAccepted) return;
    m_model->updateItem(oldName, newName, quantity);
}

void MainWindow::removeSelectedItem()
{
    const QModelIndex proxyIndex = m_itemList->currentIndex();
    if (!proxyIndex.isValid()) {
        showError("Сначала выберите товар.");
        return;
    }
    const QModelIndex sourceIndex = m_proxyModel->mapToSource(proxyIndex);
    QStandardItem *selectedItem = m_itemModel->itemFromIndex(sourceIndex);
    if (!selectedItem) {
        showError("Не удалось получить выбранный товар.");
        return;
    }
    const QString name = selectedItem->data(ItemNameRole).toString();
    const auto answer = QMessageBox::question(
        this, "Подтверждение удаления",
        "Удалить товар «" + name + "»?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer == QMessageBox::Yes)
        m_model->removeItem(name);
}

void MainWindow::applyStatusFilter(int index)
{
    static_cast<StatusFilterProxyModel *>(m_proxyModel)->setStatusFilter(index);
}

void MainWindow::clearList()
{
    m_itemModel->clear();
    // Сброс модели предметной области выполняется через удаление всех записей.
    const QStringList names = m_model->items();
    for (const QString &name : names)
        m_model->removeItem(name);
    updateProgress();
    saveData();
    qInfo() << "Список очищен";
    showNotification("Список очищен");
}

void MainWindow::saveList()
{
    const QString path = QFileDialog::getSaveFileName(
        this, "Сохранить список покупок", "shopping-list.txt", "Текстовые файлы (*.txt)");
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        showError("Не удалось сохранить файл.");
        return;
    }
    QTextStream stream(&file);
    for (int row = 0; row < m_itemModel->rowCount(); ++row) {
        const auto *item = m_itemModel->item(row);
        stream << (item->checkState() == Qt::Checked ? "[x] " : "[ ] ")
               << item->text() << "\n";
    }
    qInfo().noquote() << "Список экспортирован:" << path;
    showNotification("Список сохранён");
}

void MainWindow::updateProgress()
{
    int done = 0;
    const int total = m_itemModel->rowCount();
    for (int row = 0; row < total; ++row) {
        if (m_itemModel->item(row)->checkState() == Qt::Checked)
            ++done;
    }
    m_countLabel->setText(QString("Куплено: %1 из %2").arg(done).arg(total));
    m_progress->setProgress(done, total);
    m_reminderManager->setPendingCount(total - done);
}

void MainWindow::showError(const QString &message)
{
    qWarning().noquote() << message;
    showNotification(message);
}

void MainWindow::showNotification(const QString &message)
{
    m_statusLabel->setText(message);
    auto *effect = new QGraphicsOpacityEffect(m_statusLabel);
    m_statusLabel->setGraphicsEffect(effect);
    auto *animation = new QPropertyAnimation(effect, "opacity", effect);
    animation->setDuration(450);
    animation->setStartValue(0.35);
    animation->setEndValue(1.0);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

bool MainWindow::initializeDatabase()
{
    QString error;
    if (!m_repository->open(&error)) {
        m_storageReady = false;
        qCritical().noquote() << "Ошибка открытия хранилища SQLite:" << error;
        return false;
    }
    m_storageReady = true;
    qInfo() << "Хранилище SQLite успешно открыто";
    return true;
}

void MainWindow::saveData()
{
    if (m_loadingData || !m_storageReady || !m_repository)
        return;

    QList<ShoppingItem> records;
    records.reserve(m_itemModel->rowCount());
    for (int row = 0; row < m_itemModel->rowCount(); ++row) {
        const QStandardItem *item = m_itemModel->item(row);
        if (!item) continue;
        const QString name = item->data(ItemNameRole).toString().trimmed();
        if (name.isEmpty()) continue;
        const int quantity = qBound(1, item->data(ItemQuantityRole).toInt(), 999);
        records.append({name, quantity, item->checkState() == Qt::Checked});
    }

    QString error;
    if (!m_repository->save(records, &error))
        showError("Ошибка сохранения данных: " + error);
}

void MainWindow::loadData()
{
    if (!m_storageReady || !m_repository)
        return;

    QList<ShoppingItem> records;
    QString error;
    if (!m_repository->load(&records, &error)) {
        showError("Не удалось прочитать базу данных: " + error);
        return;
    }

    m_loadingData = true;
    for (const ShoppingItem &record : records) {
        m_quantityEdit->setText(QString::number(record.quantity));
        m_model->addItem(record.name);
        // Ищем строку по стабильному полю, не предполагая, что добавление обязательно прошло.
        for (int row = 0; row < m_itemModel->rowCount(); ++row) {
            QStandardItem *item = m_itemModel->item(row);
            if (item && item->data(ItemNameRole).toString() == record.name) {
                item->setCheckState(record.bought ? Qt::Checked : Qt::Unchecked);
                break;
            }
        }
    }
    m_quantityEdit->setText(QStringLiteral("1"));
    m_loadingData = false;
}

void MainWindow::importItems()
{
    qInfo() << "Открыт диалог импорта";
    if (m_importThread)
        return;

    const QString path = QFileDialog::getOpenFileName(
        this, "Импорт товаров", QString(), "Текстовые файлы (*.txt *.csv);;Все файлы (*)");
    if (path.isEmpty())
        return;

    m_importThread = new QThread(this);
    m_importer = new DataImporter;
    m_importer->moveToThread(m_importThread);

    connect(m_importThread, &QThread::started, this, [this, path]() {
        QMetaObject::invokeMethod(m_importer, "importTextFile", Qt::QueuedConnection,
                                  Q_ARG(QString, path));
    });
    connect(m_importer, &DataImporter::progressChanged,
            m_importProgress, &QProgressBar::setValue, Qt::QueuedConnection);
    connect(m_importer, &DataImporter::itemsReady,
            this, &MainWindow::finishImport, Qt::QueuedConnection);
    connect(m_importer, &DataImporter::errorOccurred,
            this, &MainWindow::showError, Qt::QueuedConnection);
    connect(m_importer, &DataImporter::itemsReady, m_importThread, &QThread::quit);
    connect(m_importer, &DataImporter::errorOccurred, m_importThread, &QThread::quit);
    connect(m_importThread, &QThread::finished, m_importer, &QObject::deleteLater);
    connect(m_importThread, &QThread::finished, this, [this]() {
        m_importThread->deleteLater();
        m_importThread = nullptr;
        m_importer = nullptr;
        showNotification("Импорт завершён");
    });

    m_importProgress->setValue(0);
    m_importThread->start();
}

void MainWindow::finishImport(const QStringList &items)
{
    int added = 0;
    for (const QString &line : items) {
        const QString name = line.trimmed();
        if (name.isEmpty())
            continue;
        const QStringList fields = name.split(QRegularExpression("[;,]"));
        const QString product = fields.value(0).trimmed();
        if (product.isEmpty())
            continue;
        QString quantity = fields.value(1, "1").trimmed();
        if (!QRegularExpression("[1-9][0-9]{0,2}").match(quantity).hasMatch())
            quantity = "1";
        const QString previousQuantity = m_quantityEdit->text();
        m_quantityEdit->setText(quantity);
        const int before = m_itemModel->rowCount();
        m_model->addItem(product);
        if (m_itemModel->rowCount() > before)
            ++added;
        m_quantityEdit->setText(previousQuantity);
    }
    saveData();
    qInfo() << "Импорт завершён, добавлено:" << added;
    showNotification(QString("Импортировано товаров: %1").arg(added));
}

void MainWindow::stopImporter()
{
    if (!m_importThread)
        return;
    if (m_importer)
        m_importer->cancel();
    m_importThread->quit();
    m_importThread->wait();
    m_importThread = nullptr;
    m_importer = nullptr;
}
