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
        if (m_filters.isEmpty()) return true;

        // У объединённых строк проверяем агрегатор и его исходные строки вместе:
        // агрегатор виден, если подошёл он сам или любая его строка,
        // а строки объединения показываются только вместе с агрегатором.
        const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);
        const int bundleId = idx.data(LoadDistributorModel::BundleIdRole).toInt();
        if (bundleId == 0)
            return matchesAllFilters(sourceRow, sourceParent);

        const int summaryRow = findSummaryRow(bundleId, sourceParent);
        if (summaryRow < 0)
            return matchesAllFilters(sourceRow, sourceParent);

        return matchesAllFilters(summaryRow, sourceParent) || bundleHasMatchingItem(bundleId, sourceParent);
    }

private:
    // Проверка строки по всем активным поколоночным фильтрам.
    bool matchesAllFilters(int sourceRow, const QModelIndex &sourceParent) const
    {
        for (auto it = m_filters.cbegin(); it != m_filters.cend(); ++it) {
            if (it.value().isEmpty()) continue;
            const QModelIndex index = sourceModel()->index(sourceRow, it.key(), sourceParent);
            QString text = sourceModel()->data(index).toString();
            // Снимаем маркер раскрытия объединения, чтобы фильтр по дисциплине работал как обычно.
            if (text.startsWith("▸ ") || text.startsWith("▾ "))
                text = text.mid(2);
            if (!text.contains(it.value(), Qt::CaseInsensitive)) {
                return false;
            }
        }
        return true;
    }

    // Поиск строки-агрегатора объединения в исходной модели.
    int findSummaryRow(int bundleId, const QModelIndex &sourceParent) const
    {
        const int rowCount = sourceModel()->rowCount();
        for (int row = 0; row < rowCount; ++row) {
            const QModelIndex idx = sourceModel()->index(row, 0, sourceParent);
            if (idx.data(LoadDistributorModel::BundleIdRole).toInt() == bundleId
                && idx.data(LoadDistributorModel::BundleSummaryRole).toBool()) {
                return row;
            }
        }
        return -1;
    }

    // Есть ли среди исходных строк объединения та, что подходит под фильтры.
    bool bundleHasMatchingItem(int bundleId, const QModelIndex &sourceParent) const
    {
        const int rowCount = sourceModel()->rowCount();
        for (int row = 0; row < rowCount; ++row) {
            const QModelIndex idx = sourceModel()->index(row, 0, sourceParent);
            if (idx.data(LoadDistributorModel::BundleIdRole).toInt() == bundleId
                && !idx.data(LoadDistributorModel::BundleSummaryRole).toBool()
                && matchesAllFilters(row, sourceParent)) {
                return true;
            }
        }
        return false;
    }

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
    // Объединяет выделенные обычные строки в одну («Слить»).
    void mergeStream();
    // Отменяет объединение («Разъединить»), возвращая исходные строки.
    void unmergeStream();
    // Размножает выделенную строку («Размножить»): выбранные часы уходят в дубликат.
    void splitRow();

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
    QPushButton* unmergeStreamButton;

    void prepareTable();
    void updateCommandState();
    void clearFilters();
    // Клик по маркеру в первой колонке: треугольник объединения раскрывает/сворачивает его,
    // значок неполноты переводит между исходной строкой и её дубликатами.
    void handleMarkerClick(const QModelIndex &proxyIndex, const QPoint &clickPos);
    // Выделяет в таблице парную строку разделённой пары и прокручивает к ней.
    void navigateSplitPair(const LoadRow &row);
    // Строки исходной модели, соответствующие текущему выделению таблицы.
    QList<LoadRow> selectedSourceRows() const;
    // Доступность операций по выделению: не менее двух обычных строк
    // с одинаковыми курсом и семестром / строки одного объединения.
    bool canMergeRows(const QList<LoadRow> &selected) const;
    bool canUnmergeRows(const QList<LoadRow> &selected) const;
    // Доступность «Размножить»: ровно одна строка вне объединения, у которой есть часы.
    bool canSplitRow(const QList<LoadRow> &selected) const;
    // Строка участвует в разделённой паре «исходная строка + её дубликаты».
    static bool isSplitPairRow(const LoadRow &row);
    bool eventFilter(QObject *watched, QEvent *event) override;
};

#endif // LOADDISTRIBUTOR_H
