#include "postloaddictionary.h"
#include <decimal.hh>

PostLoadDictionary::PostLoadDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

void PostLoadDictionary::get()
{
    auto posts = conn->execute("SELECT post_id,post_name,min_rate,max_rate FROM POSTS");

    if (posts.isEmpty())
    {
        qDebug() << "Должности не найдены";
    }

    model.clear();
    model.setColumnCount(4);
    model.setHorizontalHeaderLabels({"ID", "Должность", "Минимальная ставка", "Максимальная ставка"});

    for (const QVariantMap &row : std::as_const(posts))
    {
        QString id = row["post_id"].toString();
        QString name = row["post_name"].toString();
        QString min = row["min_rate"].toString();
        QString max = row["max_rate"].toString();

        QStandardItem* itemId = new QStandardItem(id);
        QStandardItem* itemName = new QStandardItem(name);
        QStandardItem* itemMin = new QStandardItem(min);
        QStandardItem* itemMax = new QStandardItem(max);

        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);

        model.appendRow({itemId, itemName, itemMin, itemMax});
    }
}

void PostLoadDictionary::addData()
{
    QList<FieldInfo> fields = {
        {"Должность:", FieldType::Text},
        {"Минимальная ставка:", FieldType::Int},
        {"Максимальная ставка:", FieldType::Int}
    };

    UniversalEntityForm form(fields, this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO POSTS (post_name, min_rate, max_rate) VALUES (?, ?, ?);", data)) {
            get();
        }
    }
}

void PostLoadDictionary::removeData()
{
    QModelIndex index = table->currentIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    if (conn->executeSafe("DELETE FROM POSTS WHERE post_id = ?;", {id})) {
        get();
    }
}

void PostLoadDictionary::editData()
{
    QModelIndex index = table->currentIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    QList<FieldInfo> fields = {
        {"Должность:", FieldType::Text},
        {"Минимальная ставка:", FieldType::Int},
        {"Максимальная ставка:", FieldType::Int}
    };

    UniversalEntityForm form(fields, this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id;
        if (conn->executeSafe("UPDATE POSTS SET post_name = ?, min_rate = ?, max_rate = ? WHERE post_id = ?;", data)) {
            get();
        }
    }
}