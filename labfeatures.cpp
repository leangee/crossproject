#include "labfeatures.h"

#include <QApplication>
#include <QComboBox>
#include <QColorDialog>
#include <QAbstractItemView>
#include <QPalette>
#include <QPen>
#include <QRect>
#include <QSize>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QListView>
#include <QPushButton>
#include <QSlider>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QSizePolicy>
#include <QStringListModel>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QMouseEvent>
#include <QEvent>
#include <QKeyEvent>
#include <QGraphicsOpacityEffect>
#include <QDialog>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QSequentialAnimationGroup>
#include <QPauseAnimation>
#include <QEasingCurve>
#include <QAbstractAnimation>
#include <QDebug>

// ЛР5: делегат отделяет отрисовку и редактирование элемента от QListView.
class ShoppingDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &,
                          const QModelIndex &) const override {
        return new QLineEdit(parent);
    }
    void setEditorData(QWidget *editor, const QModelIndex &index) const override {
        if (auto *edit = qobject_cast<QLineEdit *>(editor))
            edit->setText(index.data(Qt::EditRole).toString());
    }
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override {
        if (auto *edit = qobject_cast<QLineEdit *>(editor))
            model->setData(index, edit->text().trimmed(), Qt::EditRole);
    }
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                              const QModelIndex &) const override {
        editor->setGeometry(option.rect);
    }
    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override {
        QStyledItemDelegate::paint(painter, option, index);
        painter->save();
        painter->setPen(Qt::NoPen);
        painter->setBrush(option.palette.color(QPalette::Highlight));
        painter->drawEllipse(QRect(option.rect.left()+5, option.rect.center().y()-4, 8, 8));
        painter->restore();
    }
};

// ЛР6: все операции рисования находятся в paintEvent; мышь меняет данные.
class ShoppingCanvas : public QWidget
{
    struct Shape { int type; QPoint a; QPoint b; QColor color; };
public:
    explicit ShoppingCanvas(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumSize(300, 180);
        setAutoFillBackground(true);
        setPalette(QPalette(Qt::white));
    }
    void setTool(int tool) { m_tool = tool; }
    void setColor(const QColor &color) { m_color = color; }
    void clear() { m_shapes.clear(); update(); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), Qt::white);
        auto draw = [&p](const Shape &s) {
            p.setPen(QPen(s.color, 3, Qt::SolidLine, Qt::RoundCap));
            const QRect r(s.a, s.b);
            if (s.type == 0) p.drawLine(s.a, s.b);
            else if (s.type == 1) p.drawRect(r.normalized());
            else p.drawEllipse(r.normalized());
        };
        for (const Shape &s : m_shapes) draw(s);
        if (m_active) draw(m_current);
    }
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() != Qt::LeftButton) return;
        m_current = {m_tool, e->pos(), e->pos(), m_color};
        m_active = true;
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (!m_active) return;
        m_current.b = e->pos(); update();
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if (!m_active || e->button() != Qt::LeftButton) return;
        m_current.b = e->pos(); m_shapes.append(m_current);
        m_active = false; update();
    }
private:
    QVector<Shape> m_shapes;
    Shape m_current;
    QColor m_color = Qt::blue;
    int m_tool = 0;
    bool m_active = false;
};

// ЛР7: фильтр поля пропускает управляющие клавиши и блокирует буквы.
class NumericInputFilter : public QObject
{
public:
    using QObject::QObject;
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() != QEvent::KeyPress) return false;
        auto *edit = qobject_cast<QLineEdit *>(watched);
        if (!edit) return false;
        auto *key = static_cast<QKeyEvent *>(event);
        if (key->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
            return false;
        if (key->key() == Qt::Key_Backspace || key->key() == Qt::Key_Delete ||
            key->key() == Qt::Key_Left || key->key() == Qt::Key_Right ||
            key->key() == Qt::Key_Home || key->key() == Qt::Key_End ||
            key->key() == Qt::Key_Tab || key->key() == Qt::Key_Return)
            return false;
        if (key->text().isEmpty()) return false;
        for (const QChar c : key->text()) if (!c.isDigit()) return true;
        return false;
    }
};

class GlobalHotkeyFilter : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
signals:
    void saveRequested();
    void newRequested();
    void findRequested();
protected:
    bool eventFilter(QObject *, QEvent *event) override {
        if (event->type() != QEvent::KeyPress) return false;
        auto *key = static_cast<QKeyEvent *>(event);
        if (!(key->modifiers() & Qt::ControlModifier)) return false;
        if (key->key() == Qt::Key_S) { emit saveRequested(); return true; }
        if (key->key() == Qt::Key_N) { emit newRequested(); return true; }
        if (key->key() == Qt::Key_F) { emit findRequested(); return true; }
        return false;
    }
};

