#include "mainwindow.h"
#include "shoppinglistmodel.h"
#include "dataimporter.h"

#include <QAbstractAnimation>
#include <QAbstractItemView>
#include <QApplication>
#include <QDebug>
#include <QCheckBox>
#include <QComboBox>
#include <QInputDialog>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QDir>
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
      m_model(new ShoppingListModel(this)),
      m_itemModel(new QStandardItemModel(this)),
      m_proxyModel(nullptr)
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

    connect(m_model, &ShoppingListModel::itemAdded, this, [this](const QString &name) {
        auto *item = new QStandardItem(name + "  × " + m_quantityEdit->text());
        item->setCheckable(true);
        item->setEditable(false);
        m_itemModel->appendRow(item);
        updateProgress();
        qInfo().noquote() << "Добавлен товар:" << name;
        showNotification("Добавлен товар: " + name);
        saveData();
    });
    connect(m_model, &ShoppingListModel::itemRemoved, this, [this](const QString &name) {
        for (int row = 0; row < m_itemModel->rowCount(); ++row) {
            if (m_itemModel->item(row)->text().startsWith(name + "  × ")) {
                m_itemModel->removeRow(row);
                break;
            }
        }
        updateProgress();
        saveData();
    });
    connect(m_model, &ShoppingListModel::itemUpdated, this,
            [this](const QString &oldName, const QString &newName, int quantity) {
        for (int row = 0; row < m_itemModel->rowCount(); ++row) {
            QStandardItem *item = m_itemModel->item(row);
            if (item->text().startsWith(oldName + "  × ")) {
                item->setText(newName + "  × " + QString::number(quantity));
                break;
            }
        }
        saveData();
        showNotification("Данные товара изменены");
    });
    connect(m_model, &ShoppingListModel::errorOccurred, this, &MainWindow::showError);
    connect(m_itemModel, &QStandardItemModel::itemChanged,
            this, [this](QStandardItem *) { updateProgress(); saveData(); });

    qApp->installEventFilter(this);
    loadData();
    updateProgress();
}

MainWindow::~MainWindow()
{
    stopImporter();
    qApp->removeEventFilter(this);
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
    const QString oldDisplay = item->text();
    const QString oldName = oldDisplay.section("  × ", 0, 0);
    const int oldQuantity = oldDisplay.section("  × ", 1, 1).toInt();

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
    const QString display = m_itemModel->itemFromIndex(sourceIndex)->text();
    const QString name = display.section("  × ", 0, 0);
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

void MainWindow::saveData()
{
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!QDir().mkpath(directory)) {
        showNotification("Не удалось создать каталог данных");
        return;
    }

    QJsonArray items;
    for (int row = 0; row < m_itemModel->rowCount(); ++row) {
        const QStandardItem *item = m_itemModel->item(row);
        const QString text = item->text();
        const QString name = text.section("  × ", 0, 0);
        const int quantity = text.section("  × ", 1, 1).toInt();
        items.append(QJsonObject{
            {"name", name},
            {"quantity", quantity > 0 ? quantity : 1},
            {"bought", item->checkState() == Qt::Checked}
        });
    }

    QFile file(QDir(directory).filePath("shopping-list.json"));
    if (!file.open(QIODevice::WriteOnly)) {
        showNotification("Не удалось сохранить данные: " + file.errorString());
        return;
    }
    file.write(QJsonDocument(QJsonObject{{"items", items}}).toJson(QJsonDocument::Indented));
}

void MainWindow::loadData()
{
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QFile file(QDir(directory).filePath("shopping-list.json"));
    if (!file.exists() || !file.open(QIODevice::ReadOnly))
        return;

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        showNotification("Файл сохранения повреждён");
        return;
    }

    const QJsonArray items = document.object().value("items").toArray();
    for (const QJsonValue &value : items) {
        const QJsonObject object = value.toObject();
        const QString name = object.value("name").toString().trimmed();
        if (name.isEmpty())
            continue;
        m_quantityEdit->setText(QString::number(qMax(1, object.value("quantity").toInt(1))));
        m_model->addItem(name);
        if (m_itemModel->rowCount() > 0)
            m_itemModel->item(m_itemModel->rowCount() - 1)->setCheckState(
                object.value("bought").toBool() ? Qt::Checked : Qt::Unchecked);
    }
    m_quantityEdit->setText("1");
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
