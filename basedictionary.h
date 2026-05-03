#ifndef BASEDICTIONARY_H
#define BASEDICTIONARY_H

#include <QMdiSubWindow>
#include <QObject>
#include <QWidget>
#include <QBoxLayout>
#include <QStandardItemModel>
#include <QTableView>
#include <QHeaderView>
#include <QMenu>
#include <QAction>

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
    virtual void addData() = 0; // Для добавления новых данных
    virtual void removeData() = 0; // Для удаления строки данных
    virtual void editData() = 0; // Для редактирования строки данных
    virtual void prepareTable();

protected slots:
    void showContextMenu(const QPoint &pos);

public:
    BaseDictionary(QString windowName);
};

#endif // BASEDICTIONARY_H
