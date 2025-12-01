#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Журнал успеваемости"));
    QApplication::setOrganizationName(QStringLiteral("KP"));

    MainWindow w;
    w.show();
    return app.exec();
}
