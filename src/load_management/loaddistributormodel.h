#ifndef LOADDISTRIBUTORMODEL_H
#define LOADDISTRIBUTORMODEL_H

#include <QAbstractTableModel>
#include <QVariant>
#include <QList>
#include "dbconnector.h"

struct LoadRow {
    int streamId = 0;
    bool isExpanded = false;      // Поток размножен на отдельные строки-подлекции по группам.
    int streamGroupCount = 0;     // Число групп в потоке (для доступности кнопки «Размножить»).
    int disciplineId;
    int groupId;
    int hoursId;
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
