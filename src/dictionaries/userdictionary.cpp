#include "userdictionary.h"
#include <QCryptographicHash>

// Инициализируем окно справочника и загружаем его первоначальное состояние.
UserDictionary::UserDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

// Читаем строки справочника из SQLite и полностью обновляем модель таблицы.
void UserDictionary::get()
{
    auto users = conn->execute(
        "SELECT u.user_id, r.role_name, u.surname, u.name, u.third_name, u.email "
        "FROM USER u LEFT JOIN ROLE r ON u.role = r.role_id;"
    );

    if (users.isEmpty())
    {
        qDebug() << "Пользователи не найдены\n";
    }

    model.clear();
    model.setColumnCount(6);
    model.setHorizontalHeaderLabels({"ID", "Роль", "Фамилия", "Имя", "Отчество", "Email"});

    for (const QVariantMap &row : std::as_const(users))
    {
        QList<QStandardItem*> items = {
            new QStandardItem(row["user_id"].toString()),
            new QStandardItem(row["role_name"].toString()),
            new QStandardItem(row["surname"].toString()),
            new QStandardItem(row["name"].toString()),
            new QStandardItem(row["third_name"].toString()),
            new QStandardItem(row["email"].toString())
        };

        items[0]->setFlags(items[0]->flags() & ~Qt::ItemIsEditable);
        model.appendRow(items);
    }
}

// Показываем форму новой записи и добавляем введённые значения в SQLite.
void UserDictionary::addData()
{
    auto rolesData = conn->execute("SELECT role_id, role_name FROM ROLE;");
    QStringList roleNames;
    QList<QVariant> roleIds;
    for (const auto& row : rolesData) {
        roleIds << row["role_id"];
        roleNames << row["role_name"].toString();
    }

    QList<FieldInfo> fields = {
        {"Фамилия:", FieldType::Text},
        {"Имя:", FieldType::Text},
        {"Отчество:", FieldType::Text},
        {"Роль:", FieldType::List, roleNames, roleIds},
        {"Email:", FieldType::Text},
        {"Пароль:", FieldType::Password}
    };

    UniversalEntityForm form(fields, "Добавление пользователя", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> values = form.getValues();
        QString hashedPassword = QString(QCryptographicHash::hash(values[5].toString().toUtf8(), QCryptographicHash::Sha256).toHex());
        
        QList<QVariant> data = {
            values[3], // role
            values[1], // name
            values[0], // surname
            values[2], // third_name
            values[4], // email
            hashedPassword
        };

        if (conn->executeSafe("INSERT INTO USER (role, name, surname, third_name, email, password) VALUES (?, ?, ?, ?, ?, ?);", data)) {
            get();
        }
    }
}


// Удаляем запись по первичному ключу и сообщаем вызывающему коду результат.
bool UserDictionary::deleteRecord(const QVariant& id)
{
    return conn->executeSafe("DELETE FROM USER WHERE user_id = ?;", {id});
}

// Получаем выбранную строку, редактируем её через форму и сохраняем изменения.
void UserDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    int row = index.row();
    QVariant id = model.data(model.index(row, 0));
    
    // Получаем текущие данные для предзаполнения
    auto userData = conn->execute(QString("SELECT role, surname, name, third_name, email FROM USER WHERE user_id = %1;").arg(id.toString()));
    if (userData.isEmpty()) return;
    
    QVariantMap user = userData.first();

    auto rolesData = conn->execute("SELECT role_id, role_name FROM ROLE;");
    QStringList roleNames;
    QList<QVariant> roleIds;
    int currentRoleIndex = -1;
    for (int i = 0; i < rolesData.size(); ++i) {
        roleIds << rolesData[i]["role_id"];
        roleNames << rolesData[i]["role_name"].toString();
        if (roleIds.last() == user["role"]) {
            currentRoleIndex = i;
        }
    }

    QList<FieldInfo> fields = {
        {"Фамилия:", FieldType::Text, {}, {}, user["surname"]},
        {"Имя:", FieldType::Text, {}, {}, user["name"]},
        {"Отчество:", FieldType::Text, {}, {}, user["third_name"]},
        {"Роль:", FieldType::List, roleNames, roleIds, currentRoleIndex},
        {"Email:", FieldType::Text, {}, {}, user["email"]},
        {"Новый пароль (оставьте пустым, если не меняется):", FieldType::Password}
    };

    UniversalEntityForm form(fields, "Редактирование пользователя", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> values = form.getValues();
        
        QString query;
        QList<QVariant> data;
        
        if (values[5].toString().isEmpty()) {
            query = "UPDATE USER SET role = ?, name = ?, surname = ?, third_name = ?, email = ? WHERE user_id = ?;";
            data = {values[3], values[1], values[0], values[2], values[4], id};
        } else {
            QString hashedPassword = QString(QCryptographicHash::hash(values[5].toString().toUtf8(), QCryptographicHash::Sha256).toHex());
            query = "UPDATE USER SET role = ?, name = ?, surname = ?, third_name = ?, email = ?, password = ? WHERE user_id = ?;";
            data = {values[3], values[1], values[0], values[2], values[4], hashedPassword, id};
        }

        if (conn->executeSafe(query, data)) {
            get();
        }
    }
}
