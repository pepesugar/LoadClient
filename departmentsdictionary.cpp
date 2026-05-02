#include "departmentsdictionary.h"

DepartmentsDictionary::DepartmentsDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

void DepartmentsDictionary::get()
{
    auto departments = conn->execute("SELECT department_id,institute,name FROM DEPARTMENT;");

    if (departments.isEmpty())
    {
        qDebug() << "Кафедры не найдены\n";
    }

    model.clear();
    model.setColumnCount(3);
    model.setHorizontalHeaderLabels({"ID", "Институт", "Название кафедры"});

    for (const QVariantMap &row : std::as_const(departments))
    {
        QString id = row["department_id"].toString();
        QString institute = row["institute"].toString();
        QString name = row["name"].toString();

        QStandardItem* itemId = new QStandardItem(id);
        QStandardItem* itemInstitute = new QStandardItem(institute);
        QStandardItem* itemName = new QStandardItem(name);

        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);

        model.appendRow({itemId, itemInstitute, itemName});
    }
}

void DepartmentsDictionary::push()
{

}

void DepartmentsDictionary::addData()
{
    // 1. Описываем поля (кроме ID, если он автоинкрементный)
    QList<FieldInfo> fields = {
        {"Институт:", FieldType::Text},
        {"Название кафедры:", FieldType::Text}
    };

    // 2. Создаем и запускаем модальное окно
    UniversalEntityForm form(fields, this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();

        QList<QStandardItem*> newRow;
        newRow << new QStandardItem("NEW"); // Заглушка для ID
        for (const auto &val : data)
        {
            newRow << new QStandardItem(val.toString());
        }
        model.appendRow(newRow);

        // 4. TODO: Здесь вызывается SQL INSERT через ваш SQLiteConnector
        // conn->execute("INSERT INTO DEPARTMENT (institute, name) VALUES (?, ?)", data);
    }
}

void DepartmentsDictionary::removeData()
{

}

void DepartmentsDictionary::editData()
{

}
