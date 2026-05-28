#include "loaddistributor.h"
#include "teacherdelegate.h"
#include "universalentityform.h"
#include <QHeaderView>
#include <QDialog>

LoadDistributor::LoadDistributor(QString windowName, QWidget *parent) : QMdiSubWindow(parent)
{
    conn = SQLiteConnector::instance();
    setWindowTitle(windowName);
    
    container = new QWidget(this);
    mainLayout = new QVBoxLayout(container);
    
    table = new QTableView(container);
    mainLayout->addWidget(table);
    
    m_customModel = new LoadDistributorModel(this);
    table->setModel(m_customModel);
    table->setItemDelegateForColumn(9, new TeacherDelegate(this));
    
    sidePanelButtons = new QWidget();
    auto* sideLayout = new QVBoxLayout(sidePanelButtons);
    sideLayout->setAlignment(Qt::AlignTop);

    auto* addButton = new QPushButton("Добавить запись", sidePanelButtons);
    editSideButton = new QPushButton("Изменить", sidePanelButtons);
    deleteSideButton = new QPushButton("Удалить", sidePanelButtons);

    editSideButton->setEnabled(false);
    deleteSideButton->setEnabled(false);

    connect(addButton, &QPushButton::clicked, this, &LoadDistributor::addData);
    connect(editSideButton, &QPushButton::clicked, this, &LoadDistributor::editData);

    sideLayout->addWidget(addButton);
    sideLayout->addWidget(editSideButton);
    sideLayout->addWidget(deleteSideButton);

    connect(table->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this]() {
        bool selected = table->selectionModel()->hasSelection();
        editSideButton->setEnabled(selected);
        deleteSideButton->setEnabled(selected);
    });

    prepareTable();
    setWidget(container);
    get();
}

void LoadDistributor::prepareTable()
{
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setStretchLastSection(true);
    table->resizeColumnsToContents();
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
}

void LoadDistributor::get()
{
    m_customModel->refresh();
}

void LoadDistributor::addData()
{
    auto disciplines = conn->execute("SELECT discipline_id, discipline_name FROM DISCIPLINE;");
    auto groups = conn->execute("SELECT group_id, name FROM \"GROUP\";");
    auto lecturers = conn->execute("SELECT l.lecturer_id, u.surname || ' ' || u.name as fio "
                                   "FROM LECTURER l JOIN USER u ON l.user_id = u.user_id;");

    QStringList dNames, gNames, lNames;
    QList<QVariant> dIds, gIds, lIds;

    for (const auto &d : disciplines) { dNames << d["discipline_name"].toString(); dIds << d["discipline_id"]; }
    for (const auto &g : groups) { gNames << g["name"].toString(); gIds << g["group_id"]; }
    lNames << "—"; lIds << 0;
    for (const auto &l : lecturers) { lNames << l["fio"].toString(); lIds << l["lecturer_id"]; }

    QList<FieldInfo> fields = {
        {"Дисциплина:", FieldType::List, dNames, dIds},
        {"Группа:", FieldType::List, gNames, gIds},
        {"Преподаватель:", FieldType::List, lNames, lIds}
    };

    UniversalEntityForm form(fields, "Добавить распределение", this);
    if (form.exec() == QDialog::Accepted) {
        QList<QVariant> vals = form.getValues();
        int dId = vals[0].toInt();
        int gId = vals[1].toInt();
        int lId = vals[2].toInt();

        auto hRes = conn->execute("SELECT hours FROM DISCIPLINE WHERE discipline_id = " + QString::number(dId));
        if (hRes.isEmpty()) return;
        int hId = hRes[0]["hours"].toInt();

        if (lId == 0) {
            conn->executeSafe("DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ?;", {dId, gId});
        } else {
            conn->executeSafe("INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id) VALUES (?, ?, ?, ?) "
                              "ON CONFLICT(discipline_id, group_id) DO UPDATE SET lecturer_id = excluded.lecturer_id;",
                              {lId, gId, dId, hId});
        }
        get();
    }
}

void LoadDistributor::editData()
{
    QModelIndex index = table->currentIndex();
    if (!index.isValid()) return;

    int rowIdx = index.row();
    const LoadRow &row = m_customModel->dataList().at(rowIdx);

    auto lecturers = conn->execute("SELECT l.lecturer_id, u.surname || ' ' || u.name as fio "
                                   "FROM LECTURER l JOIN USER u ON l.user_id = u.user_id;");

    QStringList lNames;
    QList<QVariant> lIds;

    lNames << "—"; lIds << 0;
    int initialIdx = 0;
    for (int i = 0; i < lecturers.size(); ++i) {
        lNames << lecturers[i]["fio"].toString();
        lIds << lecturers[i]["lecturer_id"];
        if (lecturers[i]["lecturer_id"].toInt() == row.lecturerId) {
            initialIdx = i + 1;
        }
    }

    QList<FieldInfo> fields = {
        {"Преподаватель:", FieldType::List, lNames, lIds, initialIdx}
    };

    UniversalEntityForm form(fields, "Назначить преподавателя", this);
    if (form.exec() == QDialog::Accepted) {
        int lId = form.getValues()[0].toInt();
        
        if (lId == 0) {
            conn->executeSafe("DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ?;", {row.disciplineId, row.groupId});
        } else {
            conn->executeSafe("INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id) VALUES (?, ?, ?, ?) "
                              "ON CONFLICT(discipline_id, group_id) DO UPDATE SET lecturer_id = excluded.lecturer_id;",
                              {lId, row.groupId, row.disciplineId, row.hoursId});
        }
        get();
    }
}
