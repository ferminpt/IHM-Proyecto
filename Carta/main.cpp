#include "mainwindow.h"
#include "navigation.h"
#include<QDir>
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    qDebug() << "Working directory:" << QDir::currentPath();
    //qDebug() << "DB path:" << Navigation::DEFAULT_DB_PATH();
    return a.exec();
}
