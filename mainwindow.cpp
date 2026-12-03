#include "mainwindow.h"
#include "shoppinglistmodel.h"

#include <QAbstractAnimation>
#include <QAbstractItemView>
#include <QApplication>
#include <QCheckBox>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMessageBox>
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
      m_proxyModel(new QSortFilterProxyModel(this))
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

    m_searchEdit = new QLineEdit(central);
    m_searchEdit->setPlaceholderText("Поиск по списку...");
    layout->addWidget(m_searchEdit);

    m_proxyModel->setSourceModel(m_itemModel);
    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxyModel->setFilterKeyColumn(0);

    m_itemList = new QListView(central);
    m_itemList->setModel(m_proxyModel);
    m_itemList->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_itemList->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(m_itemList, 1);

    auto *actions = new QHBoxLayout;
    auto *removeButton = new QPushButton("Удалить выбранный", central);
    auto *clearButton = new QPushButton("Очистить список", central);
    actions->addWidget(removeButton);
    actions->addWidget(clearButton);
    layout->addLayout(actions);

    m_countLabel = new QLabel("Куплено: 0 из 0", central);
    layout->addWidget(m_countLabel);
    m_progress = new ProgressWidget(central);
    layout->addWidget(m_progress);

    m_statusLabel = new QLabel("Готово  |  Ctrl+S — сохранить  |  Ctrl+N — очистить  |  Ctrl+F — поиск", central);
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

    setCentralWidget(central);

    connect(addButton, &QPushButton::clicked, this, &MainWindow::addCurrentItem);
    connect(m_itemEdit, &QLineEdit::returnPressed, this, &MainWindow::addCurrentItem);
    connect(removeButton, &QPushButton::clicked, this, &MainWindow::removeSelectedItem);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::clearList);
    connect(m_searchEdit, &QLineEdit::textChanged,
            m_proxyModel, &QSortFilterProxyModel::setFilterFixedString);

    connect(m_model, &ShoppingListModel::itemAdded, this, [this](const QString &name) {
        auto *item = new QStandardItem(name + "  × " + m_quantityEdit->text());
        item->setCheckable(true);
        item->setEditable(false);
        m_itemModel->appendRow(item);
        updateProgress();
        showNotification("Добавлен товар: " + name);
    });
    connect(m_model, &ShoppingListModel::itemRemoved, this, [this](const QString &name) {
        for (int row = 0; row < m_itemModel->rowCount(); ++row) {
            if (m_itemModel->item(row)->text().startsWith(name + "  × ")) {
                m_itemModel->removeRow(row);
                break;
            }
        }
        updateProgress();
    });
    connect(m_model, &ShoppingListModel::errorOccurred, this, &MainWindow::showError);
    connect(m_itemModel, &QStandardItemModel::itemChanged,
            this, [this](QStandardItem *) { updateProgress(); });

    qApp->installEventFilter(this);
    updateProgress();
}

MainWindow::~MainWindow()
{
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
    m_model->removeItem(name);
}

void MainWindow::clearList()
{
    m_itemModel->clear();
    // Сброс модели предметной области выполняется через удаление всех записей.
    const QStringList names = m_model->items();
    for (const QString &name : names)
        m_model->removeItem(name);
    updateProgress();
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
