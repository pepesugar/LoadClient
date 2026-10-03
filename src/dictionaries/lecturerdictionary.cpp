#include "lecturerdictionary.h"
#include <QDebug>

// Инициализируем окно справочника и загружаем его первоначальное состояние.
LecturerDictionary::LecturerDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

// Читаем строки справочника из SQLite и полностью обновляем модель таблицы.
void LecturerDictionary::get()
{
    auto lecturers = conn->execute(
        "SELECT l.lecturer_id, u.surname || ' ' || u.name || ' ' || u.third_name as user_full_name, "
        "pw.power_name, ps.post_name, t.title_name, l.stavka, c.condition_name, d.name as department_name, "
        "l.employment_date, l.unemployment_date, f.financing_name "
        "FROM LECTURER l "
        "LEFT JOIN USER u ON l.user_id = u.user_id "
        "LEFT JOIN POWERS pw ON l.power_id = pw.power_id "
        "LEFT JOIN POSTS ps ON l.post_id = ps.post_id "
        "LEFT JOIN TITLES t ON l.title_id = t.title_id "
        "LEFT JOIN CONDITIONS c ON l.conditions_id = c.conditions_id "
        "LEFT JOIN DEPARTMENT d ON l.department_id = d.department_id "
        "LEFT JOIN FINANCING_SOURCES f ON l.financing_id = f.financing_id;"
    );

    if (lecturers.isEmpty())
    {
        qDebug() << "Преподаватели не найдены\n";
    }

    model.removeRows(0, model.rowCount());
    model.setColumnCount(11);
    model.setHorizontalHeaderLabels({
        "ID", "Пользователь", "Степень", "Должность", "Звание", 
        "Ставка", "Условия", "Кафедра", "Дата найма", "Дата увольнения", "Источник"
    });

    for (const QVariantMap &row : std::as_const(lecturers)) {
        QList<QStandardItem*> items;
        items << new QStandardItem(row["lecturer_id"].toString());
        items << new QStandardItem(row["user_full_name"].toString());
        items << new QStandardItem(row["power_name"].toString());
        items << new QStandardItem(row["post_name"].toString());
        items << new QStandardItem(row["title_name"].toString());
        items << new QStandardItem(row["stavka"].toString());
        items << new QStandardItem(row["condition_name"].toString());
        items << new QStandardItem(row["department_name"].toString());
        items << new QStandardItem(row["employment_date"].toString());
        items << new QStandardItem(row["unemployment_date"].toString());
        items << new QStandardItem(row["financing_name"].toString());

        items[0]->setFlags(items[0]->flags() & ~Qt::ItemIsEditable);
        model.appendRow(items);
    }
}

// Показываем форму новой записи и добавляем введённые значения в SQLite.
void LecturerDictionary::addData()
{
    auto users = conn->execute("SELECT user_id, surname || ' ' || name || ' ' || third_name as full_name FROM USER;");
    QStringList userNames; QList<QVariant> userIds;
    for (const auto& r : users) { userNames << r["full_name"].toString(); userIds << r["user_id"]; }

    auto powers = conn->execute("SELECT power_id, power_name FROM POWERS;");
    QStringList powerNames; QList<QVariant> powerIds;
    for (const auto& r : powers) { powerNames << r["power_name"].toString(); powerIds << r["power_id"]; }

    auto posts = conn->execute("SELECT post_id, post_name FROM POSTS;");
    QStringList postNames; QList<QVariant> postIds;
    for (const auto& r : posts) { postNames << r["post_name"].toString(); postIds << r["post_id"]; }

    auto titles = conn->execute("SELECT title_id, title_name FROM TITLES;");
    QStringList titleNames; QList<QVariant> titleIds;
    for (const auto& r : titles) { titleNames << r["title_name"].toString(); titleIds << r["title_id"]; }

    auto conditions = conn->execute("SELECT conditions_id, condition_name FROM CONDITIONS;");
    QStringList conditionNames; QList<QVariant> conditionIds;
    for (const auto& r : conditions) { conditionNames << r["condition_name"].toString(); conditionIds << r["conditions_id"]; }

    auto departments = conn->execute("SELECT department_id, name FROM DEPARTMENT;");
    QStringList departmentNames; QList<QVariant> departmentIds;
    for (const auto& r : departments) { departmentNames << r["name"].toString(); departmentIds << r["department_id"]; }

    auto financing = conn->execute("SELECT financing_id, financing_name FROM FINANCING_SOURCES;");
    QStringList financingNames; QList<QVariant> financingIds;
    for (const auto& r : financing) { financingNames << r["financing_name"].toString(); financingIds << r["financing_id"]; }

    QList<FieldInfo> fields = {
        {"Пользователь:", FieldType::List, userNames, userIds},
        {"Ученая степень:", FieldType::List, powerNames, powerIds},
        {"Должность:", FieldType::List, postNames, postIds},
        {"Звание:", FieldType::List, titleNames, titleIds},
        {"Ставка:", FieldType::Double},
        {"Условия трудоустройства:", FieldType::List, conditionNames, conditionIds},
        {"Кафедра:", FieldType::List, departmentNames, departmentIds},
        {"Дата найма:", FieldType::Text},
        {"Дата увольнения:", FieldType::Text},
        {"Источник финансирования:", FieldType::List, financingNames, financingIds}
    };

    UniversalEntityForm form(fields, "Добавление преподавателя", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id, department_id, employment_date, unemployment_date, financing_id) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?);", data)) {
            get();
        }
    }
}


