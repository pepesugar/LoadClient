#include "hoursdictionary.h"

HoursDictionary::HoursDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

void HoursDictionary::get()
{
    auto hours = conn->execute("SELECT hours_id, lectures, seminars, labs, tests, consult, exam FROM HOURS;");

    if (hours.isEmpty())
    {
        qDebug() << "Записи часов не найдены\n";
    }

    model.clear();
    model.setColumnCount(7);
    model.setHorizontalHeaderLabels({"ID", "Лекции", "Семинары", "Лабораторные", "Зачеты", "Консультации", "Экзамены"});

    for (const QVariantMap &row : std::as_const(hours))
    {
        QList<QStandardItem*> items;
        QString id = row["hours_id"].toString();
        items << new QStandardItem(id);
        items << new QStandardItem(row["lectures"].toString());
        items << new QStandardItem(row["seminars"].toString());
        items << new QStandardItem(row["labs"].toString());
        items << new QStandardItem(row["tests"].toString());
        items << new QStandardItem(row["consult"].toString());
        items << new QStandardItem(row["exam"].toString());

        items[0]->setFlags(items[0]->flags() & ~Qt::ItemIsEditable);

        model.appendRow(items);
    }
}

void HoursDictionary::addData()
{
    QList<FieldInfo> fields = {
        {"Лекции:", FieldType::Double},
        {"Семинары:", FieldType::Double},
        {"Лабораторные:", FieldType::Double},
        {"Зачеты:", FieldType::Double},
        {"Консультации:", FieldType::Double},
        {"Экзамены:", FieldType::Double}
    };

    UniversalEntityForm form(fields, "Добавление записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO HOURS (lectures, seminars, labs, tests, consult, exam) VALUES (?, ?, ?, ?, ?, ?);", data)) {
            get();
        }
    }
}

void HoursDictionary::removeData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    if (deleteRecord(id)) get();
}

bool HoursDictionary::deleteRecord(const QVariant& id)
{
    return conn->executeSafe("DELETE FROM HOURS WHERE hours_id = ?;", {id});
}

void HoursDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    int row = index.row();
    QVariant id = model.data(model.index(row, 0));
    
    QList<FieldInfo> fields = {
        {"Лекции:", FieldType::Double, {}, {}, model.data(model.index(row, 1)).toDouble()},
        {"Семинары:", FieldType::Double, {}, {}, model.data(model.index(row, 2)).toDouble()},
        {"Лабораторные:", FieldType::Double, {}, {}, model.data(model.index(row, 3)).toDouble()},
        {"Зачеты:", FieldType::Double, {}, {}, model.data(model.index(row, 4)).toDouble()},
        {"Консультации:", FieldType::Double, {}, {}, model.data(model.index(row, 5)).toDouble()},
        {"Экзамены:", FieldType::Double, {}, {}, model.data(model.index(row, 6)).toDouble()}
    };

    UniversalEntityForm form(fields, "Редактирование записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id; 
        if (conn->executeSafe("UPDATE HOURS SET lectures = ?, seminars = ?, labs = ?, tests = ?, consult = ?, exam = ? WHERE hours_id = ?;", data)) {
            get();
        }
    }
}
