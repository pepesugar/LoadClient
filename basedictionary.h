#ifndef BASEDICTIONARY_H
#define BASEDICTIONARY_H

#include <QMdiSubWindow>
#include <QObject>
#include <QWidget>
#include <QBoxLayout>
#include <QStandardItemModel>
#include <QTableView>
#include <QHeaderView>

#include "sqliteconnector.h"

class BaseDictionary : public QMdiSubWindow
{
    Q_OBJECT

protected:
    SQLiteConnector* conn;
    QWidget* container;
    QVBoxLayout* mainLayout;
    QTableView* table;
    QStandardItemModel model;

    virtual void get() = 0;  // Вызывается для получения данных из БД
    virtual void push() = 0; // Вызывается для загрузки данных в БД
    virtual void addData() = 0; // Для добавления новых данных
    virtual void removeData() = 0; // Для удаления строки данных
    virtual void editData() = 0; // Для редактирования строки данных
    virtual void prepareTable();

public:
    BaseDictionary(QString windowName);
};

#endif // BASEDICTIONARY_H
