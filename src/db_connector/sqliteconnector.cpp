#include "sqliteconnector.h"
#include <QMetaType>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSet>
#include <tuple>

// Определяем путь пользовательской базы, открываем SQLite и подготавливаем схему.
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

    database = QSqlDatabase::addDatabase("QSQLITE", "nir6_client_connection");
    database.setDatabaseName(filePath);

    if (database.open()) {
        execute("PRAGMA journal_mode=WAL;");
        execute("PRAGMA synchronous=NORMAL;");
    }

    if (!database.isOpen()) {
        qWarning() << "Ошибка подключения к SQLite:" << database.lastError().text();
        return;
    }

    qDebug() << "Запускаю создание/обновление схемы...";
    this->createSchema();

    qDebug() << "Экземпляр Singleton готов к работе.";
}

// Закрываем дескриптор базы при завершении времени жизни singleton.
SQLiteConnector::~SQLiteConnector()
{
    database.close();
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
    if (!database.transaction()) {
        qWarning() << "Не удалось начать транзакцию создания схемы:" << database.lastError().text();
        return;
    }

    const auto create = [this](const QString &query) {
        if (!executeSafe(query)) {
            qWarning() << "Ошибка создания схемы:" << query;
            return false;
        }
        return true;
    };

    const auto columnsOf = [this](const QString &tableName) {
        QSet<QString> columns;
        const auto rows = execute("PRAGMA table_info(\"" + tableName + "\");");
        for (const auto &row : rows) {
            columns.insert(row.value("name").toString());
        }
        return columns;
    };

    const auto addColumn = [this, &columnsOf](const QString &tableName,
                                               const QString &columnName,
                                               const QString &definition) {
        if (columnsOf(tableName).contains(columnName)) {
            return true;
        }
        return executeSafe("ALTER TABLE \"" + tableName + "\" ADD COLUMN \"" +
                           columnName + "\" " + definition + ";");
    };

    const QStringList schema = {
        "CREATE TABLE IF NOT EXISTS ROLE ("
        "role_id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "name TEXT UNIQUE, student INTEGER DEFAULT 0, lecturer INTEGER DEFAULT 0, "
        "spec_main INTEGER DEFAULT 0, depart_main INTEGER DEFAULT 0, "
        "subdirector INTEGER DEFAULT 0, director INTEGER DEFAULT 0, role_name TEXT);",
        "CREATE TABLE IF NOT EXISTS \"USER\" ("
        "user_id INTEGER PRIMARY KEY AUTOINCREMENT, role INTEGER, name TEXT NOT NULL, "
        "surname TEXT NOT NULL, third_name TEXT, email TEXT NOT NULL UNIQUE, password TEXT NOT NULL, "
        "FOREIGN KEY(role) REFERENCES ROLE(role_id));",
        "CREATE TABLE IF NOT EXISTS DEPARTMENT ("
        "department_id INTEGER PRIMARY KEY, institute TEXT NOT NULL DEFAULT '', name TEXT NOT NULL);",
        "CREATE TABLE IF NOT EXISTS SPECIALISATION ("
        "specialisation_id INTEGER PRIMARY KEY AUTOINCREMENT, code TEXT NOT NULL UNIQUE, "
        "name TEXT NOT NULL, level INTEGER, standard_number TEXT, standard_year TEXT);",
        "CREATE TABLE IF NOT EXISTS LEARNING_FORM ("
        "lf_id INTEGER PRIMARY KEY AUTOINCREMENT, lf_name TEXT UNIQUE);",
        "CREATE TABLE IF NOT EXISTS EDUCATION_LEVEL ("
        "el_id INTEGER PRIMARY KEY, el_name TEXT NOT NULL UNIQUE);",
        "CREATE TABLE IF NOT EXISTS LEARNING_PLAN ("
        "lp_id INTEGER PRIMARY KEY AUTOINCREMENT, lp_year TEXT NOT NULL, learning_form INTEGER, "
        "specialisation INTEGER, last_update TEXT, filename TEXT, education_level INTEGER, "
        "FOREIGN KEY(education_level) REFERENCES EDUCATION_LEVEL(el_id), "
        "FOREIGN KEY(specialisation) REFERENCES SPECIALISATION(specialisation_id), "
        "FOREIGN KEY(learning_form) REFERENCES LEARNING_FORM(lf_id));",
        "CREATE TABLE IF NOT EXISTS HOURS ("
        "hours_id INTEGER PRIMARY KEY AUTOINCREMENT, lectures REAL DEFAULT 0, seminars REAL DEFAULT 0, "
        "labs REAL DEFAULT 0, tests REAL DEFAULT 0, consult REAL DEFAULT 0, exam REAL DEFAULT 0, "
        "total_hours REAL DEFAULT 0, total REAL DEFAULT 0, review REAL DEFAULT 0, self_study REAL DEFAULT 0);",
        "CREATE TABLE IF NOT EXISTS CONDITIONS ("
        "conditions_id INTEGER PRIMARY KEY AUTOINCREMENT, condition_name TEXT NOT NULL);",
        "CREATE TABLE IF NOT EXISTS FINANCING_SOURCES ("
        "financing_id INTEGER PRIMARY KEY AUTOINCREMENT, financing_name TEXT NOT NULL, short_name TEXT NOT NULL);",
        "CREATE TABLE IF NOT EXISTS POSTS ("
        "post_id INTEGER PRIMARY KEY AUTOINCREMENT, post_name TEXT NOT NULL, "
        "min_rate DECIMAL NOT NULL DEFAULT 0, max_rate DECIMAL NOT NULL DEFAULT 0);",
        "CREATE TABLE IF NOT EXISTS POWERS ("
        "power_id INTEGER PRIMARY KEY AUTOINCREMENT, power_name TEXT NOT NULL);",
        "CREATE TABLE IF NOT EXISTS TITLES ("
        "title_id INTEGER PRIMARY KEY AUTOINCREMENT, title_name TEXT NOT NULL);",
        "CREATE TABLE IF NOT EXISTS WORK_KIND ("
        "work_kind_id INTEGER PRIMARY KEY, work_kind_name TEXT NOT NULL UNIQUE);",
        "CREATE TABLE IF NOT EXISTS ATTEST_FORM ("
        "af_id INTEGER PRIMARY KEY AUTOINCREMENT, exam INTEGER DEFAULT 0, midterm INTEGER DEFAULT 0, "
        "dif_midterm INTEGER DEFAULT 0, course_work INTEGER DEFAULT 0, pract_work INTEGER DEFAULT 0, af_name TEXT);",
        "CREATE TABLE IF NOT EXISTS ATTEST_FORM_ITEM ("
        "afi_id INTEGER PRIMARY KEY AUTOINCREMENT, af_id INTEGER NOT NULL, work_kind_id INTEGER NOT NULL, "
        "UNIQUE(af_id, work_kind_id), FOREIGN KEY(af_id) REFERENCES ATTEST_FORM(af_id), "
        "FOREIGN KEY(work_kind_id) REFERENCES WORK_KIND(work_kind_id));",
        "CREATE TABLE IF NOT EXISTS DISCIPLINE ("
        "discipline_id INTEGER PRIMARY KEY AUTOINCREMENT, discipline_name TEXT NOT NULL, attest_form INTEGER, "
        "learning_plan INTEGER, hours INTEGER, course INTEGER, semester INTEGER, department_id INTEGER NOT NULL, "
        "FOREIGN KEY(attest_form) REFERENCES ATTEST_FORM(af_id), "
        "FOREIGN KEY(department_id) REFERENCES DEPARTMENT(department_id), "
        "FOREIGN KEY(hours) REFERENCES HOURS(hours_id), "
        "FOREIGN KEY(learning_plan) REFERENCES LEARNING_PLAN(lp_id));",
        "CREATE TABLE IF NOT EXISTS \"GROUP\" ("
        "group_id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL, learning_plan_id INTEGER, count INTEGER NOT NULL, "
        "FOREIGN KEY(learning_plan_id) REFERENCES LEARNING_PLAN(lp_id));",
        "CREATE TABLE IF NOT EXISTS STUDENTS_BY_GROUP ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, group_id INTEGER NOT NULL, course INTEGER NOT NULL, number INTEGER NOT NULL, "
        "FOREIGN KEY(group_id) REFERENCES \"GROUP\"(group_id));",
        "CREATE TABLE IF NOT EXISTS LECTURER ("
        "lecturer_id INTEGER PRIMARY KEY AUTOINCREMENT, user_id INTEGER NOT NULL, power_id INTEGER, post_id INTEGER, "
        "title_id INTEGER, stavka REAL, conditions_id INTEGER, department_id INTEGER, employment_date TEXT, "
        "unemployment_date TEXT, financing_id INTEGER, FOREIGN KEY(conditions_id) REFERENCES CONDITIONS(conditions_id), "
        "FOREIGN KEY(department_id) REFERENCES DEPARTMENT(department_id), "
        "FOREIGN KEY(financing_id) REFERENCES FINANCING_SOURCES(financing_id), "
        "FOREIGN KEY(post_id) REFERENCES POSTS(post_id), FOREIGN KEY(power_id) REFERENCES POWERS(power_id), "
        "FOREIGN KEY(title_id) REFERENCES TITLES(title_id), FOREIGN KEY(user_id) REFERENCES \"USER\"(user_id));",
        "CREATE TABLE IF NOT EXISTS LOAD ("
        "load_id INTEGER PRIMARY KEY AUTOINCREMENT, lecturer_id INTEGER NOT NULL, group_id INTEGER NOT NULL, "
        "discipline_id INTEGER NOT NULL, is_duplicate INTEGER DEFAULT 0, hours_id INTEGER, work_type TEXT, "
        "allocated_hours REAL, FOREIGN KEY(discipline_id) REFERENCES DISCIPLINE(discipline_id), "
        "FOREIGN KEY(group_id) REFERENCES \"GROUP\"(group_id), FOREIGN KEY(hours_id) REFERENCES HOURS(hours_id), "
        "FOREIGN KEY(lecturer_id) REFERENCES LECTURER(lecturer_id));"
    };

    for (const QString &query : schema) {
        if (!create(query)) {
            database.rollback();
            return;
        }
    }

    const QList<std::tuple<QString, QString, QString>> migrations = {
        {"ROLE", "role_name", "TEXT"},
        {"ROLE", "student", "INTEGER DEFAULT 0"},
        {"ROLE", "lecturer", "INTEGER DEFAULT 0"},
        {"ROLE", "spec_main", "INTEGER DEFAULT 0"},
        {"ROLE", "depart_main", "INTEGER DEFAULT 0"},
        {"ROLE", "subdirector", "INTEGER DEFAULT 0"},
        {"ROLE", "director", "INTEGER DEFAULT 0"},
        {"HOURS", "total_hours", "REAL DEFAULT 0"},
        {"HOURS", "total", "REAL DEFAULT 0"},
        {"HOURS", "review", "REAL DEFAULT 0"},
        {"HOURS", "self_study", "REAL DEFAULT 0"},
        {"LEARNING_PLAN", "last_update", "TEXT"},
        {"LEARNING_PLAN", "filename", "TEXT"},
        {"LEARNING_PLAN", "education_level", "INTEGER"}
    };
    for (const auto &[tableName, columnName, definition] : migrations) {
        if (!addColumn(tableName, columnName, definition)) {
            qWarning() << "Ошибка миграции колонки:" << tableName << columnName;
            database.rollback();
            return;
        }
    }

    if (!executeSafe("UPDATE ROLE SET role_name = name WHERE role_name IS NULL;") ||
        !executeSafe("INSERT INTO ROLE (name, role_name) "
                     "SELECT 'Администратор', 'Администратор' "
                     "WHERE NOT EXISTS (SELECT 1 FROM ROLE WHERE role_name = 'Администратор');") ||
        !executeSafe("INSERT INTO ROLE (name, role_name) "
                     "SELECT 'Пользователь', 'Пользователь' "
                     "WHERE NOT EXISTS (SELECT 1 FROM ROLE WHERE role_name = 'Пользователь');") ||
        !executeSafe("INSERT INTO LEARNING_FORM (lf_name) "
                     "SELECT 'Очная' WHERE NOT EXISTS (SELECT 1 FROM LEARNING_FORM WHERE lf_name = 'Очная');") ||
        !executeSafe("INSERT INTO LEARNING_FORM (lf_name) "
                     "SELECT 'Заочная' WHERE NOT EXISTS (SELECT 1 FROM LEARNING_FORM WHERE lf_name = 'Заочная');") ||
        !executeSafe("INSERT INTO LEARNING_FORM (lf_name) "
                     "SELECT 'Очно-заочная' WHERE NOT EXISTS (SELECT 1 FROM LEARNING_FORM WHERE lf_name = 'Очно-заочная');") ||
        !executeSafe("INSERT OR IGNORE INTO DEPARTMENT (department_id, institute, name) "
                     "VALUES (9999, '', 'Не указано');")) {
        qWarning() << "Ошибка заполнения базовых данных схемы";
        database.rollback();
        return;
    }

    if (!database.commit()) {
        qWarning() << "Не удалось зафиксировать создание схемы:" << database.lastError().text();
        database.rollback();
    }
}