// ЛР8: спиннер с собственным анимируемым свойством angle.
class ShoppingSpinner : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int angle READ angle WRITE setAngle)
    Q_PROPERTY(QColor spinColor READ spinColor WRITE setSpinColor)
public:
    explicit ShoppingSpinner(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedSize(72, 72);
        m_anim = new QPropertyAnimation(this, "angle", this);
        m_anim->setStartValue(0); m_anim->setEndValue(360);
        m_anim->setDuration(1000); m_anim->setLoopCount(-1);
        m_anim->setEasingCurve(QEasingCurve::Linear);
    }
    int angle() const { return m_angle; }
    void setAngle(int value) { m_angle = value; update(); }
    QColor spinColor() const { return m_color; }
    void setSpinColor(const QColor &value) { m_color = value; update(); }
    void start() { show(); m_anim->start(); }
    void stop() { m_anim->stop(); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        p.save(); p.translate(rect().center()); p.rotate(m_angle);
        for (int i=0; i<12; ++i) {
            p.save(); p.rotate(i*30);
            QColor c = m_color; c.setAlpha(35 + i*18);
            p.setPen(Qt::NoPen); p.setBrush(c);
            p.drawEllipse(QRect(-3,-25,6,6)); p.restore();
        }
        p.restore();
    }
private:
    int m_angle = 0;
    QColor m_color = QColor("#2878c8");
    QPropertyAnimation *m_anim = nullptr;
};

