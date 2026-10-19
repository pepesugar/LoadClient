#ifndef LOADDISTRIBUTOR_H
#define LOADDISTRIBUTOR_H

#include <QMdiSubWindow>
#include <QObject>
#include <QWidget>
#include <QVBoxLayout>
#include <QTableView>
#include <QPushButton>
#include <QLineEdit>
#include <QSortFilterProxyModel>
#include <QKeyEvent>
#include <QMap>
#include "loaddistributormodel.h"
#include "dbconnector.h"

class LoadFilterProxy : public QSortFilterProxyModel
{
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

    void setColumnFilter(int column, const QString &text)
    {
        m_filters[column] = text;
        beginFilterChange();
        endFilterChange();
    }

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override
    {
        for (auto it = m_filters.cbegin(); it != m_filters.cend(); ++it) {
            if (it.value().isEmpty()) continue;
            const QModelIndex index = sourceModel()->index(sourceRow, it.key(), sourceParent);
            if (!sourceModel()->data(index).toString().contains(it.value(), Qt::CaseInsensitive)) {
                return false;
            }
        }
        return true;
    }

private:
    QMap<int, QString> m_filters;
};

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
    DbConnector* conn;
    QWidget* container;
    QVBoxLayout* mainLayout;
    QTableView* table;
    LoadDistributorModel *m_customModel;
    LoadFilterProxy *proxyModel;
    
    QWidget* sidePanelButtons;
    QHBoxLayout* commandLayout;
    QHBoxLayout* filterLayout;
    QList<QLineEdit*> filterInputs;
    QPushButton* clearFiltersButton;
    QPushButton* editSideButton;
    QPushButton* deleteSideButton;
    QPushButton* splitStreamButton;
    QPushButton* mergeStreamButton;

    void prepareTable();
    void updateCommandState();
    void clearFilters();
    void splitStream();
    void mergeStream();
    bool eventFilter(QObject *watched, QEvent *event) override;
};

#endif // LOADDISTRIBUTOR_H
