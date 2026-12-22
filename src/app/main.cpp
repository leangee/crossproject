#include "../ui/mainwindow.h"
#include "../services/logger.h"

#include <QApplication>
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("QtLabs");
    QCoreApplication::setApplicationName("ShoppingList");
    AppLogger::install();
    qInfo() << "Приложение запущено";

    MainWindow window;
    window.show();

    return app.exec();
}
