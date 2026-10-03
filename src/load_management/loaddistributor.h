#ifndef LOADDISTRIBUTOR_H
#define LOADDISTRIBUTOR_H

#include <QMdiSubWindow>
#include <QObject>
#include <QWidget>
#include <QVBoxLayout>
#include <QTableView>
#include <QPushButton>
#include "loaddistributormodel.h"
#include "sqliteconnector.h"

// Окно просмотра и редактирования распределения учебной нагрузки по группам и преподавателям.
class LoadDistributor : public QMdiSubWindow
{
    Q_OBJECT

public:
    explicit LoadDistributor(QString windowName, QWidget *parent = nullptr);
    QWidget* getSidePanelButtons() { return sidePanelButtons; }

private slots:
    void get();
    void addData();
    void editData();
    void deleteData();

private:
    SQLiteConnector* conn;
    QWidget* container;
    QVBoxLayout* mainLayout;
    QTableView* table;
    LoadDistributorModel *m_customModel;
    
    QWidget* sidePanelButtons;
    QPushButton* editSideButton;
    QPushButton* deleteSideButton;

    void prepareTable();
};

#endif // LOADDISTRIBUTOR_H
