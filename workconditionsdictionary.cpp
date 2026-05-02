#include "workconditionsdictionary.h"

WorkConditionsDictionary::WorkConditionsDictionary(QString windowName) : BaseDictionary(windowName)
{
    // QListView* list = new QListView();
    table = new QTableView(this);
    get();
    prepareTable();

    // TODO: добавить возможность редачить таблицы

    mainLayout->addWidget(table);
}

void WorkConditionsDictionary::get()
{
    auto conditions = conn->execute("SELECT conditions_id,condition_name FROM CONDITIONS;");

    if (conditions.isEmpty())
    {
        qDebug() << "Условия трудоустройства не найдены\n";
    }

    model.clear();
    model.setColumnCount(2);
    model.setHorizontalHeaderLabels({"ID", "Условие трудоустройства"});

    for (const QVariantMap &row : std::as_const(conditions)) {
        // Проверяем наличие ключей в карте
        QString name = row["condition_name"].toString();
        QString id = row["conditions_id"].toString();

        QStandardItem* item = new QStandardItem(name);
        QStandardItem* itemId = new QStandardItem(id);

        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);

        model.appendRow({itemId, item});
    }
}

void WorkConditionsDictionary::push()
{

}

void WorkConditionsDictionary::addData()
{

}

void WorkConditionsDictionary::removeData()
{

}

void WorkConditionsDictionary::editData()
{

}