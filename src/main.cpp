#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("PasswordZ"));
    QApplication::setApplicationName(QStringLiteral("PasswordZ"));
    QApplication::setApplicationVersion(QStringLiteral(PASSWORDZ_VERSION));

    MainWindow window;
    window.show();
    return app.exec();
}
