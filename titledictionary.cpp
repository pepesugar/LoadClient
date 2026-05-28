#include "titledictionary.h"
#include <QDebug>

TitleDictionary::TitleDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

void TitleDictionary::get()
{
    auto titles = conn->execute("SELECT title_id, title_name FROM TITLES;");

    if (titles.isEmpty())
    {
        qDebug() << "Звания не найдены\n";
    }

    model.clear();
    model.setColumnCount(2);
    model.setHorizontalHeaderLabels({"ID", "Звание"});

    for (const QVariantMap &row : std::as_const(titles)) {
        QString name = row["title_name"].toString();
        QString id = row["title_id"].toString();

        QStandardItem* item = new QStandardItem(name);
        QStandardItem* itemId = new QStandardItem(id);

        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);

        model.appendRow({itemId, item});
    }
}

void TitleDictionary::addData()
{
    QList<FieldInfo> fields = {
        {"Звание:", FieldType::Text}
    };

    UniversalEntityForm form(fields, "Добавление звания", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO TITLES (title_name) VALUES (?);", data)) {
            get();
        }
    }
}

void TitleDictionary::removeData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    if (deleteRecord(id)) get();
}

bool TitleDictionary::deleteRecord(const QVariant& id)
{
    return conn->executeSafe("DELETE FROM TITLES WHERE title_id = ?;", {id});
}

void TitleDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    QList<FieldInfo> fields = {
        {"Звание:", FieldType::Text}
    };

    UniversalEntityForm form(fields, "Редактирование звания", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id;
        if (conn->executeSafe("UPDATE TITLES SET title_name = ? WHERE title_id = ?;", data)) {
            get();
        }
    }
}
