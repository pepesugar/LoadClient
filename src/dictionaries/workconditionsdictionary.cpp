#include "workconditionsdictionary.h"

// Инициализируем окно справочника и загружаем его первоначальное состояние.
WorkConditionsDictionary::WorkConditionsDictionary(QString windowName) : BaseDictionary(windowName)
{
    // QListView* list = new QListView();
    table = new QTableView(this);
    get();
    prepareTable();

    // TODO: добавить возможность редачить таблицы

    mainLayout->addWidget(table);
}

// Читаем строки справочника из SQLite и полностью обновляем модель таблицы.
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

// Показываем форму новой записи и добавляем введённые значения в SQLite.
void WorkConditionsDictionary::addData()
{
    QList<FieldInfo> fields = {
        {"Условие трудоустройства:", FieldType::Text}
    };

    UniversalEntityForm form(fields, "Добавление записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO CONDITIONS (condition_name) VALUES (?);", data)) {
            get();
        }
    }
}


// Удаляем запись по первичному ключу и сообщаем вызывающему коду результат.
bool WorkConditionsDictionary::deleteRecord(const QVariant& id)
{
    return conn->executeSafe("DELETE FROM CONDITIONS WHERE conditions_id = ?;", {id});
}

// Получаем выбранную строку, редактируем её через форму и сохраняем изменения.
void WorkConditionsDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    int row = index.row();
    QVariant id = model.data(model.index(row, 0));
    QString oldName = model.data(model.index(row, 1)).toString();

    QList<FieldInfo> fields = {
        {"Условие трудоустройства:", FieldType::Text, {}, {}, oldName}
    };

    UniversalEntityForm form(fields, "Редактирование записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id;
        if (conn->executeSafe("UPDATE CONDITIONS SET condition_name = ? WHERE conditions_id = ?;", data)) {
            get();
        }
    }
}
