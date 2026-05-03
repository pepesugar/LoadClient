#include "powerdictionary.h"

PowerDictionary::PowerDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

void PowerDictionary::get()
{
    auto powers = conn->execute("SELECT power_id, power_name FROM POWERS;");

    if (powers.isEmpty())
    {
        qDebug() << "Ученые степени не найдены\n";
    }

    model.clear();
    model.setColumnCount(2);
    model.setHorizontalHeaderLabels({"ID", "Ученая степень"});

    for (const QVariantMap &row : std::as_const(powers)) {
        QString name = row["power_name"].toString();
        QString id = row["power_id"].toString();

        QStandardItem* item = new QStandardItem(name);
        QStandardItem* itemId = new QStandardItem(id);

        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);

        model.appendRow({itemId, item});
    }
}

void PowerDictionary::addData()
{
    QList<FieldInfo> fields = {
        {"Ученая степень:", FieldType::Text}
    };

    UniversalEntityForm form(fields, this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO POWERS (power_name) VALUES (?);", data)) {
            get();
        }
    }
}

void PowerDictionary::removeData()
{
    QModelIndex index = table->currentIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    if (conn->executeSafe("DELETE FROM POWERS WHERE power_id = ?;", {id})) {
        get();
    }
}

void PowerDictionary::editData()
{
    QModelIndex index = table->currentIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    QList<FieldInfo> fields = {
        {"Ученая степень:", FieldType::Text}
    };

    UniversalEntityForm form(fields, this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id;
        if (conn->executeSafe("UPDATE POWERS SET power_name = ? WHERE power_id = ?;", data)) {
            get();
        }
    }
}
