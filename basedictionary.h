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
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QLineEdit>

#include "sqliteconnector.h"

class DictionaryFilterProxy : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override
    {
        QRegularExpression regex = filterRegularExpression();
        if (!regex.isValid() || regex.pattern().isEmpty()) return true;

        for (int col = 0; col < sourceModel()->columnCount(sourceParent); ++col) {
            QModelIndex idx = sourceModel()->index(sourceRow, col, sourceParent);
            QString data = sourceModel()->data(idx).toString();
            if (data.contains(regex)) return true;
        }
        return false;
    }

    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override
    {
        QVariant vLeft = sourceModel()->data(left);
        QVariant vRight = sourceModel()->data(right);

        bool leftOk, rightOk;
        double dLeft = vLeft.toDouble(&leftOk);
        double dRight = vRight.toDouble(&rightOk);

        if (leftOk && rightOk)
            return dLeft < dRight;

        return QSortFilterProxyModel::lessThan(left, right);
    }
};

class BaseDictionary : public QMdiSubWindow
{
    Q_OBJECT

protected:
    SQLiteConnector* conn;
    QWidget* container;
    QVBoxLayout* mainLayout;
    QTableView* table;
    QStandardItemModel model;
    
    QWidget* sidePanelButtons;
    QLineEdit* filterInput;
    QPushButton* editSideButton;
    QPushButton* deleteSideButton;
    DictionaryFilterProxy* proxyModel;

    virtual void get() = 0;  // Вызывается для получения данных из БД
    virtual void addData() = 0; // Для добавления новых данных
    virtual void removeData(); // Для удаления строки данных
    virtual bool deleteRecord(const QVariant& id) = 0; // Для удаления по ID (без get())
    virtual void editData() = 0; // Для редактирования строки данных
    virtual     void prepareTable();
    void exportToCSV(); // Добавлен метод экспорта
    void removeSelectedData(QString confirmMessage = ""); // Удаление нескольких выделенных строк
    QModelIndex currentSourceIndex() const;

protected slots:
    void showContextMenu(const QPoint &pos);

public:
    BaseDictionary(QString windowName);
    QWidget* getSidePanelButtons() { return sidePanelButtons; }
};

#endif // BASEDICTIONARY_H
