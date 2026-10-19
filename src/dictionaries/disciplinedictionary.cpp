#include "disciplinedictionary.h"
#include "universalentityform.h"
#include <QHeaderView>

// Инициализируем окно справочника и загружаем его первоначальное состояние.
DisciplineDictionary::DisciplineDictionary(QString name) : BaseDictionary(name)
{
    table = new QTableView(container);
    mainLayout->addWidget(table);
    
    model.setHorizontalHeaderLabels({"ID", "Название", "Кафедра", "План", "Форма атт.", "Семестр", "Курс", "Всего", "Лекции", "Прак.", "Лаб.", "Контроль", "Конс.", "Экзамен", "Сам. раб."});
    
    prepareTable();
    get();
}

void DisciplineDictionary::prepareTable()
{
    BaseDictionary::prepareTable();
    QHeaderView *header = table->horizontalHeader();
    
    // Включаем интерактивный режим для всех колонок, чтобы пользователь мог их менять
    header->setSectionResizeMode(QHeaderView::Interactive);
    
    // Устанавливаем разумные начальные размеры
    table->setColumnWidth(0, 50);  // ID
    table->setColumnWidth(1, 350); // Название дисциплины
    table->setColumnWidth(2, 150); // Кафедра
    table->setColumnWidth(3, 250); // План (с датой)
    
    // Для колонок с часами (начиная с 7-й) ставим небольшую ширину
    for(int i = 5; i < model.columnCount(); ++i) {
        table->setColumnWidth(i, 70);
    }
    
    // Разрешаем последней колонке растягиваться, но при этом она остается интерактивной
    header->setStretchLastSection(true);
}

// Читаем строки справочника из SQLite и полностью обновляем модель таблицы.
void DisciplineDictionary::get()
{
    model.removeRows(0, model.rowCount());
    auto data = conn->execute(
        "SELECT d.discipline_id, d.discipline_name, dep.name as dept_name, "
        "lp.lp_year || ' (' || COALESCE(NULLIF(s.short_name, ''), s.name) "
        "   || ' | ' || COALESCE(el.el_name, 'Не указан') "
        "   || ' | ' || COALESCE(lf.lf_name, 'Очная') "
        "   || ') [' || COALESCE(lp.last_update, 'нет даты') || ']' as plan_info, "
        "af.af_name, d.semester, d.course, "
        "h.total, h.lectures, h.seminars, h.labs, h.tests, h.consult, h.exam, h.self_study "
        "FROM DISCIPLINE d "
        "LEFT JOIN DEPARTMENT dep ON d.department_id = dep.department_id "
        "LEFT JOIN LEARNING_PLAN lp ON d.learning_plan = lp.lp_id "
        "LEFT JOIN SPECIALISATION s ON lp.specialisation = s.specialisation_id "
        "LEFT JOIN EDUCATION_LEVEL el ON lp.education_level = el.el_id "
        "LEFT JOIN LEARNING_FORM lf ON lp.learning_form = lf.lf_id "
        "LEFT JOIN ATTEST_FORM af ON d.attest_form = af.af_id "
        "LEFT JOIN HOURS h ON d.hours = h.hours_id "
        "ORDER BY lp.lp_id DESC, d.course, d.semester, d.discipline_name;"
    );

    for (const auto& row : data) {
        QList<QStandardItem*> items;
        items << new QStandardItem(row["discipline_id"].toString());
        items << new QStandardItem(row["discipline_name"].toString());
        items << new QStandardItem(row["dept_name"].toString());
        items << new QStandardItem(row["plan_info"].toString());
        items << new QStandardItem(row["af_name"].toString());
        items << new QStandardItem(row["semester"].toString());
        items << new QStandardItem(row["course"].toString());
        items << new QStandardItem(row["total"].toString());
        items << new QStandardItem(row["lectures"].toString());
        items << new QStandardItem(row["seminars"].toString());
        items << new QStandardItem(row["labs"].toString());
        items << new QStandardItem(row["tests"].toString());
        items << new QStandardItem(row["consult"].toString());
        items << new QStandardItem(row["exam"].toString());
        items << new QStandardItem(row["self_study"].toString());
        
        for (auto item : items) item->setEditable(false);
        model.appendRow(items);
    }
}

// Показываем форму новой записи и добавляем введённые значения в SQLite.
void DisciplineDictionary::addData()
{
    // Implementation for manual adding if needed, but the user mainly wants to see imported data
}

// Получаем выбранную строку, редактируем её через форму и сохраняем изменения.
void DisciplineDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    int row = index.row();
    QVariant id = model.data(model.index(row, 0));
    QString name = model.data(model.index(row, 1)).toString();
    double total = model.data(model.index(row, 6)).toDouble();
    double lec = model.data(model.index(row, 7)).toDouble();
    double pr = model.data(model.index(row, 8)).toDouble();
    double lab = model.data(model.index(row, 9)).toDouble();
    double tests = model.data(model.index(row, 10)).toDouble();
    double consult = model.data(model.index(row, 11)).toDouble();
    double ex = model.data(model.index(row, 12)).toDouble();
    double self = model.data(model.index(row, 13)).toDouble();

    QList<FieldInfo> fields = {
        {"Название:", FieldType::Text, {}, {}, name},
        {"Всего часов:", FieldType::Double, {}, {}, total},
        {"Лекции:", FieldType::Double, {}, {}, lec},
        {"Практики:", FieldType::Double, {}, {}, pr},
        {"Лабораторные:", FieldType::Double, {}, {}, lab},
        {"Контроль:", FieldType::Double, {}, {}, tests},
        {"Консультации:", FieldType::Double, {}, {}, consult},
        {"Экзамен:", FieldType::Double, {}, {}, ex},
        {"Сам. раб.:", FieldType::Double, {}, {}, self}
    };

    UniversalEntityForm form(fields, "Редактирование дисциплины", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> values = form.getValues();
        QString newName = values[0].toString();
        double newTotal = values[1].toDouble();
        double newLec = values[2].toDouble();
        double newPr = values[3].toDouble();
        double newLab = values[4].toDouble();
        double newTests = values[5].toDouble();
        double newConsult = values[6].toDouble();
        double newEx = values[7].toDouble();
        double newSelf = values[8].toDouble();

        int hId = conn->getOrCreateHours(newLec, newPr, newLab, newTests, newConsult, newEx, newTotal, 0, newSelf);

        if (conn->executeSafe("UPDATE DISCIPLINE SET discipline_name = ?, hours = ? WHERE discipline_id = ?;", 
                             {newName, hId, id})) {
            get();
        }
    }
}

// Обрабатываем специальное удаление справочника с учётом связанных записей.
void DisciplineDictionary::removeData()
{
    removeSelectedData();
}

// Удаляем запись по первичному ключу и сообщаем вызывающему коду результат.
bool DisciplineDictionary::deleteRecord(const QVariant& id)
{
    return conn->executeSafe("DELETE FROM DISCIPLINE WHERE discipline_id = ?;", {id});
}
