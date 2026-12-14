#include "loaddistributor.h"
#include "loadsplitform.h"
#include "newloadform.h"
#include "universalentityform.h"
#include <QHeaderView>
#include <QDialog>
#include <QMessageBox>
#include <QMenu>
#include <QMouseEvent>
#include <QSet>

#include <cmath>

namespace {

// Погрешность сравнения часов (как в LoadRowsBuilder и DbConnector).
constexpr double kHoursEps = 1e-6;

// Объединять можно только строки с одинаковыми часами: общая строка показывает часы каждой.
bool sameHours(const LoadRow &a, const LoadRow &b)
{
    const auto equal = [](double x, double y) { return std::abs(x - y) <= kHoursEps; };
    return equal(a.lectures, b.lectures) && equal(a.seminars, b.seminars) &&
           equal(a.labs, b.labs) && equal(a.tests, b.tests) &&
           equal(a.consult, b.consult) && equal(a.exam, b.exam);
}

} // namespace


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
    editSideButton = new QPushButton("Редактировать", container);
    deleteSideButton = new QPushButton("Удалить", container);
    // «Размножить» делит часы выделенной строки между ней и новым дубликатом.
    splitStreamButton = new QPushButton("Размножить", container);
    mergeStreamButton = new QPushButton("Слить", container);
    unmergeStreamButton = new QPushButton("Разъединить", container);
    auto *refreshButton = new QPushButton("Обновить", container);

    editSideButton->setEnabled(false);
    deleteSideButton->setEnabled(false);
    splitStreamButton->setEnabled(false);
    mergeStreamButton->setEnabled(false);
    unmergeStreamButton->setEnabled(false);

    commandLayout = new QHBoxLayout();
    commandLayout->addWidget(addButton);
    commandLayout->addWidget(editSideButton);
    commandLayout->addWidget(deleteSideButton);
    commandLayout->addWidget(splitStreamButton);
    commandLayout->addWidget(mergeStreamButton);
    commandLayout->addWidget(unmergeStreamButton);
    commandLayout->addWidget(refreshButton);
    commandLayout->addStretch();
    mainLayout->addLayout(commandLayout);

    filterLayout = new QHBoxLayout();
    mainLayout->addLayout(filterLayout);
    mainLayout->addWidget(table);

    connect(addButton, &QPushButton::clicked, this, &LoadDistributor::addData);
    connect(editSideButton, &QPushButton::clicked, this, &LoadDistributor::editData);
    connect(deleteSideButton, &QPushButton::clicked, this, &LoadDistributor::deleteData);
    connect(splitStreamButton, &QPushButton::clicked, this, &LoadDistributor::splitRow);
    connect(mergeStreamButton, &QPushButton::clicked, this, &LoadDistributor::mergeStream);
    connect(unmergeStreamButton, &QPushButton::clicked, this, &LoadDistributor::unmergeStream);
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
    table->viewport()->installEventFilter(this);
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
        const QList<LoadRow> selected = selectedSourceRows();
        QMenu menu(this);
        auto *edit = menu.addAction("Редактировать");
        auto *remove = menu.addAction("Удалить");
        menu.addSeparator();
        auto *split = menu.addAction("Размножить");
        auto *merge = menu.addAction("Слить");
        auto *unmerge = menu.addAction("Разъединить");
        edit->setEnabled(selected.size() == 1);
        remove->setEnabled(table->selectionModel()->hasSelection());
        split->setEnabled(canSplitRow(selected));
        merge->setEnabled(canMergeRows(selected));
        unmerge->setEnabled(canUnmergeRows(selected));
        connect(edit, &QAction::triggered, this, &LoadDistributor::editData);
        connect(remove, &QAction::triggered, this, &LoadDistributor::deleteData);
        connect(split, &QAction::triggered, this, &LoadDistributor::splitRow);
        connect(merge, &QAction::triggered, this, &LoadDistributor::mergeStream);
        connect(unmerge, &QAction::triggered, this, &LoadDistributor::unmergeStream);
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
    const QList<LoadRow> selected = selectedSourceRows();
    editSideButton->setEnabled(selected.size() == 1);
    // Удаление недоступно, если среди выделенных есть строка-агрегатор объединения (см. TODO.md).
    bool hasSummary = false;
    for (const auto &row : selected) hasSummary = hasSummary || row.isBundleSummary;
    deleteSideButton->setEnabled(!selected.isEmpty() && !hasSummary);
    splitStreamButton->setEnabled(canSplitRow(selected));
    mergeStreamButton->setEnabled(canMergeRows(selected));
    unmergeStreamButton->setEnabled(canUnmergeRows(selected));
}

