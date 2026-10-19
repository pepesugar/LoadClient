#include "loaddistributor.h"
#include "newloadform.h"
#include "newstreamform.h"
#include "universalentityform.h"
#include <QHeaderView>
#include <QDialog>
#include <QMessageBox>
#include <QMenu>

LoadDistributor::LoadDistributor(QString windowName, QWidget *parent) : QMdiSubWindow(parent)
{
    conn = DbConnector::instance();
    setWindowTitle(windowName);

    container = new QWidget(this);
    mainLayout = new QVBoxLayout(container);
    table = new QTableView(container);
    m_customModel = new LoadDistributorModel(this);
    proxyModel = new LoadFilterProxy(this);
    proxyModel->setSourceModel(m_customModel);
    table->setModel(proxyModel);

    sidePanelButtons = new QWidget(this);
    auto *addButton = new QPushButton("Добавить запись", container);
    auto *addStreamButton = new QPushButton("Добавить поток", container);
    editSideButton = new QPushButton("Редактировать", container);
    deleteSideButton = new QPushButton("Удалить", container);
    splitStreamButton = new QPushButton("Размножить", container);
    mergeStreamButton = new QPushButton("Слить", container);
    auto *refreshButton = new QPushButton("Обновить", container);

    editSideButton->setEnabled(false);
    deleteSideButton->setEnabled(false);
    splitStreamButton->setEnabled(false);
    mergeStreamButton->setEnabled(false);

    commandLayout = new QHBoxLayout();
    commandLayout->addWidget(addButton);
    commandLayout->addWidget(addStreamButton);
    commandLayout->addWidget(editSideButton);
    commandLayout->addWidget(deleteSideButton);
    commandLayout->addWidget(splitStreamButton);
    commandLayout->addWidget(mergeStreamButton);
    commandLayout->addWidget(refreshButton);
    commandLayout->addStretch();
    mainLayout->addLayout(commandLayout);

    filterLayout = new QHBoxLayout();
    mainLayout->addLayout(filterLayout);
    mainLayout->addWidget(table);

    connect(addButton, &QPushButton::clicked, this, &LoadDistributor::addData);
    connect(addStreamButton, &QPushButton::clicked, this, [this]() {
        NewStreamForm form(this);
        if (form.exec() == QDialog::Accepted) get();
    });
    connect(editSideButton, &QPushButton::clicked, this, &LoadDistributor::editData);
    connect(deleteSideButton, &QPushButton::clicked, this, &LoadDistributor::deleteData);
    connect(splitStreamButton, &QPushButton::clicked, this, &LoadDistributor::splitStream);
    connect(mergeStreamButton, &QPushButton::clicked, this, &LoadDistributor::mergeStream);
    connect(refreshButton, &QPushButton::clicked, this, &LoadDistributor::get);
    connect(table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &LoadDistributor::updateCommandState);

    prepareTable();
    setWidget(container);
    get();
}

void LoadDistributor::prepareTable()
{
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setTabKeyNavigation(false);
    table->installEventFilter(this);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->hide();

    for (int column = 0; column < m_customModel->columnCount(); ++column) {
        auto *input = new QLineEdit(container);
        input->setPlaceholderText(m_customModel->headerData(column, Qt::Horizontal).toString());
        input->setToolTip("Фильтр для: " + input->placeholderText());
        input->setClearButtonEnabled(true);
        filterInputs.append(input);
        connect(input, &QLineEdit::textChanged, this, [this, column](const QString &text) {
            proxyModel->setColumnFilter(column, text);
            bool active = false;
            for (const auto *filter : std::as_const(filterInputs)) {
                active = active || !filter->text().isEmpty();
            }
            clearFiltersButton->setEnabled(active);
        });
        filterLayout->addWidget(input);
    }

    clearFiltersButton = new QPushButton("Очистить фильтры", container);
    clearFiltersButton->setEnabled(false);
    connect(clearFiltersButton, &QPushButton::clicked, this, &LoadDistributor::clearFilters);
    filterLayout->addWidget(clearFiltersButton);

    connect(table, &QTableView::doubleClicked, this, [this](const QModelIndex &index) {
        if (index.isValid()) {
            table->setCurrentIndex(index);
            editData();
        }
    });
    table->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table, &QTableView::customContextMenuRequested, this, [this](const QPoint &pos) {
        const QModelIndex index = table->indexAt(pos);
        if (!index.isValid()) return;
        if (!table->selectionModel()->isSelected(index)) {
            table->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        }
        table->setCurrentIndex(index);
        QMenu menu(this);
        auto *edit = menu.addAction("Редактировать");
        auto *remove = menu.addAction("Удалить");
        menu.addSeparator();
        auto *split = menu.addAction("Размножить по группам");
        auto *merge = menu.addAction("Слить в поток");
        edit->setEnabled(table->selectionModel()->selectedRows().size() == 1);
        remove->setEnabled(table->selectionModel()->hasSelection());
        // Состояние выделения уже обновило доступность кнопок — переиспользуем её в меню.
        split->setEnabled(splitStreamButton->isEnabled());
        merge->setEnabled(mergeStreamButton->isEnabled());
        connect(edit, &QAction::triggered, this, &LoadDistributor::editData);
        connect(remove, &QAction::triggered, this, &LoadDistributor::deleteData);
        connect(split, &QAction::triggered, this, &LoadDistributor::splitStream);
        connect(merge, &QAction::triggered, this, &LoadDistributor::mergeStream);
        menu.exec(table->viewport()->mapToGlobal(pos));
    });
}

