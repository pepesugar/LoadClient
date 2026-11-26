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
#include <QKeyEvent>

#include "dbconnector.h"

// Прокси-модель справочников: применяет независимые фильтры столбцов и числовую сортировку.
class DictionaryFilterProxy : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

    void setColumnFilter(int column, const QString &text)
    {
        m_columnFilters[column] = text;
        beginFilterChange();
        endFilterChange();
    }

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override
    {
        for (auto it = m_columnFilters.begin(); it != m_columnFilters.end(); ++it) {
            int col = it.key();
            QString filterText = it.value();
            if (filterText.isEmpty()) continue;

            QModelIndex idx = sourceModel()->index(sourceRow, col, sourceParent);
            QString data = sourceModel()->data(idx).toString();

            QRegularExpression rx(filterText, QRegularExpression::CaseInsensitiveOption);
            if (rx.isValid()) {
                if (!data.contains(rx)) {
                    return false;
                }
            } else {
                if (!data.contains(filterText, Qt::CaseInsensitive)) {
                    return false;
                }
            }
        }
        return true;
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

private:
    QMap<int, QString> m_columnFilters;
};

// Общая основа окон-справочников: таблица, фильтры, CRUD-действия, контекстное меню и экспорт.
class BaseDictionary : public QMdiSubWindow
{
    Q_OBJECT

protected:
    DbConnector* conn;
    QWidget* container;
    QVBoxLayout* mainLayout;
    QHBoxLayout* filterLayout;
    QTableView* table;
    QStandardItemModel model;
    
    QWidget* sidePanelButtons;
    QHBoxLayout* commandLayout;
    QLineEdit* filterInput;
    QList<QLineEdit*> filterInputs;
    QPushButton* clearFiltersButton;
    QPushButton* editSideButton;
    QPushButton* deleteSideButton;
    QPushButton* refreshSideButton;
    DictionaryFilterProxy* proxyModel;

    virtual void get() = 0;  // Вызывается для получения данных из БД
    virtual void addData() = 0; // Для добавления новых данных
    virtual void removeData(); // Для удаления строки данных
    virtual bool deleteRecord(const QVariant& id) = 0; // Для удаления по ID (без get())
    virtual void editData() = 0; // Для редактирования строки данных
    virtual void prepareTable();
    void exportToCSV(); // Добавлен метод экспорта
    void removeSelectedData(QString confirmMessage = ""); // Удаление нескольких выделенных строк
    QModelIndex currentSourceIndex() const;
    void updateCommandState();
    void clearFilters();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

protected slots:
    void showContextMenu(const QPoint &pos);

public:
    BaseDictionary(QString windowName);
    QWidget* getSidePanelButtons() { return sidePanelButtons; }
};

#endif // BASEDICTIONARY_H
