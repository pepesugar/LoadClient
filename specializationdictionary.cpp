#include "specializationdictionary.h"

SpecializationDictionary::SpecializationDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

void SpecializationDictionary::get()
{
    auto data = conn->execute("SELECT specialisation_id, code, name, level, standard_number, standard_year FROM SPECIALISATION;");

    if (data.isEmpty())
    {
        qDebug() << "Направления подготовки не найдены\n";
    }

    model.clear();
    model.setColumnCount(6);
    model.setHorizontalHeaderLabels({"ID", "Код", "Название", "Уровень", "Номер стандарта", "Год стандарта"});

    for (const QVariantMap &row : std::as_const(data)) {
        QString id = row["specialisation_id"].toString();
        QString code = row["code"].toString();
        QString name = row["name"].toString();
        QString level = row["level"].toString();
        QString stdNum = row["standard_number"].toString();
        QString stdYear = row["standard_year"].toString();

        QStandardItem* itemId = new QStandardItem(id);
        QStandardItem* itemCode = new QStandardItem(code);
        QStandardItem* itemName = new QStandardItem(name);
        QStandardItem* itemLevel = new QStandardItem(level);
        QStandardItem* itemStdNum = new QStandardItem(stdNum);
        QStandardItem* itemStdYear = new QStandardItem(stdYear);

        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);

        model.appendRow({itemId, itemCode, itemName, itemLevel, itemStdNum, itemStdYear});
    }
}

void SpecializationDictionary::addData()
{
    QList<FieldInfo> fields = {
        {"Код:", FieldType::Text},
        {"Название:", FieldType::Text},
        {"Уровень (число):", FieldType::Int},
        {"Номер стандарта:", FieldType::Text},
        {"Год стандарта:", FieldType::Text}
    };

    UniversalEntityForm form(fields, "Добавление записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO SPECIALISATION (code, name, level, standard_number, standard_year) VALUES (?, ?, ?, ?, ?);", data)) {
            get();
        }
    }
}

void SpecializationDictionary::removeData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    if (deleteRecord(id)) get();
}

bool SpecializationDictionary::deleteRecord(const QVariant& id)
{
    return conn->executeSafe("DELETE FROM SPECIALISATION WHERE specialisation_id = ?;", {id});
}

void SpecializationDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    int row = index.row();
    QVariant id = model.data(model.index(row, 0));
    QString oldCode = model.data(model.index(row, 1)).toString();
    QString oldName = model.data(model.index(row, 2)).toString();
    int oldLevel = model.data(model.index(row, 3)).toInt();
    QString oldStdNum = model.data(model.index(row, 4)).toString();
    QString oldStdYear = model.data(model.index(row, 5)).toString();
    
    QList<FieldInfo> fields = {
        {"Код:", FieldType::Text, {}, {}, oldCode},
        {"Название:", FieldType::Text, {}, {}, oldName},
        {"Уровень (число):", FieldType::Int, {}, {}, oldLevel},
        {"Номер стандарта:", FieldType::Text, {}, {}, oldStdNum},
        {"Год стандарта:", FieldType::Text, {}, {}, oldStdYear}
    };

    UniversalEntityForm form(fields, "Редактирование записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id;
        if (conn->executeSafe("UPDATE SPECIALISATION SET code = ?, name = ?, level = ?, standard_number = ?, standard_year = ? WHERE specialisation_id = ?;", data)) {
            get();
        }
    }
}
