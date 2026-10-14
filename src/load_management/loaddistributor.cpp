#include "loaddistributor.h"
#include "newloadform.h"
#include "newstreamform.h"
#include "teacherdelegate.h"
#include "universalentityform.h"
#include <QHeaderView>
#include <QDialog>
#include <QMessageBox>

// Создаём окно распределения нагрузки и подготавливаем его модель и таблицу.
LoadDistributor::LoadDistributor(QString windowName, QWidget *parent) : QMdiSubWindow(parent)
{
    conn = DbConnector::instance();
    setWindowTitle(windowName);
    
    container = new QWidget(this);
    mainLayout = new QVBoxLayout(container);
    
    table = new QTableView(container);
    mainLayout->addWidget(table);
    
    m_customModel = new LoadDistributorModel(this);
    table->setModel(m_customModel);
    table->setItemDelegateForColumn(11, new TeacherDelegate(this));
    
    sidePanelButtons = new QWidget();
    auto* sideLayout = new QVBoxLayout(sidePanelButtons);
    sideLayout->setAlignment(Qt::AlignTop);

    auto* addButton = new QPushButton("Добавить запись", sidePanelButtons);
    auto* addStreamButton = new QPushButton("Добавить поток", sidePanelButtons);
    editSideButton = new QPushButton("Изменить", sidePanelButtons);
    deleteSideButton = new QPushButton("Удалить", sidePanelButtons);

    editSideButton->setEnabled(false);
    deleteSideButton->setEnabled(false);

    connect(addButton, &QPushButton::clicked, this, &LoadDistributor::addData);
    connect(addStreamButton, &QPushButton::clicked, this, [this]() {
        NewStreamForm form(this);
        if (form.exec() == QDialog::Accepted) get();
    });
    connect(editSideButton, &QPushButton::clicked, this, &LoadDistributor::editData);
    connect(deleteSideButton, &QPushButton::clicked, this, &LoadDistributor::deleteData);

    sideLayout->addWidget(addButton);
    sideLayout->addWidget(addStreamButton);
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
    NewLoadForm form(this);
    if (form.exec() == QDialog::Accepted) {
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
            conn->executeSafe("DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ?;", {row.disciplineId, row.groupId});
            conn->executeSafe("INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id) VALUES (?, ?, ?, ?);",
                              {lId, row.groupId, row.disciplineId, row.hoursId});
        }
        get();
    }
}

void LoadDistributor::deleteData()
{
    auto selectedRows = table->selectionModel()->selectedRows();
    if (selectedRows.isEmpty()) {
        QModelIndex current = table->currentIndex();
        if (current.isValid()) {
            selectedRows.append(current);
        }
    }
    
    if (selectedRows.isEmpty()) return;

    auto reply = QMessageBox::question(this, "Подтверждение", 
                                       QString("Удалить выбранные записи нагрузки (%1)?").arg(selectedRows.size()),
                                       QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) return;

    QList<QPair<int, int>> recordsToDelete;
    QList<int> streamsToDelete;
    for (const auto& index : selectedRows) {
        if (index.isValid()) {
            int rowIdx = index.row();
            const LoadRow &row = m_customModel->dataList().at(rowIdx);
            if (row.streamId > 0) {
                if (!streamsToDelete.contains(row.streamId)) streamsToDelete.append(row.streamId);
            } else {
                recordsToDelete.append({row.disciplineId, row.groupId});
            }
        }
    }

    conn->execute("BEGIN TRANSACTION;");
    for (int streamId : streamsToDelete) {
        conn->executeSafe("DELETE FROM LOAD_STREAM WHERE stream_id = ?;", {streamId});
    }
    for (const auto& pair : recordsToDelete) {
        conn->executeSafe("DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ?;", {pair.first, pair.second});
    }
    conn->execute("COMMIT;");

    get();
}