QList<QVariantMap> SQLiteConnector::execute(QString query)
{
    QList<QVariantMap> results;
    if (!database.isOpen()) {
        qWarning() << "SQL query skipped: database is not open";
        return results;
    }

    QSqlQuery sqlQuery(database);
    if (!sqlQuery.exec(query)) {
        qWarning() << "SQL Error:" << sqlQuery.lastError().text() << "in query:" << query;
        return results;
    }

    while (sqlQuery.next()) {
        QVariantMap row;
        for (int i = 0; i < sqlQuery.record().count(); ++i) {
            row[sqlQuery.record().fieldName(i)] = sqlQuery.value(i);
        }
        results.append(row);
    }

    return results;
}

QList<QVariantMap> SQLiteConnector::execute(QString query, const QList<QVariant> &args)
{
    QList<QVariantMap> results;
    if (!database.isOpen()) {
        qWarning() << "Parameterized query skipped: database is not open";
        return results;
    }

    QSqlQuery sqlQuery(database);
    if (!sqlQuery.prepare(query)) {
        qWarning() << "SQL prepare error:" << sqlQuery.lastError().text() << "in query:" << query;
        return results;
    }

    for (const QVariant &arg : args) {
        sqlQuery.addBindValue(arg);
    }

    if (!sqlQuery.exec()) {
        qWarning() << "SQL execute error:" << sqlQuery.lastError().text() << "in query:" << query;
        return results;
    }

    while (sqlQuery.next()) {
        QVariantMap row;
        for (int i = 0; i < sqlQuery.record().count(); ++i) {
            row[sqlQuery.record().fieldName(i)] = sqlQuery.value(i);
        }
        results.append(row);
    }

    return results;
}

