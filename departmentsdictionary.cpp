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

void DepartmentsDictionary::addData()
{
    QList<FieldInfo> fields = {
        {"Институт:", FieldType::Text},
        {"Название кафедры:", FieldType::Text}
    };

    UniversalEntityForm form(fields, "Добавление записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO DEPARTMENT (institute, name) VALUES (?, ?);", data)) {
            get();
        }
    }
}

void DepartmentsDictionary::removeData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    if (deleteRecord(id)) get();
}

bool DepartmentsDictionary::deleteRecord(const QVariant& id)
{
    return conn->executeSafe("DELETE FROM DEPARTMENT WHERE department_id = ?;", {id});
}

void DepartmentsDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    int row = index.row();
    QVariant id = model.data(model.index(row, 0));
    QString oldInstitute = model.data(model.index(row, 1)).toString();
    QString oldName = model.data(model.index(row, 2)).toString();

    QList<FieldInfo> fields = {
        {"Институт:", FieldType::Text, {}, {}, oldInstitute},
        {"Название кафедры:", FieldType::Text, {}, {}, oldName}
    };

    UniversalEntityForm form(fields, "Редактирование записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id; 
        if (conn->executeSafe("UPDATE DEPARTMENT SET institute = ?, name = ? WHERE department_id = ?;", data)) {
            get();
        }
    }
}