// Удаляем запись по первичному ключу и сообщаем вызывающему коду результат.
bool LecturerDictionary::deleteRecord(const QVariant& id)
{
    return conn->executeSafe("DELETE FROM LECTURER WHERE lecturer_id = ?;", {id});
}

// Получаем выбранную строку, редактируем её через форму и сохраняем изменения.
void LecturerDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));

    auto users = conn->execute("SELECT user_id, surname || ' ' || name || ' ' || third_name as full_name FROM USER;");
    QStringList userNames; QList<QVariant> userIds;
    for (const auto& r : users) { userNames << r["full_name"].toString(); userIds << r["user_id"]; }

    auto powers = conn->execute("SELECT power_id, power_name FROM POWERS;");
    QStringList powerNames; QList<QVariant> powerIds;
    for (const auto& r : powers) { powerNames << r["power_name"].toString(); powerIds << r["power_id"]; }

    auto posts = conn->execute("SELECT post_id, post_name FROM POSTS;");
    QStringList postNames; QList<QVariant> postIds;
    for (const auto& r : posts) { postNames << r["post_name"].toString(); postIds << r["post_id"]; }

    auto titles = conn->execute("SELECT title_id, title_name FROM TITLES;");
    QStringList titleNames; QList<QVariant> titleIds;
    for (const auto& r : titles) { titleNames << r["title_name"].toString(); titleIds << r["title_id"]; }

    auto conditions = conn->execute("SELECT conditions_id, condition_name FROM CONDITIONS;");
    QStringList conditionNames; QList<QVariant> conditionIds;
    for (const auto& r : conditions) { conditionNames << r["condition_name"].toString(); conditionIds << r["conditions_id"]; }

    auto departments = conn->execute("SELECT department_id, name FROM DEPARTMENT;");
    QStringList departmentNames; QList<QVariant> departmentIds;
    for (const auto& r : departments) { departmentNames << r["name"].toString(); departmentIds << r["department_id"]; }

    auto financing = conn->execute("SELECT financing_id, financing_name FROM FINANCING_SOURCES;");
    QStringList financingNames; QList<QVariant> financingIds;
    for (const auto& r : financing) { financingNames << r["financing_name"].toString(); financingIds << r["financing_id"]; }

    QList<FieldInfo> fields = {
        {"Пользователь:", FieldType::List, userNames, userIds},
        {"Ученая степень:", FieldType::List, powerNames, powerIds},
        {"Должность:", FieldType::List, postNames, postIds},
        {"Звание:", FieldType::List, titleNames, titleIds},
        {"Ставка:", FieldType::Double},
        {"Условия трудоустройства:", FieldType::List, conditionNames, conditionIds},
        {"Кафедра:", FieldType::List, departmentNames, departmentIds},
        {"Дата найма:", FieldType::Text},
        {"Дата увольнения:", FieldType::Text},
        {"Источник финансирования:", FieldType::List, financingNames, financingIds}
    };

    UniversalEntityForm form(fields, "Редактирование преподавателя", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id;
        if (conn->executeSafe("UPDATE LECTURER SET user_id = ?, power_id = ?, post_id = ?, title_id = ?, stavka = ?, conditions_id = ?, department_id = ?, employment_date = ?, unemployment_date = ?, financing_id = ? WHERE lecturer_id = ?;", data)) {
            get();
        }
    }
}