void LoadDistributor::get()
{
    m_customModel->refresh();
    updateCommandState();
}

void LoadDistributor::addData()
{
    NewLoadForm form(this);
    if (form.exec() == QDialog::Accepted) get();
}

void LoadDistributor::updateCommandState()
{
    const QList<QModelIndex> selected = table->selectionModel()->selectedRows();
    editSideButton->setEnabled(selected.size() == 1);
    deleteSideButton->setEnabled(!selected.isEmpty());

    // «Размножить» доступна для одной выделенной слитой строки потока минимум
    // с двумя группами; «Слить» — когда выделены подлекции одного потока.
    bool canSplit = selected.size() == 1;
    bool canMerge = !selected.isEmpty();
    int streamId = 0;
    for (const QModelIndex &proxyIndex : selected) {
        const QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
        if (!sourceIndex.isValid()) {
            canSplit = false;
            canMerge = false;
            break;
        }
        const LoadRow &row = m_customModel->dataList().at(sourceIndex.row());
        if (row.streamId <= 0) {
            canSplit = false;
            canMerge = false;
            break;
        }
        if (canSplit && (row.isExpanded || row.streamGroupCount < 2)) canSplit = false;
        if (!row.isExpanded) canMerge = false;
        if (streamId == 0) streamId = row.streamId;
        else if (streamId != row.streamId) canMerge = false;
    }
    splitStreamButton->setEnabled(canSplit);
    mergeStreamButton->setEnabled(canMerge);
}

void LoadDistributor::clearFilters()
{
    for (auto *filter : std::as_const(filterInputs)) filter->clear();
}

// Размножаем слитую строку лекции потока на отдельные строки-подлекции по группам.
void LoadDistributor::splitStream()
{
    const QModelIndex index = proxyModel->mapToSource(table->currentIndex());
    if (!index.isValid()) return;
    const LoadRow row = m_customModel->dataList().at(index.row());
    if (row.streamId <= 0 || row.isExpanded || row.streamGroupCount < 2) return;

    if (!conn->setStreamExpanded(row.streamId, true)) {
        QMessageBox::warning(this, "Поток", "Не удалось размножить лекцию на группы потока.");
        return;
    }
    get();
}

// Сливаем подлекции потока обратно в одну строку по любой выделенной подлекции.
void LoadDistributor::mergeStream()
{
    const QModelIndex index = proxyModel->mapToSource(table->currentIndex());
    if (!index.isValid()) return;
    const LoadRow row = m_customModel->dataList().at(index.row());
    if (row.streamId <= 0 || !row.isExpanded) return;

    if (!conn->setStreamExpanded(row.streamId, false)) {
        QMessageBox::warning(this, "Поток", "Не удалось слить подлекции обратно в поток.");
        return;
    }
    get();
}

bool LoadDistributor::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == table && event->type() == QEvent::KeyPress) {
        auto *key = static_cast<QKeyEvent *>(event);
        const bool selected = table->selectionModel()->hasSelection();
        if ((key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter || key->key() == Qt::Key_F2) &&
            selected && table->selectionModel()->selectedRows().size() == 1) {
            editData();
            return true;
        }
        if (key->key() == Qt::Key_Delete && selected) {
            deleteData();
            return true;
        }
        if (key->key() == Qt::Key_F && key->modifiers().testFlag(Qt::ControlModifier) &&
            !filterInputs.isEmpty()) {
            filterInputs.first()->setFocus();
            filterInputs.first()->selectAll();
            return true;
        }
    }
    return QMdiSubWindow::eventFilter(watched, event);
}

