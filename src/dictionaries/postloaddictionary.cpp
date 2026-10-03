#include "postloaddictionary.h"
#include <decimal.hh>

// Инициализируем окно справочника и загружаем его первоначальное состояние.
PostLoadDictionary::PostLoadDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

// Читаем строки справочника из SQLite и полностью обновляем модель таблицы.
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

// Показываем форму новой записи и добавляем введённые значения в SQLite.
void PostLoadDictionary::addData()
{
    QList<FieldInfo> fields = {
        {"Должность:", FieldType::Text},
        {"Минимальная ставка:", FieldType::Int},
        {"Максимальная ставка:", FieldType::Int}
    };

    UniversalEntityForm form(fields, "Добавление записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO POSTS (post_name, min_rate, max_rate) VALUES (?, ?, ?);", data)) {
            get();
        }
    }
}


// Удаляем запись по первичному ключу и сообщаем вызывающему коду результат.
bool PostLoadDictionary::deleteRecord(const QVariant& id)
{
    return conn->executeSafe("DELETE FROM POSTS WHERE post_id = ?;", {id});
}

// Получаем выбранную строку, редактируем её через форму и сохраняем изменения.
void PostLoadDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    int row = index.row();
    QVariant id = model.data(model.index(row, 0));
    QString oldName = model.data(model.index(row, 1)).toString();
    int oldMin = model.data(model.index(row, 2)).toInt();
    int oldMax = model.data(model.index(row, 3)).toInt();

    QList<FieldInfo> fields = {
        {"Должность:", FieldType::Text, {}, {}, oldName},
        {"Минимальная ставка:", FieldType::Int, {}, {}, oldMin},
        {"Максимальная ставка:", FieldType::Int, {}, {}, oldMax}
    };

    UniversalEntityForm form(fields, "Редактирование записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id;
        if (conn->executeSafe("UPDATE POSTS SET post_name = ?, min_rate = ?, max_rate = ? WHERE post_id = ?;", data)) {
            get();
        }
    }
}