QList<LoadRow> LoadDistributor::selectedSourceRows() const
{
    QList<LoadRow> rows;
    const auto data = m_customModel->dataList();
    for (const auto &proxyIndex : table->selectionModel()->selectedRows()) {
        const QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
        if (sourceIndex.isValid() && sourceIndex.row() < data.size())
            rows.append(data.at(sourceIndex.row()));
    }
    return rows;
}

bool LoadDistributor::canMergeRows(const QList<LoadRow> &selected) const
{
    // Объединение выделенных строк: не менее двух разных строк (пара «дисциплина × группа»
    // или её конкретный дубликат) с одинаковыми курсом и семестром.
    QList<BundleItemRef> items;
    for (const auto &row : selected) {
        if (row.bundleId != 0) return false;
        if (row.course != selected.first().course || row.semester != selected.first().semester)
            return false;
        // Строки с разными часами объединять нельзя: общая строка показывает часы каждой.
        if (!sameHours(row, selected.first())) return false;
        const BundleItemRef ref{row.disciplineId, row.groupId, row.partId};
        bool exists = false;
        for (const auto &item : items) {
            exists = exists || (item.disciplineId == ref.disciplineId
                                && item.groupId == ref.groupId && item.partId == ref.partId);
        }
        if (!exists) items.append(ref);
    }
    return items.size() >= 2;
}

bool LoadDistributor::canSplitRow(const QList<LoadRow> &selected) const
{
    // Делить можно ровно одну строку вне объединения, у которой остались часы.
    if (selected.size() != 1) return false;
    const LoadRow &row = selected.first();
    return row.bundleId == 0 && !row.isBundleSummary && row.total > 0;
}

void LoadDistributor::splitRow()
{
    const QList<LoadRow> selected = selectedSourceRows();
    if (!canSplitRow(selected)) return;

    const LoadRow row = selected.first();
    LoadSplitForm form(row, this);
    if (form.exec() != QDialog::Accepted) return;

    QString errorText;
    const int partId = conn->createLoadPart(row.disciplineId, row.groupId, row.partId,
                                            form.takenHours(), &errorText);
    if (partId == 0) {
        QMessageBox::warning(this, "Размножение строки",
                             errorText.isEmpty() ? "Не удалось размножить строку." : errorText);
        return;
    }
    get();
}

bool LoadDistributor::canUnmergeRows(const QList<LoadRow> &selected) const
{
    // Разъединить: выделены строки одного объединения (агрегатор и/или его строки).
    if (selected.isEmpty()) return false;
    const int bundleId = selected.first().bundleId;
    if (bundleId == 0) return false;
    for (const auto &row : selected) {
        if (row.bundleId != bundleId) return false;
    }
    return true;
}

void LoadDistributor::handleMarkerClick(const QModelIndex &proxyIndex, const QPoint &clickPos)
{
    // Маркеры рисуются только в первой колонке.
    if (proxyIndex.column() != 0) return;

    const QModelIndex index = proxyModel->mapToSource(proxyIndex);
    if (!index.isValid() || index.row() >= m_customModel->dataList().size()) return;

    const LoadRow row = m_customModel->dataList().at(index.row());
    const int offsetX = clickPos.x() - table->visualRect(proxyIndex).left();
    if (offsetX < 0) return;

    if (row.isBundleSummary) {
        // Клик должен попасть в зону треугольника слева от текста.
        const int markerWidth = table->fontMetrics().horizontalAdvance("▾ ") + 8;
        if (offsetX > markerWidth) return;
        conn->setBundleExpanded(row.bundleId, !row.isBundleExpanded);
        get();
        return;
    }

    if (row.isPart || row.hasParts) {
        // Зона значка неполноты (квадрат 12 px с отступами).
        if (offsetX > 24) return;
        navigateSplitPair(row);
    }
}