void LoadDistributor::editData()
{
    const QModelIndex proxyIndex = table->currentIndex();
    const QModelIndex index = proxyModel->mapToSource(proxyIndex);
    if (!index.isValid()) return;

    const LoadRow row = m_customModel->dataList().at(index.row());
    auto lecturers = conn->execute(
        "SELECT l.lecturer_id, u.surname || ' ' || u.name || ' ' || IFNULL(u.third_name, '') as fio "
        "FROM LECTURER l JOIN USER u ON l.user_id = u.user_id ORDER BY fio;");
    QStringList lecturerNames{"—"};
    QList<QVariant> lecturerIds{0};
    for (const auto &lecturer : lecturers) {
        lecturerNames << lecturer["fio"].toString();
        lecturerIds << lecturer["lecturer_id"];
    }

    if (row.streamId > 0) {
        UniversalEntityForm form(
            {{"Преподаватель:", FieldType::List, lecturerNames, lecturerIds, row.lecturerId}},
            "Редактирование потока", this);
        if (form.exec() == QDialog::Accepted) {
            conn->executeSafe("UPDATE LOAD_STREAM SET lecturer_id = ? WHERE stream_id = ?;",
                              {form.getValues().value(0), row.streamId});
            get();
        }
        return;
    }

    auto disciplines = conn->execute(
        "SELECT discipline_id, discipline_name FROM DISCIPLINE ORDER BY discipline_name;");
    QStringList disciplineNames;
    QList<QVariant> disciplineIds;
    for (const auto &item : disciplines) {
        disciplineNames << item["discipline_name"].toString();
        disciplineIds << item["discipline_id"];
    }
    auto groups = conn->execute("SELECT group_id, name FROM \"GROUP\" ORDER BY name;");
    QStringList groupNames;
    QList<QVariant> groupIds;
    for (const auto &item : groups) {
        groupNames << item["name"].toString();
        groupIds << item["group_id"];
    }

    QList<FieldInfo> fields = {
        {"Занятие:", FieldType::List, disciplineNames, disciplineIds, row.disciplineId},
        {"Группа:", FieldType::List, groupNames, groupIds, row.groupId},
        {"Преподаватель:", FieldType::List, lecturerNames, lecturerIds, row.lecturerId},
        {"Лекции:", FieldType::Double, {}, {}, row.lectures},
        {"Семинары:", FieldType::Double, {}, {}, row.seminars},
        {"Лабораторные:", FieldType::Double, {}, {}, row.labs},
        {"Зачет:", FieldType::Double, {}, {}, row.tests},
        {"Консультации:", FieldType::Double, {}, {}, row.consult},
        {"Экзамен:", FieldType::Double, {}, {}, row.exam}
    };

    UniversalEntityForm form(fields, "Редактирование нагрузки", this);
    if (form.exec() != QDialog::Accepted) return;

    const QList<QVariant> values = form.getValues();
    const int disciplineId = values.value(0).toInt();
    const int groupId = values.value(1).toInt();
    const int lecturerId = values.value(2).toInt();
    const int hoursId = conn->getOrCreateHours(
        values.value(3).toDouble(), values.value(4).toDouble(), values.value(5).toDouble(),
        values.value(6).toDouble(), values.value(7).toDouble(), values.value(8).toDouble());

    if (!conn->executeSafe("BEGIN TRANSACTION;")) return;
    bool success = conn->executeSafe(
        "DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ?;",
        {row.disciplineId, row.groupId});
    if (success && lecturerId > 0) {
        success = conn->executeSafe(
            "INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id) VALUES (?, ?, ?, ?);",
            {lecturerId, groupId, disciplineId, hoursId});
    }
    if (success) conn->execute("COMMIT;");
    else conn->execute("ROLLBACK;");
    get();
}

void LoadDistributor::deleteData()
{
    auto selectedRows = table->selectionModel()->selectedRows();
    if (selectedRows.isEmpty()) return;

    const auto reply = QMessageBox::question(
        this, "Подтверждение",
        QString("Удалить выбранные записи нагрузки (%1)?").arg(selectedRows.size()),
        QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) return;

    QList<QPair<int, int>> recordsToDelete;
    QList<int> streamsToDelete;
    for (const auto &proxyIndex : selectedRows) {
        const QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
        if (!sourceIndex.isValid()) continue;
        const LoadRow &row = m_customModel->dataList().at(sourceIndex.row());
        if (row.streamId > 0) {
            if (!streamsToDelete.contains(row.streamId)) streamsToDelete.append(row.streamId);
        } else {
            recordsToDelete.append({row.disciplineId, row.groupId});
        }
    }

    conn->execute("BEGIN TRANSACTION;");
    bool success = true;
    for (int streamId : streamsToDelete) {
        success = success && conn->executeSafe("DELETE FROM LOAD_STREAM WHERE stream_id = ?;", {streamId});
    }
    for (const auto &pair : recordsToDelete) {
        success = success && conn->executeSafe(
            "DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ?;", {pair.first, pair.second});
    }
    if (success) conn->execute("COMMIT;");
    else conn->execute("ROLLBACK;");
    get();
}
