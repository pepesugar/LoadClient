#include "sqliteconnector.h"
#include <QMetaType>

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

    qDebug() << "Запускаю создание/обновление схемы...";
    this->createSchema();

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
    execute("CREATE TABLE IF NOT EXISTS ROLE (role_id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT UNIQUE NOT NULL);");
    // Проверка старой схемы
    auto columns = execute("PRAGMA table_info(ROLE);");
    bool hasRoleName = false;
    for (const auto& col : columns) {
        if (col["name"].toString() == "role_name") hasRoleName = true;
    }
    if (!hasRoleName) {
        execute("ALTER TABLE ROLE ADD COLUMN role_name TEXT;");
        execute("UPDATE ROLE SET role_name = name;");
    }
    execute("CREATE TABLE IF NOT EXISTS USER ("
            "user_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "role INTEGER, "
            "name TEXT NOT NULL, "
            "surname TEXT NOT NULL, "
            "third_name TEXT, "
            "email TEXT UNIQUE NOT NULL, "
            "password TEXT NOT NULL, "
            "FOREIGN KEY(role) REFERENCES ROLE(role_id));");

    execute("CREATE TABLE IF NOT EXISTS DEPARTMENT ("
            "department_id INTEGER PRIMARY KEY, "
            "institute TEXT, "
            "name TEXT NOT NULL);");

    execute("CREATE TABLE IF NOT EXISTS SPECIALISATION ("
            "specialisation_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "code TEXT UNIQUE, "
            "name TEXT NOT NULL, "
            "level INTEGER, "
            "standard_number TEXT, "
            "standard_year TEXT);");

    execute("CREATE TABLE IF NOT EXISTS LEARNING_PLAN ("
            "lp_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "lp_year TEXT, "
            "learning_form TEXT, "
            "specialisation INTEGER, "
            "last_update TEXT, "
            "filename TEXT, "
            "FOREIGN KEY(specialisation) REFERENCES SPECIALISATION(specialisation_id));");

    // Миграция для LEARNING_PLAN
    auto lpColumns = execute("PRAGMA table_info(LEARNING_PLAN);");
    bool hasLastUpdate = false;
    bool hasFilename = false;
    for (const auto& col : lpColumns) {
        if (col["name"].toString() == "last_update") hasLastUpdate = true;
        if (col["name"].toString() == "filename") hasFilename = true;
    }
    if (!hasLastUpdate) {
        execute("ALTER TABLE LEARNING_PLAN ADD COLUMN last_update TEXT;");
    }
    if (!hasFilename) {
        execute("ALTER TABLE LEARNING_PLAN ADD COLUMN filename TEXT;");
    }

    execute("CREATE TABLE IF NOT EXISTS HOURS ("
            "hours_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "lectures REAL DEFAULT 0, "
            "seminars REAL DEFAULT 0, "
            "labs REAL DEFAULT 0, "
            "tests REAL DEFAULT 0, "
            "consult REAL DEFAULT 0, "
            "exam REAL DEFAULT 0, "
            "total REAL DEFAULT 0, "
            "total_hours REAL DEFAULT 0);");

    // Миграция для HOURS
    auto hColumns = execute("PRAGMA table_info(HOURS);");
    bool hasTotalHours = false;
    bool hasTotal = false;
    for (const auto& col : hColumns) {
        if (col["name"].toString() == "total_hours") hasTotalHours = true;
        if (col["name"].toString() == "total") hasTotal = true;
    }
    if (!hasTotalHours) {
        execute("ALTER TABLE HOURS ADD COLUMN total_hours REAL DEFAULT 0;");
    }
    if (!hasTotal) {
        execute("ALTER TABLE HOURS ADD COLUMN total REAL DEFAULT 0;");
    }

    execute("DROP INDEX IF EXISTS idx_unique_hours;");
    execute("CREATE UNIQUE INDEX IF NOT EXISTS idx_unique_hours ON HOURS (lectures, seminars, labs, tests, consult, exam, total_hours, total);");

    execute("CREATE TABLE IF NOT EXISTS ATTEST_FORM ("
            "af_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "af_name TEXT UNIQUE NOT NULL);");

    execute("CREATE TABLE IF NOT EXISTS WORK_KIND ("
            "work_kind_id INTEGER PRIMARY KEY, "
            "work_kind_name TEXT UNIQUE NOT NULL);");

    execute("CREATE TABLE IF NOT EXISTS ATTEST_FORM_ITEM ("
            "afi_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "af_id INTEGER NOT NULL, "
            "work_kind_id INTEGER NOT NULL, "
            "FOREIGN KEY(af_id) REFERENCES ATTEST_FORM(af_id), "
            "FOREIGN KEY(work_kind_id) REFERENCES WORK_KIND(work_kind_id), "
            "UNIQUE(af_id, work_kind_id));");

    execute("CREATE TABLE IF NOT EXISTS DISCIPLINE ("
            "discipline_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "discipline_name TEXT NOT NULL, "
            "attest_form INTEGER, "
            "learning_plan INTEGER, "
            "hours INTEGER, "
            "course INTEGER, "
            "semester INTEGER, "
            "FOREIGN KEY(attest_form) REFERENCES ATTEST_FORM(af_id), "
            "FOREIGN KEY(learning_plan) REFERENCES LEARNING_PLAN(lp_id), "
            "FOREIGN KEY(hours) REFERENCES HOURS(hours_id));");

    execute("CREATE TABLE IF NOT EXISTS \"GROUP\" ("
            "group_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "name TEXT NOT NULL, "
            "learning_plan_id INTEGER, "
            "FOREIGN KEY(learning_plan_id) REFERENCES LEARNING_PLAN(lp_id));");

    execute("CREATE TABLE IF NOT EXISTS POSTS ("
            "post_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "post_name TEXT UNIQUE NOT NULL, "
            "min_rate INTEGER, "
            "max_rate INTEGER);");

    execute("CREATE TABLE IF NOT EXISTS CONDITIONS ("
            "conditions_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "condition_name TEXT UNIQUE NOT NULL);");

    execute("CREATE TABLE IF NOT EXISTS POWERS ("
            "power_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "power_name TEXT UNIQUE NOT NULL);");

    execute("CREATE TABLE IF NOT EXISTS TITLES ("
            "title_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "title_name TEXT UNIQUE NOT NULL);");

    execute("CREATE TABLE IF NOT EXISTS FINANCING_SOURCES ("
            "financing_id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "financing_name TEXT UNIQUE NOT NULL, "
            "short_name TEXT);");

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

    execute("CREATE TABLE IF NOT EXISTS LOAD ("
            "lecturer_id INTEGER, "
            "group_id INTEGER, "
            "discipline_id INTEGER, "
            "hours_id INTEGER, "
            "PRIMARY KEY (discipline_id, group_id), "
            "FOREIGN KEY(lecturer_id) REFERENCES LECTURER(lecturer_id), "
            "FOREIGN KEY(group_id) REFERENCES \"GROUP\"(group_id), "
            "FOREIGN KEY(discipline_id) REFERENCES DISCIPLINE(discipline_id), "
            "FOREIGN KEY(hours_id) REFERENCES HOURS(hours_id));");

    // Добавим дефолтные роли если их нет
    auto rolesCount = execute("SELECT count(*) as count FROM ROLE;");
    if (!rolesCount.isEmpty() && rolesCount[0]["count"].toInt() == 0) {
        execute("INSERT INTO ROLE (name, role_name) VALUES ('Администратор', 'Администратор'), ('Пользователь', 'Пользователь');");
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

QList<QVariantMap> SQLiteConnector::execute(QString query, const QList<QVariant> &args)
{
    QList<QVariantMap> results;
    sqlite3_stmt *stmt = nullptr;

    QByteArray utf8Query = query.toUtf8();

    int rc = sqlite3_prepare_v2(handler, utf8Query.constData(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        qDebug() << "SQL Param Execute Error:" << sqlite3_errmsg(handler) << "in query:" << query;
        return results;
    }

    for (int i = 0; i < args.size(); ++i) {
        int idx = i + 1;
        QVariant val = args[i];
        if (val.isNull()) {
            sqlite3_bind_null(stmt, idx);
        } else if (val.typeId() == QMetaType::Int || val.typeId() == QMetaType::UInt ||
                   val.typeId() == QMetaType::LongLong || val.typeId() == QMetaType::ULongLong) {
            sqlite3_bind_int64(stmt, idx, val.toLongLong());
        } else if (val.typeId() == QMetaType::Double) {
            sqlite3_bind_double(stmt, idx, val.toDouble());
        } else {
            QByteArray utf8 = val.toString().toUtf8();
            sqlite3_bind_text(stmt, idx, utf8.constData(), utf8.size(), SQLITE_TRANSIENT);
        }
    }

    int columnCount = sqlite3_column_count(stmt);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        QVariantMap row;
        for (int i = 0; i < columnCount; ++i) {
            QString colName = QString::fromUtf8(sqlite3_column_name(stmt, i));
            int type = sqlite3_column_type(stmt, i);
            if (type == SQLITE_INTEGER) {
                row[colName] = sqlite3_column_int64(stmt, i);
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

    sqlite3_finalize(stmt);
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

int SQLiteConnector::getOrCreateHours(double lectures, double seminars, double labs, double tests, double consult, double exam, double total, double review, double self_study)
{
    qDebug() << "[SQLiteConnector] getOrCreateHours:" << lectures << seminars << labs << tests << consult << exam << "Total:" << total << "Review:" << review << "SelfStudy:" << self_study;
    QString selectQuery = "SELECT hours_id FROM HOURS WHERE "
                          "ABS(lectures - ?) < 0.001 AND "
                          "ABS(seminars - ?) < 0.001 AND "
                          "ABS(labs - ?) < 0.001 AND "
                          "ABS(tests - ?) < 0.001 AND "
                          "ABS(consult - ?) < 0.001 AND "
                          "ABS(exam - ?) < 0.001 AND "
                          "ABS(total - ?) < 0.001 AND "
                          "ABS(review - ?) < 0.001 AND "
                          "ABS(self_study - ?) < 0.001;";
    
    QList<QVariant> args = {lectures, seminars, labs, tests, consult, exam, total, review, self_study};
    auto results = execute(selectQuery, args);
    
    if (!results.isEmpty()) {
        return results.first()["hours_id"].toInt();
    }
    
    QString insertQuery = "INSERT INTO HOURS (lectures, seminars, labs, tests, consult, exam, total, review, self_study) "
                          "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);";
    
    if (executeSafe(insertQuery, args)) {
        auto lastId = execute("SELECT last_insert_rowid() as id;");
        if (!lastId.isEmpty()) {
            return lastId.first()["id"].toInt();
        }
    }
    
    return -1;
}
