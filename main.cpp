#include <QApplication>

#include "mainwindow.h"

// Создаём Qt-приложение, показываем главное окно и передаём управление циклу событий.
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    MainWindow w;
    w.show();
    return app.exec();
}

// TODO: переформатировать БД, включив туда потоки + сделать в UI разделение и склейку строк по условиям
