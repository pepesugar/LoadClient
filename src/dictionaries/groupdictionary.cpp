#include "groupdictionary.h"
#include "universalentityform.h"

namespace {

// Подписи учебных планов для выпадающего списка: короткая форма специализации может
// повторяться, поэтому рядом пишем дату загрузки, а самый новый план помечаем звёздочкой.
void loadLearningPlanOptions(DbConnector* conn, QStringList& names, QList<QVariant>& ids)
{
    names.clear();
    ids.clear();

    const auto plans = conn->execute(
        "SELECT lp.lp_id, lp.lp_year || ' (' || COALESCE(NULLIF(s.short_name, ''), s.name) || ')' "
        "|| ' от ' || COALESCE(substr(lp.last_update, 1, 10), 'нет даты') as info "
        "FROM LEARNING_PLAN lp "
        "JOIN SPECIALISATION s ON lp.specialisation = s.specialisation_id "
        "ORDER BY lp.lp_id;");

    const int lastPlanId = plans.isEmpty() ? 0 : plans.last()["lp_id"].toInt();
    for (const auto& p : plans) {
        QString label = p["info"].toString();
        if (p["lp_id"].toInt() == lastPlanId) label += " *";
        names << label;
        ids << p["lp_id"];
    }
}

} // namespace

// Инициализируем окно справочника и загружаем его первоначальное состояние.
GroupDictionary::GroupDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

// Читаем строки справочника из SQLite и полностью обновляем модель таблицы.
void GroupDictionary::get()
{
    // Сначала получаем данные студентов по курсам, чтобы не делать JOIN в основном цикле
    auto studentsData = conn->execute("SELECT group_id, course, number FROM STUDENTS_BY_GROUP;");
    QMap<int, QMap<int, int>> groupCourseMap;
    for (const auto &s : studentsData) {
        groupCourseMap[s["group_id"].toInt()][s["course"].toInt()] = s["number"].toInt();
    }

    auto groups = conn->execute("SELECT g.group_id, g.name, lp.lp_year || ' (' || COALESCE(NULLIF(s.short_name, ''), s.name) || ')' as lp_info, g.count "
                               "FROM \"GROUP\" g "
                               "LEFT JOIN LEARNING_PLAN lp ON g.learning_plan_id = lp.lp_id "
                               "LEFT JOIN SPECIALISATION s ON lp.specialisation = s.specialisation_id;");

    model.clear();
    model.setColumnCount(9);
    model.setHorizontalHeaderLabels({"ID", "Название", "Учебный план", "1 курс", "2 курс", "3 курс", "4 курс", "5 курс", "6 курс"});

    for (const QVariantMap &row : std::as_const(groups)) {
        QList<QStandardItem*> items;
        int groupId = row["group_id"].toInt();
        
        items << new QStandardItem(QString::number(groupId));
        items << new QStandardItem(row["name"].toString());
        items << new QStandardItem(row["lp_info"].toString());

        // Используем заранее загруженную карту вместо вложенного запроса
        const auto &courseNumbers = groupCourseMap[groupId];
        for (int i = 1; i <= 6; ++i) {
            items << new QStandardItem(QString::number(courseNumbers.value(i, 0)));
        }

        items[0]->setFlags(items[0]->flags() & ~Qt::ItemIsEditable);
        model.appendRow(items);
    }
}

// Показываем форму новой записи и добавляем введённые значения в SQLite.
void GroupDictionary::addData()
{
    // 1. Получаем список учебных планов для выпадающего списка
    QStringList planNames;
    QList<QVariant> planIds;
    loadLearningPlanOptions(conn, planNames, planIds);

    // 2. Формируем поля формы
    QList<FieldInfo> fields = {
        {"Название группы:", FieldType::Text},
        {"Учебный план:", FieldType::List, planNames, planIds},
        {"Студентов 1 курс:", FieldType::Int},
        {"Студентов 2 курс:", FieldType::Int},
        {"Студентов 3 курс:", FieldType::Int},
        {"Студентов 4 курс:", FieldType::Int},
        {"Студентов 5 курс:", FieldType::Int},
        {"Студентов 6 курс:", FieldType::Int}
    };

    UniversalEntityForm form(fields, "Добавление записи", this);
    if (form.exec() == QDialog::Accepted) {
        QList<QVariant> values = form.getValues();
        QString name = values[0].toString();
        QVariant lpId = values[1];
        
        // Считаем общее количество
        int total = 0;
        for (int i = 2; i < 8; ++i) total += values[i].toInt();

        // Оборачиваем в транзакцию
        if (!conn->executeSafe("BEGIN IMMEDIATE;")) {
            qDebug() << "Не удалось начать транзакцию. База данных занята.";
            return;
        }

        bool success = true;
        // Вставляем в таблицу GROUP
        if (conn->executeSafe("INSERT INTO \"GROUP\" (name, learning_plan_id, count) VALUES (?, ?, ?);", {name, lpId, total})) {
            // Получаем ID вставленной группы
            auto lastIdResult = conn->execute("SELECT last_insert_rowid() as last_id;");
            if (!lastIdResult.isEmpty()) {
                QVariant groupId = lastIdResult[0]["last_id"];
                
                // Вставляем данные по курсам в STUDENTS_BY_GROUP
                for (int i = 1; i <= 6; ++i) {
                    if (!conn->executeSafe("INSERT INTO STUDENTS_BY_GROUP (group_id, course, number) VALUES (?, ?, ?);", 
                                         {groupId, i, values[i+1]})) {
                        success = false;
                        break;
                    }
                }
            } else {
                success = false;
            }
        } else {
            success = false;
        }

        if (success) {
            conn->executeSafe("COMMIT;");
            get();
        } else {
            conn->executeSafe("ROLLBACK;");
            qDebug() << "Транзакция отменена из-за ошибки.";
        }
    }
}


