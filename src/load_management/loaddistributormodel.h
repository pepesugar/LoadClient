#ifndef LOADDISTRIBUTORMODEL_H
#define LOADDISTRIBUTORMODEL_H

#include <QAbstractTableModel>
#include <QVariant>
#include <QList>
#include "dbconnector.h"

struct LoadRow {
    int disciplineId;
    int groupId;
    int hoursId;
    int learningPlanId;
    // Идентификатор объединения строк (0 — обычная строка вне объединения).
    int bundleId;
    // Признак строки-агрегатора объединённой строки (сводные часы по учебным планам).
    bool isBundleSummary;
    // Признак развёрнутого отображения объединённой строки (актуален для агрегатора).
    bool isBundleExpanded;
    // Идентификатор строки-дубликата (LOAD_PART.part_id); 0 — исходная строка пары «дисциплина × группа».
    int partId = 0;
    // Признак строки-дубликата, отделённой от исходной строки операцией «Размножить».
    bool isPart = false;
    // Признак разделённой исходной строки: у неё есть дубликаты, их часы вычтены из показываемых.
    bool hasParts = false;
    QString disciplineName;
    QString institute;
    int course;
    int semester;
    QString groupName;
    double lectures;
    double seminars;
    double labs;
    double tests;
    double consult;
    double exam;
    double total;
    int lecturerId;
    QString lecturerName;
};

// Табличная модель распределения нагрузки, связывающая отображаемые строки с записями SQLite.
class LoadDistributorModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    // Пользовательские роли для доступа к данным объединения из прокси и представления.
    static constexpr int BundleIdRole = Qt::UserRole + 1;
    static constexpr int BundleSummaryRole = Qt::UserRole + 2;
    static constexpr int BundleExpandedRole = Qt::UserRole + 3;

    explicit LoadDistributorModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    
    void refresh();
    const QList<LoadRow>& dataList() const { return m_data; }

private:
    QList<LoadRow> m_data;
    QStringList m_headers;
    DbConnector* m_db;
};

#endif // LOADDISTRIBUTORMODEL_H