void LoadDistributor::navigateSplitPair(const LoadRow &row)
{
    const auto data = m_customModel->dataList();
    int targetSourceRow = -1;

    if (row.isPart) {
        // Из дубликата переходим к его исходной строке.
        for (int i = 0; i < data.size(); ++i) {
            const LoadRow &candidate = data.at(i);
            if (!candidate.isPart && !candidate.isBundleSummary
                && candidate.disciplineId == row.disciplineId && candidate.groupId == row.groupId) {
                targetSourceRow = i;
                break;
            }
        }
    } else if (row.hasParts) {
        // Из исходной строки переходим к первому по порядку создания дубликату.
        int bestPartId = 0;
        for (int i = 0; i < data.size(); ++i) {
            const LoadRow &candidate = data.at(i);
            if (candidate.isPart && candidate.disciplineId == row.disciplineId
                && candidate.groupId == row.groupId
                && (targetSourceRow < 0 || candidate.partId < bestPartId)) {
                bestPartId = candidate.partId;
                targetSourceRow = i;
            }
        }
    }

    if (targetSourceRow < 0) return;

    // Ищем строку в прокси-модели: она может быть скрыта фильтрами.
    for (int proxyRow = 0; proxyRow < proxyModel->rowCount(); ++proxyRow) {
        const QModelIndex proxyIndex = proxyModel->index(proxyRow, 0);
        if (proxyModel->mapToSource(proxyIndex).row() != targetSourceRow) continue;
        table->selectionModel()->select(proxyIndex, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        table->setCurrentIndex(proxyIndex);
        table->scrollTo(proxyIndex);
        return;
    }
}

void LoadDistributor::clearFilters()
{
    for (auto *filter : std::as_const(filterInputs)) filter->clear();
}

bool LoadDistributor::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == table->viewport() && event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        const QModelIndex proxyIndex = table->indexAt(mouse->position().toPoint());
        if (proxyIndex.isValid())
            handleMarkerClick(proxyIndex, mouse->position().toPoint());
    }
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

    // Внутри объединения меняется только преподаватель: состав строк фиксируется объединением.
    if (row.bundleId != 0) {
        QList<FieldInfo> fields = {
            {"Преподаватель:", FieldType::List, lecturerNames, lecturerIds, row.lecturerId}
        };
        UniversalEntityForm form(fields, "Редактирование нагрузки", this);
        if (form.exec() != QDialog::Accepted) return;

        const int lecturerId = form.getValues().value(0).toInt();
        bool success = true;
        if (row.isBundleSummary) {
            // Назначаем преподавателя всем строкам объединения.
            success = conn->setBundleLecturer(row.bundleId, lecturerId);
        } else {
            // Строка внутри объединения: меняем преподавателя только у неё
            // (у дубликата — запись нагрузки, привязанную к его части).
            if (!conn->executeSafe("BEGIN TRANSACTION;")) return;
            success = row.isPart
                ? conn->executeSafe("DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ? AND part_id = ?;",
                                    {row.disciplineId, row.groupId, row.partId})
                : conn->executeSafe("DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ? AND part_id IS NULL;",
                                    {row.disciplineId, row.groupId});
            if (success && lecturerId > 0) {
                success = row.isPart
                    ? conn->executeSafe(
                          "INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id, part_id) VALUES (?, ?, ?, ?, ?);",
                          {lecturerId, row.groupId, row.disciplineId, row.hoursId, row.partId})
                    : conn->executeSafe(
                          "INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id) VALUES (?, ?, ?, ?);",
                          {lecturerId, row.groupId, row.disciplineId, row.hoursId});
            }
            if (success) conn->execute("COMMIT;");
            else conn->execute("ROLLBACK;");
        }
        if (!success)
            QMessageBox::warning(this, "Редактирование нагрузки", "Не удалось сохранить изменения.");
        get();
        return;
    }

    // Строка разделённой пары: меняется только преподаватель, часы зафиксированы размножением.
    if (row.isPart || row.hasParts) {
        QList<FieldInfo> fields = {
            {"Преподаватель:", FieldType::List, lecturerNames, lecturerIds, row.lecturerId}
        };
        UniversalEntityForm form(fields, "Редактирование нагрузки", this);
        if (form.exec() != QDialog::Accepted) return;

        const int lecturerId = form.getValues().value(0).toInt();
        if (!conn->executeSafe("BEGIN TRANSACTION;")) return;
        bool success = row.isPart
            ? conn->executeSafe("DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ? AND part_id = ?;",
                                {row.disciplineId, row.groupId, row.partId})
            : conn->executeSafe("DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ? AND part_id IS NULL;",
                                {row.disciplineId, row.groupId});
        if (success && lecturerId > 0) {
            // У дубликата запись нагрузки привязана к части, у исходной строки части нет.
            success = row.isPart
                ? conn->executeSafe(
                      "INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id, part_id) VALUES (?, ?, ?, ?, ?);",
                      {lecturerId, row.groupId, row.disciplineId, row.hoursId, row.partId})
                : conn->executeSafe(
                      "INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id) VALUES (?, ?, ?, ?);",
                      {lecturerId, row.groupId, row.disciplineId, row.hoursId});
        }
        if (success) conn->execute("COMMIT;");
        else conn->execute("ROLLBACK;");
        if (!success)
            QMessageBox::warning(this, "Редактирование нагрузки", "Не удалось сохранить изменения.");
        get();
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
        "DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ? AND part_id IS NULL;",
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

    const auto data = m_customModel->dataList();
    QList<LoadRow> selected;
    for (const auto &proxyIndex : selectedRows) {
        const QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
        if (!sourceIndex.isValid()) continue;
        const LoadRow &row = data.at(sourceIndex.row());
        if (row.isBundleSummary) {
            QMessageBox::warning(this, "Удаление",
                                 "Удалять объединённую строку нельзя. Используйте «Разъединить», "
                                 "чтобы вернуть исходные строки.");
            return;
        }
        selected.append(row);
    }
    if (selected.isEmpty()) return;

    const auto reply = QMessageBox::question(
        this, "Подтверждение",
        QString("Удалить выбранные записи нагрузки (%1)?").arg(selected.size()),
        QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) return;

    conn->execute("BEGIN TRANSACTION;");
    bool success = true;
    for (const LoadRow &row : selected) {
        if (row.isPart) {
            // Удаление дубликата: его часы возвращаются в исходную строку.
            success = success && conn->deleteLoadPart(row.partId);
        } else {
            // У исходной строки удаляется только её собственная запись нагрузки.
            success = success && conn->executeSafe(
                "DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ? AND part_id IS NULL;",
                {row.disciplineId, row.groupId});
        }
    }
    if (success) conn->execute("COMMIT;");
    else conn->execute("ROLLBACK;");
    get();
}

void LoadDistributor::mergeStream()
{
    const QList<LoadRow> selected = selectedSourceRows();
    if (!canMergeRows(selected)) return;

    QList<BundleItemRef> items;
    for (const auto &row : selected) {
        const BundleItemRef ref{row.disciplineId, row.groupId, row.partId};
        bool exists = false;
        for (const auto &item : items) {
            exists = exists || (item.disciplineId == ref.disciplineId
                                && item.groupId == ref.groupId && item.partId == ref.partId);
        }
        if (!exists) items.append(ref);
    }
    QString errorText;
    const int bundleId = conn->createBundle(items, &errorText);
    if (bundleId == 0) {
        QMessageBox::warning(this, "Объединение строк",
                             errorText.isEmpty() ? "Не удалось объединить выделенные строки." : errorText);
        return;
    }
    get();
}

void LoadDistributor::unmergeStream()
{
    const QList<LoadRow> selected = selectedSourceRows();
    if (!canUnmergeRows(selected)) return;
    conn->deleteBundle(selected.first().bundleId);
    get();
}