// Удаляем запись по первичному ключу и сообщаем вызывающему коду результат.
bool GroupDictionary::deleteRecord(const QVariant& id)
{
    conn->executeSafe("DELETE FROM STUDENTS_BY_GROUP WHERE group_id = ?;", {id});
    return conn->executeSafe("DELETE FROM \"GROUP\" WHERE group_id = ?;", {id});
}

// Получаем выбранную строку, редактируем её через форму и сохраняем изменения.
void GroupDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    int row = index.row();
    QVariant groupId = model.data(model.index(row, 0));

    // 1. Получаем список учебных планов
    QStringList planNames;
    QList<QVariant> planIds;
    loadLearningPlanOptions(conn, planNames, planIds);

    // 2. Формируем поля (подгружаем текущие значения из таблицы модели)
    const auto groupPlan = conn->execute(
        "SELECT learning_plan_id FROM \"GROUP\" WHERE group_id = ?;", {groupId});
    const QVariant initialPlanId = groupPlan.isEmpty() ? QVariant() : groupPlan.first()["learning_plan_id"];

    QList<FieldInfo> fields = {
        {"Название группы:", FieldType::Text, {}, {}, model.data(model.index(row, 1))},
        {"Учебный план:", FieldType::List, planNames, planIds, initialPlanId},
        {"Студентов 1 курс:", FieldType::Int, {}, {}, model.data(model.index(row, 3))},
        {"Студентов 2 курс:", FieldType::Int, {}, {}, model.data(model.index(row, 4))},
        {"Студентов 3 курс:", FieldType::Int, {}, {}, model.data(model.index(row, 5))},
        {"Студентов 4 курс:", FieldType::Int, {}, {}, model.data(model.index(row, 6))},
        {"Студентов 5 курс:", FieldType::Int, {}, {}, model.data(model.index(row, 7))},
        {"Студентов 6 курс:", FieldType::Int, {}, {}, model.data(model.index(row, 8))}
    };

    UniversalEntityForm form(fields, "Редактирование записи", this);
    
    if (form.exec() == QDialog::Accepted) {
        QList<QVariant> values = form.getValues();
        QString name = values[0].toString();
        QVariant lpId = values[1];
        
        int total = 0;
        for (int i = 2; i < 8; ++i) total += values[i].toInt();

        // Оборачиваем в транзакцию
        if (!conn->executeSafe("BEGIN IMMEDIATE;")) {
            qDebug() << "Не удалось начать транзакцию. База данных занята.";
            return;
        }

        bool success = true;
        // Обновляем GROUP
        if (conn->executeSafe("UPDATE \"GROUP\" SET name = ?, learning_plan_id = ?, count = ? WHERE group_id = ?;", 
                             {name, lpId, total, groupId})) {
            
            // Обновляем STUDENTS_BY_GROUP (удаляем и вставляем заново)
            if (conn->executeSafe("DELETE FROM STUDENTS_BY_GROUP WHERE group_id = ?;", {groupId})) {
                for (int i = 1; i <= 6; ++i) {
                    if (!conn->executeSafe("INSERT INTO STUDENTS_BY_GROUP (group_id, course, number) VALUES (?, ?, ?);", 
                                         {groupId, i, values[i+1]})) {
                        success = false;
                        break;
                    }
                }
            } else {
                success = false;
            }
        } else {
            success = false;
        }

        if (success) {
            conn->executeSafe("COMMIT;");
            get();
        } else {
            conn->executeSafe("ROLLBACK;");
            qDebug() << "Транзакция отменена из-за ошибки.";
        }
    }
}
