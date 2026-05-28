#include "financingsourcesdictionary.h"

FinancingSourcesDictionary::FinancingSourcesDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

void FinancingSourcesDictionary::get()
{
    auto sources = conn->execute("SELECT financing_id, financing_name, short_name FROM FINANCING_SOURCES;");

    if (sources.isEmpty())
    {
        qDebug() << "Источники финансирования не найдены\n";
    }

    model.clear();
    model.setColumnCount(3);
    model.setHorizontalHeaderLabels({"ID", "Полное название", "Краткое название"});

    for (const QVariantMap &row : std::as_const(sources)) {
        QString id = row["financing_id"].toString();
        QString name = row["financing_name"].toString();
        QString shortName = row["short_name"].toString();

        QStandardItem* itemId = new QStandardItem(id);
        QStandardItem* itemName = new QStandardItem(name);
        QStandardItem* itemShort = new QStandardItem(shortName);

        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);

        model.appendRow({itemId, itemName, itemShort});
    }
}

void FinancingSourcesDictionary::addData()
{
    QList<FieldInfo> fields = {
        {"Полное название:", FieldType::Text},
        {"Краткое название:", FieldType::Text}
    };

    UniversalEntityForm form(fields, "Добавление записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO FINANCING_SOURCES (financing_name, short_name) VALUES (?, ?);", data)) {
            get();
        }
    }
}

void FinancingSourcesDictionary::removeData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    if (deleteRecord(id)) get();
}

bool FinancingSourcesDictionary::deleteRecord(const QVariant& id)
{
    return conn->executeSafe("DELETE FROM FINANCING_SOURCES WHERE financing_id = ?;", {id});
}

void FinancingSourcesDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    int row = index.row();
    QVariant id = model.data(model.index(row, 0));
    QString oldName = model.data(model.index(row, 1)).toString();
    QString oldShort = model.data(model.index(row, 2)).toString();

    QList<FieldInfo> fields = {
        {"Полное название:", FieldType::Text, {}, {}, oldName},
        {"Краткое название:", FieldType::Text, {}, {}, oldShort}
    };

    UniversalEntityForm form(fields, "Редактирование записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id;
        if (conn->executeSafe("UPDATE FINANCING_SOURCES SET financing_name = ?, short_name = ? WHERE financing_id = ?;", data)) {
            get();
        }
    }
}
