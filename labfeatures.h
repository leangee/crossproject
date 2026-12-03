#ifndef LABFEATURES_H
#define LABFEATURES_H

#include <QWidget>
#include <QColor>
#include <QVector>
#include <QPoint>

class QLineEdit;
class QLabel;
class QComboBox;
class QSlider;
class QTabWidget;
class QStringListModel;
class QListView;
class QPropertyAnimation;
class QGraphicsOpacityEffect;
class QPaintEvent;
class QMouseEvent;

class ShoppingDelegate;
class ShoppingCanvas;
class ShoppingSpinner;
class NumericInputFilter;
class GlobalHotkeyFilter;

class LabFeaturesWidget : public QWidget
{
    Q_OBJECT
public:
    explicit LabFeaturesWidget(QWidget *parent = nullptr);
};

#endif