LabFeaturesWidget::LabFeaturesWidget(QWidget *parent) : QWidget(parent)
{
    auto *tabs = new QTabWidget(this);
    auto *root = new QVBoxLayout(this);
    root->addWidget(tabs);

    // ЛР4 — адаптивная форма и изменение QSizePolicy на лету.
    auto *adaptive = new QWidget(tabs);
    auto *af = new QVBoxLayout(adaptive);
    auto *form = new QFormLayout;
    auto *name = new QLineEdit(adaptive);
    auto *email = new QLineEdit(adaptive);
    auto *comment = new QLineEdit(adaptive);
    name->setPlaceholderText("Имя покупателя");
    email->setPlaceholderText("Электронная почта");
    comment->setPlaceholderText("Комментарий к списку");
    name->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    email->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    form->addRow("Имя:", name); form->addRow("Почта:", email); form->addRow("Комментарий:", comment);
    af->addLayout(form);
    auto *policy = new QComboBox(adaptive);
    policy->addItems({"Expanding","Preferred","Minimum","Fixed"});
    af->addWidget(new QLabel("Политика поля комментария:", adaptive));
    af->addWidget(policy);
    auto *space = new QSlider(Qt::Horizontal, adaptive);
    space->setRange(4,24); space->setValue(10); af->addWidget(new QLabel("Отступы и зазоры:", adaptive));
    af->addWidget(space);
    connect(policy, &QComboBox::currentTextChanged, this, [comment](const QString &v) {
        QSizePolicy::Policy p = QSizePolicy::Expanding;
        if (v=="Preferred") p=QSizePolicy::Preferred;
        else if (v=="Minimum") p=QSizePolicy::Minimum;
        else if (v=="Fixed") p=QSizePolicy::Fixed;
        comment->setSizePolicy(p,QSizePolicy::Fixed); comment->updateGeometry();
    });
    connect(space, &QSlider::valueChanged, this, [form](int v) {
        form->setContentsMargins(v,v,v,v); form->setSpacing(v);
    });
    tabs->addTab(adaptive, "ЛР4 · QSizePolicy");

    // ЛР5 — отдельная QStringListModel, QListView и кастомный делегат.
    auto *mv = new QWidget(tabs); auto *ml = new QVBoxLayout(mv);
    auto *model = new QStringListModel(mv);
    auto *view = new QListView(mv); view->setModel(model);
    view->setItemDelegate(new ShoppingDelegate(view));
    view->setEditTriggers(QAbstractItemView::DoubleClicked);
    auto *entry = new QLineEdit(mv); entry->setPlaceholderText("Новый товар");
    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton("Добавить",mv);
    auto *remove = new QPushButton("Удалить",mv);
    auto *clear = new QPushButton("Очистить",mv);
    buttons->addWidget(add); buttons->addWidget(remove); buttons->addWidget(clear);
    ml->addWidget(entry); ml->addWidget(view); ml->addLayout(buttons);
    connect(add,&QPushButton::clicked,mv,[=] {
        const QString s=entry->text().trimmed(); if(s.isEmpty()) return;
        model->insertRow(model->rowCount());
        model->setData(model->index(model->rowCount()-1,0),s,Qt::EditRole);
        entry->clear();
    });
    connect(remove,&QPushButton::clicked,mv,[=] {
        const QModelIndex i=view->currentIndex(); if(i.isValid()) model->removeRow(i.row());
    });
    connect(clear,&QPushButton::clicked,model,[model] { model->setStringList({}); });
    tabs->addTab(mv,"ЛР5 · Model-View");

    // ЛР6 — интерактивный холст.
    auto *paint = new QWidget(tabs); auto *pl = new QVBoxLayout(paint);
    auto *tools = new QHBoxLayout; auto *tool = new QComboBox(paint);
    tool->addItems({"Линия","Прямоугольник","Эллипс"});
    auto *color = new QPushButton("Цвет",paint); auto *erase = new QPushButton("Очистить",paint);
    tools->addWidget(tool); tools->addWidget(color); tools->addWidget(erase); tools->addStretch();
    auto *canvas = new ShoppingCanvas(paint); pl->addLayout(tools); pl->addWidget(canvas,1);
    connect(tool,qOverload<int>(&QComboBox::currentIndexChanged),canvas,&ShoppingCanvas::setTool);
    connect(erase,&QPushButton::clicked,canvas,&ShoppingCanvas::clear);
    connect(color,&QPushButton::clicked,paint,[canvas,paint] {
        const QColor c=QColorDialog::getColor(Qt::blue,paint); if(c.isValid()) canvas->setColor(c);
    });
    tabs->addTab(paint,"ЛР6 · QPainter");

    // ЛР7 — числовой фильтр и горячие клавиши уровня приложения.
    auto *events = new QWidget(tabs); auto *el = new QVBoxLayout(events);
    auto *number = new QLineEdit(events); number->setPlaceholderText("Только цифры");
    number->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]*"), number));
    auto *eventStatus = new QLabel("Ctrl+S — сохранить, Ctrl+N — очистить, Ctrl+F — найти",events);
    el->addWidget(number); el->addWidget(eventStatus);
    auto *numeric = new NumericInputFilter(events); number->installEventFilter(numeric);
    auto *hotkeys = new GlobalHotkeyFilter(events); qApp->installEventFilter(hotkeys);
    connect(hotkeys,&GlobalHotkeyFilter::saveRequested,events,[=]{eventStatus->setText("Сохранено: "+number->text());});
    connect(hotkeys,&GlobalHotkeyFilter::newRequested,events,[=]{number->clear();eventStatus->setText("Новое поле");});
    connect(hotkeys,&GlobalHotkeyFilter::findRequested,events,[=]{eventStatus->setText("Поиск: "+number->text());});
    tabs->addTab(events,"ЛР7 · eventFilter");

    // ЛР8 — спиннер, opacity и группы анимаций.
    auto *animation = new QWidget(tabs); auto *al = new QVBoxLayout(animation);
    auto *scene = new QWidget(animation); scene->setMinimumHeight(150);
    scene->setStyleSheet("background:#f1f3f5;border:1px solid #d5d9dd;");
    al->addWidget(scene);
    auto *spinner = new ShoppingSpinner(scene); spinner->move(230,38); spinner->hide();
    auto *animButtons = new QHBoxLayout;
    auto *spin = new QPushButton("Старт / стоп",animation);
    auto *fade = new QPushButton("Плавное появление",animation);
    auto *group = new QPushButton("Группа анимаций",animation);
    auto *spinColor = new QPushButton("Цвет спиннера",animation);
    auto *notify = new QPushButton("Уведомление",animation);
    auto *dialog = new QPushButton("Диалог",animation);
    auto *box = new QLabel("Анимируемый блок",scene);
    box->setAlignment(Qt::AlignCenter); box->setGeometry(10,10,120,50);
    box->setStyleSheet("background:#e67e22;border-radius:6px;color:white;");
    animButtons->addWidget(spin); animButtons->addWidget(fade); animButtons->addWidget(group);
    animButtons->addWidget(spinColor); animButtons->addWidget(notify); animButtons->addWidget(dialog);
    al->addLayout(animButtons);
    connect(spin,&QPushButton::clicked,animation,[spinner] {
        if(spinner->isVisible()) { spinner->stop(); spinner->hide(); }
        else spinner->start();
    });
    connect(fade,&QPushButton::clicked,animation,[box] {
        auto *fx=new QGraphicsOpacityEffect(box); box->setGraphicsEffect(fx);
        auto *a=new QPropertyAnimation(fx,"opacity",box);
        a->setDuration(450); a->setStartValue(0.15); a->setEndValue(1.0);
        a->setEasingCurve(QEasingCurve::OutQuad); a->start(QAbstractAnimation::DeleteWhenStopped);
    });
    connect(spinColor,&QPushButton::clicked,animation,[spinner] {
        static bool alternate=false; alternate=!alternate;
        auto *a=new QPropertyAnimation(spinner,"spinColor",spinner);
        a->setDuration(700); a->setStartValue(spinner->spinColor());
        a->setEndValue(alternate ? QColor("#e74c3c") : QColor("#2878c8"));
        a->setEasingCurve(QEasingCurve::InOutQuad); a->start(QAbstractAnimation::DeleteWhenStopped);
    });
    connect(notify,&QPushButton::clicked,animation,[animation] {
        auto *note=new QLabel("Список покупок обновлён",animation);
        note->setStyleSheet("background:#34495e;color:white;padding:8px;border-radius:6px;");
        note->adjustSize();
        const QRect target(animation->width()-note->width()-12,12,note->width(),note->height());
        const QRect outside(animation->width(),12,note->width(),note->height());
        note->setGeometry(outside); auto *fx=new QGraphicsOpacityEffect(note);
        note->setGraphicsEffect(fx); note->show(); note->raise();
        auto *seq=new QSequentialAnimationGroup(note);
        auto *slide=new QPropertyAnimation(note,"geometry"); slide->setDuration(350);
        slide->setStartValue(outside); slide->setEndValue(target); slide->setEasingCurve(QEasingCurve::OutCubic);
        auto *fadeNote=new QPropertyAnimation(fx,"opacity"); fadeNote->setDuration(300);
        fadeNote->setStartValue(1.0); fadeNote->setEndValue(0.0);
        seq->addAnimation(slide); seq->addPause(1200); seq->addAnimation(fadeNote);
        QObject::connect(seq,&QSequentialAnimationGroup::finished,note,&QWidget::deleteLater);
        seq->start(QAbstractAnimation::DeleteWhenStopped);
    });
    connect(dialog,&QPushButton::clicked,animation,[animation] {
        auto *window=new QDialog(animation); window->setAttribute(Qt::WA_DeleteOnClose);
        window->setWindowTitle("Плавное появление");
        auto *layout=new QVBoxLayout(window);
        layout->addWidget(new QLabel("Диалог с анимированной прозрачностью",window));
        auto *close=new QPushButton("Закрыть",window); layout->addWidget(close);
        window->setWindowOpacity(0.0); window->show();
        auto *in=new QPropertyAnimation(window,"windowOpacity",window);
        in->setDuration(350); in->setStartValue(0.0); in->setEndValue(1.0);
        in->setEasingCurve(QEasingCurve::InOutQuad); in->start(QAbstractAnimation::DeleteWhenStopped);
        QObject::connect(close,&QPushButton::clicked,window,[window] {
            auto *out=new QPropertyAnimation(window,"windowOpacity",window);
            out->setDuration(300); out->setStartValue(window->windowOpacity()); out->setEndValue(0.0);
            QObject::connect(out,&QPropertyAnimation::finished,window,&QDialog::close);
            out->start(QAbstractAnimation::DeleteWhenStopped);
        });
    });
    connect(group,&QPushButton::clicked,animation,[box] {
        auto *seq=new QSequentialAnimationGroup(box);
        auto *par=new QParallelAnimationGroup(seq);
        auto *pos=new QPropertyAnimation(box,"pos"); pos->setDuration(500);
        pos->setStartValue(box->pos()); pos->setEndValue(box->pos()+QPoint(160,0));
        auto *size=new QPropertyAnimation(box,"size"); size->setDuration(500);
        size->setStartValue(box->size()); size->setEndValue(QSize(180,70));
        par->addAnimation(pos); par->addAnimation(size); seq->addAnimation(par);
        seq->addPause(250);
        auto *back=new QPropertyAnimation(box,"pos"); back->setDuration(500);
        back->setStartValue(box->pos()+QPoint(160,0)); back->setEndValue(box->pos());
        seq->addAnimation(back); seq->start(QAbstractAnimation::DeleteWhenStopped);
    });
    tabs->addTab(animation,"ЛР8 · Анимация");
}

#include "labfeatures.moc"
