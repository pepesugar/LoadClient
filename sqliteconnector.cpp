#include "sqliteconnector.h"

SQLiteConnector::SQLiteConnector()
{
    QString home = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString dirPath = home + "/nir6_client/";
    QString filePath = dirPath + "client_data.db";

    qDebug() << filePath;

    QDir dir;
    if (!dir.exists(dirPath))
    {
        qDebug() << "Директория отсутствует, создание";
        dir.mkpath(dirPath);
    }

    bool exist = QFile::exists(filePath);

    int rc = sqlite3_open(filePath.toUtf8().constData(), &handler);

    if (rc == SQLITE_OK) {
        sqlite3_busy_timeout(handler, 5000); // Ожидание до 5 секунд при блокировке
        execute("PRAGMA journal_mode=WAL;");
        execute("PRAGMA synchronous=NORMAL;");
    }

    if (rc != SQLITE_OK) {
        qDebug() << "Ошибка подключения к SQLite:" << sqlite3_errmsg(handler);
        sqlite3_close(handler);
        handler = nullptr;
        return;
    }

    // "Умная" проверка наличия таблиц
    // Вместо простой проверки существования файла (QFile::exists),
    // мы опрашиваем саму БД, есть ли в ней нужная схема.
    QString checkQuery = "SELECT name FROM sqlite_master WHERE type='table' AND name='CONDITIONS';";
    auto tables = this->execute(checkQuery);

    if (tables.isEmpty()) {
        // Если файл есть, но таблицы нет (был пустой или битый) — создаем заново
        qDebug() << "Таблица CONDITIONS не найдена в файле. Запускаю создание схемы...";
        this->createSchema();
    } else {
        qDebug() << "База данных успешно подключена, структура подтверждена.";
    }

    qDebug() << "Экземпляр Singleton готов к работе.";
}

SQLiteConnector::~SQLiteConnector()
{
    // если будут кэшированные запросы (stmt), чистить тут
    sqlite3_close(handler);
}

SQLiteConnector* SQLiteConnector::instance()
{
    static SQLiteConnector inst;
    return &inst;
}

void SQLiteConnector::updateBase()
{
    // Тут обновление БД с сервера
}

void SQLiteConnector::createSchema()
{
    // Тут импорт схемы с сервера
    execute("CREATE TABLE IF NOT EXISTS ROLE (role_id INTEGER PRIMARY KEY AUTOINCREMENT, role_name TEXT UNIQUE NOT NULL);");
    execute("CREATE TABLE IF NOT EXISTS USER ("
            "user_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "role INTEGER, "
            "name TEXT NOT NULL, "
            "surname TEXT NOT NULL, "
            "third_name TEXT, "
            "email TEXT UNIQUE NOT NULL, "
            "password TEXT NOT NULL, "
            "FOREIGN KEY(role) REFERENCES ROLE(role_id));");

    execute("CREATE TABLE IF NOT EXISTS TITLES ("
            "title_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "title_name TEXT UNIQUE NOT NULL);");

    execute("CREATE TABLE IF NOT EXISTS LECTURER ("
            "lecturer_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "user_id INTEGER NOT NULL, "
            "power_id INTEGER, "
            "post_id INTEGER, "
            "title_id INTEGER, "
            "stavka REAL, "
            "conditions_id INTEGER, "
            "department_id INTEGER, "
            "employment_date TEXT, "
            "unemployment_date TEXT, "
            "financing_id INTEGER, "
            "FOREIGN KEY(user_id) REFERENCES USER(user_id), "
            "FOREIGN KEY(power_id) REFERENCES POWERS(power_id), "
            "FOREIGN KEY(post_id) REFERENCES POSTS(post_id), "
            "FOREIGN KEY(title_id) REFERENCES TITLES(title_id), "
            "FOREIGN KEY(conditions_id) REFERENCES CONDITIONS(conditions_id), "
            "FOREIGN KEY(department_id) REFERENCES DEPARTMENT(department_id), "
            "FOREIGN KEY(financing_id) REFERENCES FINANCING_SOURCES(financing_id));");

    // Добавим дефолтные роли если их нет
    auto rolesCount = execute("SELECT count(*) as count FROM ROLE;");
    if (!rolesCount.isEmpty() && rolesCount[0]["count"].toInt() == 0) {
        execute("INSERT INTO ROLE (role_name) VALUES ('Администратор'), ('Пользователь');");
    }
}

QList<QVariantMap> SQLiteConnector::execute(QString query)
{
    QList<QVariantMap> results;
    sqlite3_stmt *stmt = nullptr;

    QByteArray utf8Query = query.toUtf8();

    int rc = sqlite3_prepare_v2(handler, utf8Query.constData(), -1, &stmt, nullptr);

    if (rc == SQLITE_OK)
    {
        int columnCount = sqlite3_column_count(stmt);

        while (sqlite3_step(stmt) == SQLITE_ROW)
        {
            QVariantMap row;
            for (int i = 0; i < columnCount; ++i)
            {
                QString colName = QString::fromUtf8(sqlite3_column_name(stmt, i));

                // Обработка разных типов данных для гибкости
                int type = sqlite3_column_type(stmt, i); // Получаем тип ячейки

                if (type == SQLITE_INTEGER) {
                    row[colName] = sqlite3_column_int(stmt, i);
                } else if (type == SQLITE_FLOAT) {
                    row[colName] = sqlite3_column_double(stmt, i);
                } else if (type == SQLITE_NULL) {
                    row[colName] = QVariant();
                } else {
                    const char* val = (const char*)sqlite3_column_text(stmt, i);
                    row[colName] = QString::fromUtf8(val ? val : "");
                }
            }
            results.append(row);
        }
    } else {
        // Диагностика ошибок в консоль Qt Creator
        // sqlite3_errmsg возвращает описание ошибки от последнего вызова
        qDebug() << "SQLite Error:" << sqlite3_errmsg(handler) << "in query:" << query;
    }

    sqlite3_finalize(stmt);

    if (results.isEmpty() && rc == SQLITE_OK)
    {
        qDebug() << "Запрос выполнен успешно, но данных нет:" << query;
    }

    return results;
}

bool SQLiteConnector::executeSafe(QString query, const QList<QVariant> &args)
{
    sqlite3_stmt *stmt = nullptr;
    QByteArray utf8Query = query.toUtf8();

    int rc = sqlite3_prepare_v2(handler, utf8Query.constData(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        qDebug() << "Safe SQL Prepare Error:" << sqlite3_errmsg(handler);
        return false;
    }

    for (int i = 0; i < args.size(); ++i) {
        int index = i + 1;
        QVariant val = args[i];
        if (val.typeId() == QMetaType::Int) {
            sqlite3_bind_int(stmt, index, val.toInt());
        } else if (val.typeId() == QMetaType::Double) {
            sqlite3_bind_double(stmt, index, val.toDouble());
        } else if (val.isNull()) {
            sqlite3_bind_null(stmt, index);
        } else {
            sqlite3_bind_text(stmt, index, val.toString().toUtf8().constData(), -1, SQLITE_TRANSIENT);
        }
    }

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE && rc != SQLITE_ROW) {
        qDebug() << "Safe SQL Step Error:" << sqlite3_errmsg(handler) << "in query:" << query;
        sqlite3_finalize(stmt);
        return false;
    }

    sqlite3_finalize(stmt);
    return true;
}