bool SQLiteConnector::executeSafe(QString query, const QList<QVariant> &args)
{
    if (!database.isOpen()) {
        qWarning() << "Safe SQL skipped: database is not open";
        return false;
    }

    QSqlQuery sqlQuery(database);
    if (!sqlQuery.prepare(query)) {
        qWarning() << "Safe SQL prepare error:" << sqlQuery.lastError().text() << "in query:" << query;
        return false;
    }

    for (const QVariant &arg : args) {
        sqlQuery.addBindValue(arg);
    }

    if (!sqlQuery.exec()) {
        qWarning() << "Safe SQL execute error:" << sqlQuery.lastError().text() << "in query:" << query;
        return false;
    }

    return true;
}

int SQLiteConnector::getOrCreateHours(double lectures, double seminars, double labs, double tests, double consult, double exam, double total, double review, double self_study)
{
    qDebug() << "[SQLiteConnector] getOrCreateHours:" << lectures << seminars << labs << tests << consult << exam << "Total:" << total << "Review:" << review << "SelfStudy:" << self_study;
    QString selectQuery = "SELECT hours_id FROM HOURS WHERE "
                          "lectures = ? AND "
                          "seminars = ? AND "
                          "labs = ? AND "
                          "tests = ? AND "
                          "consult = ? AND "
                          "exam = ? AND "
                          "total = ? AND "
                          "review = ? AND "
                          "self_study = ?;";
    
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
