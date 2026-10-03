#include "powerdictionary.h"

// Инициализируем окно справочника и загружаем его первоначальное состояние.
PowerDictionary::PowerDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

// Читаем строки справочника из SQLite и полностью обновляем модель таблицы.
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

// Показываем форму новой записи и добавляем введённые значения в SQLite.
void PowerDictionary::addData()
{
    QList<FieldInfo> fields = {
        {"Ученая степень:", FieldType::Text}
    };

    UniversalEntityForm form(fields, "Добавление записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO POWERS (power_name) VALUES (?);", data)) {
            get();
        }
    }
}


// Удаляем запись по первичному ключу и сообщаем вызывающему коду результат.
bool PowerDictionary::deleteRecord(const QVariant& id)
{
    return conn->executeSafe("DELETE FROM POWERS WHERE power_id = ?;", {id});
}

// Получаем выбранную строку, редактируем её через форму и сохраняем изменения.
void PowerDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    int row = index.row();
    QVariant id = model.data(model.index(row, 0));
    QString oldName = model.data(model.index(row, 1)).toString();

    QList<FieldInfo> fields = {
        {"Ученая степень:", FieldType::Text, {}, {}, oldName}
    };

    UniversalEntityForm form(fields, "Редактирование записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id;
        if (conn->executeSafe("UPDATE POWERS SET power_name = ? WHERE power_id = ?;", data)) {
            get();
        }
    }
}
