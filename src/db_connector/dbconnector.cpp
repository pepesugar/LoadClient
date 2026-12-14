#include "dbconnector.h"
#include <QMetaType>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSet>
#include <array>
#include <cmath>
#include <tuple>

// Путь к базе, переопределённый для тестов (пустой — пользовательский путь).
static QString testDatabasePath;

void DbConnector::setDatabasePathForTests(const QString &path)
{
    testDatabasePath = path;
}

bool DbConnector::migrateLegacyDatabase(const QString &legacyFilePath, const QString &newFilePath)
{
    if (QFile::exists(newFilePath) || !QFile::exists(legacyFilePath))
        return false;

    const bool renamed = QFile::rename(legacyFilePath, newFilePath);
    const bool migrated = renamed || QFile::copy(legacyFilePath, newFilePath);
    if (!migrated) {
        qWarning() << "Не удалось перенести старую базу данных:" << legacyFilePath;
        return false;
    }
    // Файлы WAL/SHM принадлежат той же базе: переносим их вместе с основным файлом,
    // иначе SQLite может увидеть несогласованные данные.
    if (renamed) {
        for (const QString &suffix : {QStringLiteral("-wal"), QStringLiteral("-shm")}) {
            if (QFile::exists(legacyFilePath + suffix))
                QFile::rename(legacyFilePath + suffix, newFilePath + suffix);
        }
    }
    return true;
}

// Определяем путь пользовательской базы, открываем SQLite и подготавливаем схему.
DbConnector::DbConnector()
{
    // Определяем расположение локальной базы (или тестовый путь) и гарантируем каталог.
    QString dirPath;
    QString filePath;
    if (!testDatabasePath.isEmpty()) {
        filePath = testDatabasePath;
    } else {
        QString home = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        dirPath = home + "/LoadClient/";
        filePath = dirPath + "client_data.db";

        qDebug() << filePath;

        QDir dir;
        if (!dir.exists(dirPath))
        {
            qDebug() << "Директория отсутствует, создание";
            dir.mkpath(dirPath);
        }

        // Однократная миграция базы из каталога старого имени приложения.
        const QString legacyFilePath = home + "/nir6_client/client_data.db";
        if (migrateLegacyDatabase(legacyFilePath, filePath))
            qDebug() << "База данных перенесена в новый каталог:" << filePath;
    }

    // Создаём именованное Qt SQL-соединение и открываем локальный SQLite-файл.
    database = QSqlDatabase::addDatabase("QSQLITE", "loadclient_connection");
    database.setDatabaseName(filePath);

    // Настраиваем режим работы SQLite только после успешного открытия.
    if (database.open()) {
        execute("PRAGMA foreign_keys=ON;");
        execute("PRAGMA journal_mode=WAL;");
        execute("PRAGMA synchronous=NORMAL;");
    }

    if (!database.isOpen()) {
        qWarning() << "Ошибка подключения к SQLite:" << database.lastError().text();
        return;
    }

    // Инициализируем полную схему и применяем безопасные миграции старых баз.
    qDebug() << "Запускаю создание/обновление схемы...";
    this->createSchema();

    qDebug() << "Экземпляр Singleton готов к работе.";
}

// Закрываем дескриптор базы при завершении времени жизни singleton.
DbConnector::~DbConnector()
{
    database.close();
}

DbConnector* DbConnector::instance()
{
    static DbConnector inst;
    return &inst;
}

void DbConnector::updateBase()
{
    // Тут обновление БД с сервера
}

void DbConnector::createSchema()
{
    // Все изменения схемы выполняются атомарно: частично созданная база
    // не должна оставаться после ошибки DDL или заполнения справочников.
    if (!database.transaction()) {
        qWarning() << "Не удалось начать транзакцию создания схемы:" << database.lastError().text();
        return;
    }

    // Унифицированные помощники для DDL и проверки существующих колонок.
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

    // Полная схема предметной области. Порядок таблиц учитывает зависимости
    // внешних ключей и позволяет создать базу с нуля.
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
        "name TEXT NOT NULL, short_name TEXT NOT NULL DEFAULT '', level INTEGER, "
        "standard_number TEXT, standard_year TEXT);",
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
        "individual_classes REAL NOT NULL DEFAULT 0, total_hours REAL DEFAULT 0, total REAL DEFAULT 0, "
        "review REAL DEFAULT 0, self_study REAL DEFAULT 0);",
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
        "CREATE TABLE IF NOT EXISTS LOAD_PART ("
        "part_id INTEGER PRIMARY KEY AUTOINCREMENT, discipline_id INTEGER NOT NULL, group_id INTEGER NOT NULL, "
        "hours_id INTEGER NOT NULL, "
        "FOREIGN KEY(discipline_id) REFERENCES DISCIPLINE(discipline_id) ON DELETE CASCADE, "
        "FOREIGN KEY(group_id) REFERENCES \"GROUP\"(group_id) ON DELETE CASCADE, "
        "FOREIGN KEY(hours_id) REFERENCES HOURS(hours_id));",
        "CREATE TABLE IF NOT EXISTS LOAD ("
        "load_id INTEGER PRIMARY KEY AUTOINCREMENT, lecturer_id INTEGER NOT NULL, group_id INTEGER NOT NULL, "
        "discipline_id INTEGER NOT NULL, is_duplicate INTEGER DEFAULT 0, hours_id INTEGER, work_type TEXT, "
        "allocated_hours REAL, FOREIGN KEY(discipline_id) REFERENCES DISCIPLINE(discipline_id), "
        "FOREIGN KEY(group_id) REFERENCES \"GROUP\"(group_id), FOREIGN KEY(hours_id) REFERENCES HOURS(hours_id), "
        "FOREIGN KEY(lecturer_id) REFERENCES LECTURER(lecturer_id));"
        ,
        "CREATE TABLE IF NOT EXISTS LOAD_BUNDLE ("
        "bundle_id INTEGER PRIMARY KEY AUTOINCREMENT, is_expanded INTEGER NOT NULL DEFAULT 0);",
        "CREATE TABLE IF NOT EXISTS LOAD_BUNDLE_ITEM ("
        "bundle_id INTEGER NOT NULL, discipline_id INTEGER NOT NULL, group_id INTEGER NOT NULL, "
        "part_id INTEGER, "
        "PRIMARY KEY(bundle_id, discipline_id, group_id, part_id), "
        "FOREIGN KEY(bundle_id) REFERENCES LOAD_BUNDLE(bundle_id) ON DELETE CASCADE, "
        "FOREIGN KEY(discipline_id) REFERENCES DISCIPLINE(discipline_id) ON DELETE CASCADE, "
        "FOREIGN KEY(group_id) REFERENCES \"GROUP\"(group_id) ON DELETE CASCADE, "
        "FOREIGN KEY(part_id) REFERENCES LOAD_PART(part_id) ON DELETE CASCADE);",
        "CREATE TABLE IF NOT EXISTS DISCIPLINE_CATALOG ("
        "discipline_id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "discipline_name TEXT NOT NULL, identity_key TEXT NOT NULL UNIQUE);",
        "CREATE TABLE IF NOT EXISTS PLAN_DISCIPLINE ("
        "plan_discipline_id INTEGER PRIMARY KEY AUTOINCREMENT, discipline_id INTEGER NOT NULL, "
        "learning_plan_id INTEGER NOT NULL, attest_form INTEGER NOT NULL, hours INTEGER NOT NULL, "
        "course INTEGER NOT NULL CHECK(course BETWEEN 1 AND 6), "
        "semester INTEGER NOT NULL CHECK(semester BETWEEN 1 AND 12), department_id INTEGER NOT NULL, "
        "UNIQUE(discipline_id, learning_plan_id, course, semester), "
        "FOREIGN KEY(discipline_id) REFERENCES DISCIPLINE_CATALOG(discipline_id) ON DELETE RESTRICT, "
        "FOREIGN KEY(learning_plan_id) REFERENCES LEARNING_PLAN(lp_id) ON DELETE RESTRICT, "
        "FOREIGN KEY(attest_form) REFERENCES ATTEST_FORM(af_id) ON DELETE RESTRICT, "
        "FOREIGN KEY(hours) REFERENCES HOURS(hours_id) ON DELETE RESTRICT, "
        "FOREIGN KEY(department_id) REFERENCES DEPARTMENT(department_id) ON DELETE RESTRICT);",
        "CREATE TABLE IF NOT EXISTS LESSON_TYPE ("
        "lesson_type_id INTEGER PRIMARY KEY AUTOINCREMENT, lesson_type_name TEXT NOT NULL UNIQUE);",
        "CREATE TABLE IF NOT EXISTS LOAD_STREAM ("
        "stream_id INTEGER PRIMARY KEY AUTOINCREMENT, learning_plan_id INTEGER, lecturer_id INTEGER, "
        "name TEXT NOT NULL DEFAULT '', is_expanded INTEGER NOT NULL DEFAULT 0, "
        "FOREIGN KEY(learning_plan_id) REFERENCES LEARNING_PLAN(lp_id) ON DELETE RESTRICT, "
        "FOREIGN KEY(lecturer_id) REFERENCES LECTURER(lecturer_id) ON DELETE RESTRICT);",
        "CREATE TABLE IF NOT EXISTS LOAD_STREAM_DISCIPLINE ("
        "stream_id INTEGER NOT NULL, discipline_id INTEGER NOT NULL, "
        "PRIMARY KEY(stream_id, discipline_id), "
        "FOREIGN KEY(stream_id) REFERENCES LOAD_STREAM(stream_id) ON DELETE CASCADE, "
        "FOREIGN KEY(discipline_id) REFERENCES DISCIPLINE(discipline_id) ON DELETE RESTRICT);",
        "CREATE TABLE IF NOT EXISTS LOAD_STREAM_GROUP ("
        "stream_id INTEGER NOT NULL, group_id INTEGER NOT NULL, PRIMARY KEY(stream_id, group_id), "
        "FOREIGN KEY(stream_id) REFERENCES LOAD_STREAM(stream_id) ON DELETE CASCADE, "
        "FOREIGN KEY(group_id) REFERENCES \"GROUP\"(group_id) ON DELETE RESTRICT);",
        "CREATE TABLE IF NOT EXISTS LOAD_ASSIGNMENT ("
        "assignment_id INTEGER PRIMARY KEY AUTOINCREMENT, stream_id INTEGER NOT NULL, "
        "discipline_id INTEGER NOT NULL, lecturer_id INTEGER NOT NULL, lesson_type_id INTEGER NOT NULL, "
        "hours_id INTEGER NOT NULL, share REAL NOT NULL CHECK(share > 0 AND share <= 1), "
        "allocated_hours REAL NOT NULL CHECK(allocated_hours >= 0), "
        "FOREIGN KEY(stream_id) REFERENCES LOAD_STREAM(stream_id) ON DELETE RESTRICT, "
        "FOREIGN KEY(discipline_id) REFERENCES DISCIPLINE_CATALOG(discipline_id) ON DELETE RESTRICT, "
        "FOREIGN KEY(lecturer_id) REFERENCES LECTURER(lecturer_id) ON DELETE RESTRICT, "
        "FOREIGN KEY(lesson_type_id) REFERENCES LESSON_TYPE(lesson_type_id) ON DELETE RESTRICT, "
        "FOREIGN KEY(hours_id) REFERENCES HOURS(hours_id) ON DELETE RESTRICT);",
        "CREATE TABLE IF NOT EXISTS LOAD_ASSIGNMENT_GROUP ("
        "assignment_id INTEGER NOT NULL, group_id INTEGER NOT NULL, share REAL NOT NULL "
        "CHECK(share > 0 AND share <= 1), allocated_hours REAL NOT NULL CHECK(allocated_hours >= 0), "
        "PRIMARY KEY(assignment_id, group_id), "
        "FOREIGN KEY(assignment_id) REFERENCES LOAD_ASSIGNMENT(assignment_id) ON DELETE CASCADE, "
        "FOREIGN KEY(group_id) REFERENCES \"GROUP\"(group_id) ON DELETE RESTRICT);"
    };

    // Создаём отсутствующие таблицы; IF NOT EXISTS сохраняет данные старой базы.
    for (const QString &query : schema) {
        if (!create(query)) {
            database.rollback();
            return;
        }

    }

    if (!addColumn("SPECIALISATION", "short_name", "TEXT NOT NULL DEFAULT ''")) {
        database.rollback();
        return;
    }

    // Расширяем таблицы, созданные предыдущими версиями, без пересоздания
    // и удаления пользовательских данных.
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
        {"HOURS", "individual_classes", "REAL NOT NULL DEFAULT 0"},
        {"LEARNING_PLAN", "last_update", "TEXT"},
        {"LEARNING_PLAN", "filename", "TEXT"},
        {"LEARNING_PLAN", "education_level", "INTEGER"},
        {"LEARNING_PLAN", "content_hash", "TEXT"},
        {"LEARNING_PLAN", "logical_plan_id", "INTEGER"},
        {"LEARNING_PLAN", "version_no", "INTEGER DEFAULT 1"},
        {"LEARNING_PLAN", "is_current", "INTEGER NOT NULL DEFAULT 1"}
    };
    for (const auto &[tableName, columnName, definition] : migrations) {
        if (!addColumn(tableName, columnName, definition)) {
            qWarning() << "Ошибка миграции колонки:" << tableName << columnName;
            database.rollback();
            return;
        }

    }

    if (!addColumn("LOAD_STREAM", "is_expanded", "INTEGER NOT NULL DEFAULT 0") ||
        !addColumn("LOAD_STREAM", "lecturer_id", "INTEGER") ||
        !addColumn("LOAD_STREAM", "name", "TEXT NOT NULL DEFAULT ''")) {
        qWarning() << "Ошибка миграции потоков";
        database.rollback();
        return;
    }

    // Запись LOAD относится либо к исходной строке пары «дисциплина × группа»
    // (part_id IS NULL), либо к одному из её дубликатов.
    if (!addColumn("LOAD", "part_id", "INTEGER REFERENCES LOAD_PART(part_id) ON DELETE CASCADE")) {
        qWarning() << "Ошибка миграции колонки LOAD.part_id";
        database.rollback();
        return;
    }

    // В объединение можно включать отдельные дубликаты строк: колонка part_id в LOAD_BUNDLE_ITEM.
    // Старая таблица содержала UNIQUE(discipline_id, group_id), который SQLite не даёт удалить
    // на месте, поэтому таблица пересоздаётся с копированием данных.
    if (!columnsOf("LOAD_BUNDLE_ITEM").contains("part_id")) {
        if (!executeSafe("ALTER TABLE LOAD_BUNDLE_ITEM RENAME TO LOAD_BUNDLE_ITEM_OLD;") ||
            !executeSafe("CREATE TABLE LOAD_BUNDLE_ITEM ("
                         "bundle_id INTEGER NOT NULL, discipline_id INTEGER NOT NULL, group_id INTEGER NOT NULL, "
                         "part_id INTEGER, PRIMARY KEY(bundle_id, discipline_id, group_id, part_id), "
                         "FOREIGN KEY(bundle_id) REFERENCES LOAD_BUNDLE(bundle_id) ON DELETE CASCADE, "
                         "FOREIGN KEY(discipline_id) REFERENCES DISCIPLINE(discipline_id) ON DELETE CASCADE, "
                         "FOREIGN KEY(group_id) REFERENCES \"GROUP\"(group_id) ON DELETE CASCADE, "
                         "FOREIGN KEY(part_id) REFERENCES LOAD_PART(part_id) ON DELETE CASCADE);") ||
            !executeSafe("INSERT INTO LOAD_BUNDLE_ITEM (bundle_id, discipline_id, group_id) "
                         "SELECT bundle_id, discipline_id, group_id FROM LOAD_BUNDLE_ITEM_OLD;") ||
            !executeSafe("DROP TABLE LOAD_BUNDLE_ITEM_OLD;")) {
            qWarning() << "Ошибка миграции LOAD_BUNDLE_ITEM";
            database.rollback();
            return;
        }
    }
    // Уникальность: исходная строка пары и каждый дубликат входят не более чем в одно объединение.
    if (!executeSafe("CREATE UNIQUE INDEX IF NOT EXISTS uq_load_bundle_item_pair "
                     "ON LOAD_BUNDLE_ITEM(discipline_id, group_id) WHERE part_id IS NULL;") ||
        !executeSafe("CREATE UNIQUE INDEX IF NOT EXISTS uq_load_bundle_item_part "
                     "ON LOAD_BUNDLE_ITEM(discipline_id, group_id, part_id) WHERE part_id IS NOT NULL;")) {
        qWarning() << "Ошибка создания индексов LOAD_BUNDLE_ITEM";
        database.rollback();
        return;
    }

    // Заполняем обязательные начальные значения только при их отсутствии.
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
                     "VALUES (9999, '', 'Не указано');") ||
        !executeSafe("INSERT OR IGNORE INTO LESSON_TYPE (lesson_type_id, lesson_type_name) "
                     "VALUES (1, 'Обычное занятие');")) {
        qWarning() << "Ошибка заполнения базовых данных схемы";
        database.rollback();
        return;
    }

    if (!database.commit()) {
        qWarning() << "Не удалось зафиксировать создание схемы:" << database.lastError().text();
        database.rollback();
    }
}

int DbConnector::createLectureStream(int lecturerId, const QString &name,
                                     const QList<int> &groupIds, const QList<int> &disciplineIds)
{
    if (lecturerId <= 0 || groupIds.isEmpty() || disciplineIds.isEmpty()) return -1;
    for (int disciplineId : disciplineIds) {
        if (execute("SELECT d.discipline_id FROM DISCIPLINE d "
                    "JOIN HOURS h ON h.hours_id = d.hours "
                    "WHERE d.discipline_id = ? AND h.lectures > 0;", {disciplineId}).isEmpty()) {
            qWarning() << "В поток можно добавить только дисциплину с лекционными часами:" << disciplineId;
            return -1;
        }
        for (int groupId : groupIds) {
            if (!execute("SELECT 1 FROM LOAD_STREAM_GROUP lsg "
                         "JOIN LOAD_STREAM_DISCIPLINE lsd ON lsd.stream_id = lsg.stream_id "
                         "WHERE lsg.group_id = ? AND lsd.discipline_id = ?;",
                         {groupId, disciplineId}).isEmpty()) {
                qWarning() << "Группа и дисциплина уже входят в поток:" << groupId << disciplineId;
                return -1;
            }
        }
    }
    if (!database.transaction()) return -1;

    auto firstGroupPlan = execute(
        "SELECT learning_plan_id FROM \"GROUP\" WHERE group_id = ?;", {groupIds.first()});
    const QVariant learningPlanId = firstGroupPlan.isEmpty()
        ? QVariant()
        : firstGroupPlan.first()["learning_plan_id"];
    if (!executeSafe("INSERT INTO LOAD_STREAM (learning_plan_id, lecturer_id, name) VALUES (?, ?, ?);",
                     {learningPlanId, lecturerId, name})) {
        database.rollback();
        return -1;
    }

    auto streamIdRows = execute("SELECT last_insert_rowid() AS stream_id;");
    if (streamIdRows.isEmpty()) {
        database.rollback();
        return -1;
    }
    const int streamId = streamIdRows.first()["stream_id"].toInt();
    for (int groupId : groupIds) {
        if (!executeSafe("INSERT INTO LOAD_STREAM_GROUP (stream_id, group_id) VALUES (?, ?);",
                         {streamId, groupId})) {
            database.rollback();
            return -1;
        }
    }
    for (int disciplineId : disciplineIds) {
        if (!executeSafe("INSERT INTO LOAD_STREAM_DISCIPLINE (stream_id, discipline_id) VALUES (?, ?);",
                         {streamId, disciplineId})) {
            database.rollback();
            return -1;
        }
    }
    if (!database.commit()) {
        database.rollback();
        return -1;
    }
    return streamId;
}

bool DbConnector::deleteLectureStream(int streamId)
{
    return streamId > 0 &&
           executeSafe("DELETE FROM LOAD_STREAM WHERE stream_id = ?;", {streamId});
}

// Переключаем поток между слитым представлением (0) и размножением на отдельные
// строки-подлекции по группам (1). Состояние сохраняется в БД между сессиями.
bool DbConnector::setStreamExpanded(int streamId, bool expanded)
{
    return streamId > 0 &&
           executeSafe("UPDATE LOAD_STREAM SET is_expanded = ? WHERE stream_id = ?;",
                       {expanded ? 1 : 0, streamId});
}

// ---------------------------------------------------------------
// Объединение строк общей нагрузки (LOAD_BUNDLE)
// ---------------------------------------------------------------

namespace {

// Погрешность сравнения часов при объединении строк.
constexpr double kBundleHoursEps = 1e-6;

// Часы строки объединения: у дубликата — его LOAD_PART, у исходной строки пары — часы
// плана дисциплины минус часы всех её дубликатов. false — строку не удалось определить.
bool bundleItemHours(DbConnector &db, const BundleItemRef &item, WorkHours *hours)
{
    if (!hours) return false;
    *hours = WorkHours{};

    QVariantMap source;
    if (item.partId > 0) {
        const auto rows = db.execute(
            "SELECT h.lectures, h.seminars, h.labs, h.tests, h.consult, h.exam "
            "FROM LOAD_PART p JOIN HOURS h ON p.hours_id = h.hours_id WHERE p.part_id = ?;",
            {item.partId});
        if (rows.isEmpty()) return false;
        source = rows.first();
    } else {
        const auto rows = db.execute(
            "SELECT h.lectures, h.seminars, h.labs, h.tests, h.consult, h.exam "
            "FROM DISCIPLINE d JOIN HOURS h ON d.hours = h.hours_id WHERE d.discipline_id = ?;",
            {item.disciplineId});
        if (rows.isEmpty()) return false;
        source = rows.first();

        // Из плановых часов вычитаем вынесенные в дубликаты: исходная строка показывает остаток.
        const auto parts = db.execute(
            "SELECT h.lectures, h.seminars, h.labs, h.tests, h.consult, h.exam "
            "FROM LOAD_PART p JOIN HOURS h ON p.hours_id = h.hours_id "
            "WHERE p.discipline_id = ? AND p.group_id = ?;",
            {item.disciplineId, item.groupId});
        for (const auto &part : parts) {
            source["lectures"] = source["lectures"].toDouble() - part["lectures"].toDouble();
            source["seminars"] = source["seminars"].toDouble() - part["seminars"].toDouble();
            source["labs"] = source["labs"].toDouble() - part["labs"].toDouble();
            source["tests"] = source["tests"].toDouble() - part["tests"].toDouble();
            source["consult"] = source["consult"].toDouble() - part["consult"].toDouble();
            source["exam"] = source["exam"].toDouble() - part["exam"].toDouble();
        }
    }

    hours->lectures = source["lectures"].toDouble();
    hours->seminars = source["seminars"].toDouble();
    hours->labs = source["labs"].toDouble();
    hours->tests = source["tests"].toDouble();
    hours->consult = source["consult"].toDouble();
    hours->exam = source["exam"].toDouble();
    return true;
}

// Совпадают ли все шесть видов часов (с погрешностью вещественной арифметики).
bool sameWorkHours(const WorkHours &a, const WorkHours &b)
{
    const auto equal = [](double x, double y) { return std::abs(x - y) <= kBundleHoursEps; };
    return equal(a.lectures, b.lectures) && equal(a.seminars, b.seminars) &&
           equal(a.labs, b.labs) && equal(a.tests, b.tests) &&
           equal(a.consult, b.consult) && equal(a.exam, b.exam);
}

} // namespace

// Создаём объединение из строк общей нагрузки: проверяем валидность
// (минимум две строки, одинаковые курс и семестр, строки свободны),
// чистим «осиротевшие» объединения и пишем LOAD_BUNDLE + LOAD_BUNDLE_ITEM.
int DbConnector::createBundle(const QList<BundleItemRef> &items, QString *errorText)
{
    if (errorText) errorText->clear();
    if (items.size() < 2) {
        if (errorText) *errorText = QStringLiteral("Для объединения нужно выбрать минимум две строки.");
        return 0;
    }
    if (!database.transaction()) {
        if (errorText) *errorText = QStringLiteral("Не удалось начать транзакцию: %1.")
                                         .arg(database.lastError().text());
        return 0;
    }

    // Откат транзакции и запись причины отказа.
    auto fail = [this, errorText](const QString &message) {
        database.rollback();
        if (errorText) *errorText = message;
        return 0;
    };

    // Удаляем объединения, оставшиеся без строк (например, после удаления
    // дисциплин или групп): их элементы чистятся каскадом вместе с ними.
    if (!executeSafe("DELETE FROM LOAD_BUNDLE WHERE bundle_id NOT IN "
                     "(SELECT bundle_id FROM LOAD_BUNDLE_ITEM GROUP BY bundle_id HAVING COUNT(*) >= 2);"))
        return fail(QStringLiteral("Не удалось очистить пустые объединения: %1.")
                        .arg(database.lastError().text()));

    // Курс и семестр должны совпадать у всех объединяемых строк.
    int course = 0, semester = 0;
    bool hasReference = false;
    for (const auto &item : items) {
        auto info = execute("SELECT course, semester FROM DISCIPLINE WHERE discipline_id = ?;",
                            {item.disciplineId});
        if (info.isEmpty())
            return fail(QStringLiteral("Дисциплина не найдена."));
        const int rowCourse = info.first()["course"].toInt();
        const int rowSemester = info.first()["semester"].toInt();
        if (!hasReference) {
            course = rowCourse;
            semester = rowSemester;
            hasReference = true;
        } else if (rowCourse != course || rowSemester != semester) {
            return fail(QStringLiteral("Все объединяемые строки должны иметь одинаковые курс и семестр."));
        }
    }

    // Объединять можно только строки с одинаковыми часами: общая строка показывает
    // часы каждой объединённой строки.
    WorkHours referenceHours;
    bool hasReferenceHours = false;
    for (const auto &item : items) {
        WorkHours hours;
        if (!bundleItemHours(*this, item, &hours))
            return fail(QStringLiteral("Строка нагрузки не найдена. Обновите таблицу."));
        if (!hasReferenceHours) {
            referenceHours = hours;
            hasReferenceHours = true;
        } else if (!sameWorkHours(hours, referenceHours)) {
            return fail(QStringLiteral("Объединять можно только строки с одинаковыми часами."));
        }
    }

    // Строка (исходная или конкретный дубликат) не должна уже входить в другое объединение.
    for (const auto &item : items) {
        const bool busy = item.partId == 0
            ? !execute("SELECT 1 FROM LOAD_BUNDLE_ITEM WHERE discipline_id = ? AND group_id = ? "
                       "AND part_id IS NULL;", {item.disciplineId, item.groupId}).isEmpty()
            : !execute("SELECT 1 FROM LOAD_BUNDLE_ITEM WHERE discipline_id = ? AND group_id = ? "
                       "AND part_id = ?;", {item.disciplineId, item.groupId, item.partId}).isEmpty();
        if (busy)
            return fail(QStringLiteral("Строка уже входит в другое объединение."));
    }

    if (!executeSafe("INSERT INTO LOAD_BUNDLE (is_expanded) VALUES (0);"))
        return fail(QStringLiteral("Не удалось создать объединение: %1.")
                        .arg(database.lastError().text()));

    auto idRows = execute("SELECT last_insert_rowid() AS bundle_id;");
    if (idRows.isEmpty())
        return fail(QStringLiteral("Не удалось создать объединение: %1.")
                        .arg(database.lastError().text()));
    const int bundleId = idRows.first()["bundle_id"].toInt();

    for (const auto &item : items) {
        if (!executeSafe("INSERT INTO LOAD_BUNDLE_ITEM (bundle_id, discipline_id, group_id, part_id) "
                         "VALUES (?, ?, ?, ?);",
                         {bundleId, item.disciplineId, item.groupId,
                          item.partId > 0 ? QVariant(item.partId) : QVariant()}))
            return fail(QStringLiteral("Не удалось добавить строку в объединение: %1.")
                            .arg(database.lastError().text()));
    }

    if (!database.commit())
        return fail(QStringLiteral("Не удалось зафиксировать транзакцию: %1.")
                        .arg(database.lastError().text()));
    return bundleId;
}

// Снимаем объединение совсем: строки возвращаются в обычное состояние.
bool DbConnector::deleteBundle(int bundleId)
{
    return bundleId > 0 &&
           executeSafe("DELETE FROM LOAD_BUNDLE WHERE bundle_id = ?;", {bundleId});
}

// Переключаем объединение между свёрнутым (0) и развёрнутым (1) представлением.
bool DbConnector::setBundleExpanded(int bundleId, bool expanded)
{
    return bundleId > 0 &&
           executeSafe("UPDATE LOAD_BUNDLE SET is_expanded = ? WHERE bundle_id = ?;",
                       {expanded ? 1 : 0, bundleId});
}

// Назначаем преподавателя сразу всем строкам объединения: перезаписываем LOAD
// по включённым строкам (исходным парам и дубликатам), часы берём из плана или LOAD_PART.
bool DbConnector::setBundleLecturer(int bundleId, int lecturerId)
{
    if (bundleId <= 0) return false;
    if (!database.transaction()) return false;

    auto items = execute("SELECT bi.discipline_id, bi.group_id, bi.part_id, "
                         "CASE WHEN bi.part_id IS NULL THEN d.hours ELSE p.hours_id END AS hours_id "
                         "FROM LOAD_BUNDLE_ITEM bi "
                         "JOIN DISCIPLINE d ON d.discipline_id = bi.discipline_id "
                         "LEFT JOIN LOAD_PART p ON p.part_id = bi.part_id "
                         "WHERE bi.bundle_id = ?;", {bundleId});
    if (items.isEmpty()) {
        database.rollback();
        return false;
    }
    for (const auto &item : items) {
        const int partId = item["part_id"].toInt();
        if (!executeSafe(partId > 0
                             ? "DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ? AND part_id = ?;"
                             : "DELETE FROM LOAD WHERE discipline_id = ? AND group_id = ? AND part_id IS NULL;",
                         partId > 0 ? QList<QVariant>{item["discipline_id"], item["group_id"], partId}
                                    : QList<QVariant>{item["discipline_id"], item["group_id"]})) {
            database.rollback();
            return false;
        }
        if (lecturerId > 0) {
            const bool inserted = partId > 0
                ? executeSafe("INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id, part_id) "
                              "VALUES (?, ?, ?, ?, ?);",
                              {lecturerId, item["group_id"], item["discipline_id"], item["hours_id"], partId})
                : executeSafe("INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id) "
                              "VALUES (?, ?, ?, ?);",
                              {lecturerId, item["group_id"], item["discipline_id"], item["hours_id"]});
            if (!inserted) {
                database.rollback();
                return false;
            }
        }
    }
    if (!database.commit()) {
        database.rollback();
        return false;
    }
    return true;
}

namespace {

// Значения шести видов часов в едином порядке — для арифметики и проверок.
std::array<double, 6> hoursToArray(const WorkHours &hours)
{
    return {hours.lectures, hours.seminars, hours.labs, hours.tests, hours.consult, hours.exam};
}

// Часы шести видов из строки запроса с колонками таблицы HOURS.
WorkHours hoursFromRow(const QVariantMap &row)
{
    WorkHours hours;
    hours.lectures = row.value("lectures").toDouble();
    hours.seminars = row.value("seminars").toDouble();
    hours.labs = row.value("labs").toDouble();
    hours.tests = row.value("tests").toDouble();
    hours.consult = row.value("consult").toDouble();
    hours.exam = row.value("exam").toDouble();
    return hours;
}

// Выборка шести видов часов с псевдонимами колонок HOURS.
const char *kHoursColumns = "h.lectures, h.seminars, h.labs, h.tests, h.consult, h.exam ";

} // namespace

int DbConnector::createLoadPart(int disciplineId, int groupId, int sourcePartId,
                                const WorkHours &taken, QString *errorText)
{
    if (errorText) errorText->clear();
    if (disciplineId <= 0 || groupId <= 0 || sourcePartId < 0) {
        if (errorText) *errorText = "Не удалось определить строку нагрузки.";
        return 0;
    }
    if (!database.transaction()) return 0;

    const auto fail = [this, errorText](const QString &message) {
        database.rollback();
        if (errorText) *errorText = message;
        return 0;
    };

    // Часы строки, из которой выносим: у дубликата — его собственные часы,
    // у исходной строки — план дисциплины минус часы всех её дубликатов.
    const auto sourceRows = sourcePartId > 0
        ? execute(QString("SELECT %1FROM LOAD_PART p JOIN HOURS h ON p.hours_id = h.hours_id "
                          "WHERE p.part_id = ?;").arg(kHoursColumns), {sourcePartId})
        : execute(QString("SELECT %1FROM DISCIPLINE d JOIN HOURS h ON d.hours = h.hours_id "
                          "WHERE d.discipline_id = ?;").arg(kHoursColumns), {disciplineId});
    if (sourceRows.isEmpty()) return fail("Строка нагрузки не найдена. Обновите таблицу.");

    std::array<double, 6> source = hoursToArray(hoursFromRow(sourceRows.first()));
    if (sourcePartId == 0) {
        const auto parts = execute(
            QString("SELECT %1FROM LOAD_PART p JOIN HOURS h ON p.hours_id = h.hours_id "
                    "WHERE p.discipline_id = ? AND p.group_id = ?;").arg(kHoursColumns),
            {disciplineId, groupId});
        for (const auto &part : parts) {
            const std::array<double, 6> partHours = hoursToArray(hoursFromRow(part));
            for (int i = 0; i < 6; ++i) source[i] -= partHours[i];
        }
    }

    // Выносимые часы: неотрицательные и не больше часов строки; в новой строке
    // что-то должно быть, а в исходной — остаться.
    const double eps = 1e-6;
    const std::array<double, 6> takenValues = hoursToArray(taken);
    std::array<double, 6> left{};
    double takenSum = 0.0;
    double leftSum = 0.0;
    for (int i = 0; i < 6; ++i) {
        if (takenValues[i] < -eps || takenValues[i] > source[i] + eps)
            return fail("Выносимые часы не могут быть больше часов строки.");
        takenSum += takenValues[i];
        left[i] = source[i] - takenValues[i] < eps ? 0.0 : source[i] - takenValues[i];
        leftSum += left[i];
    }
    if (takenSum <= eps) return fail("Выберите часы, которые нужно вынести в новую строку.");
    if (leftSum <= eps) return fail("В строке должен остаться хотя бы один час.");

    const int takenHoursId = getOrCreateHours(taken.lectures, taken.seminars, taken.labs,
                                              taken.tests, taken.consult, taken.exam);
    if (takenHoursId <= 0) return fail("Не удалось сохранить часы новой строки.");

    // Если источником был дубликат, он уменьшается на вынесенные часы.
    if (sourcePartId > 0) {
        const int leftHoursId = getOrCreateHours(left[0], left[1], left[2], left[3], left[4], left[5]);
        if (leftHoursId <= 0 ||
            !executeSafe("UPDATE LOAD_PART SET hours_id = ? WHERE part_id = ?;", {leftHoursId, sourcePartId})) {
            return fail("Не удалось изменить часы строки.");
        }
    }

    if (!executeSafe("INSERT INTO LOAD_PART (discipline_id, group_id, hours_id) VALUES (?, ?, ?);",
                     {disciplineId, groupId, takenHoursId})) {
        return fail("Не удалось создать новую строку нагрузки.");
    }
    const auto inserted = execute("SELECT last_insert_rowid() AS part_id;");
    if (inserted.isEmpty() || !database.commit())
        return fail("Не удалось сохранить изменения.");
    return inserted.first()["part_id"].toInt();
}

bool DbConnector::deleteLoadPart(int partId)
{
    // Запись LOAD дубликата удаляется вместе с ним по внешнему ключу.
    return partId > 0 && executeSafe("DELETE FROM LOAD_PART WHERE part_id = ?;", {partId});
}

QList<QVariantMap> DbConnector::execute(QString query)
{
    // Выполняем SQL без параметров и преобразуем строки результата
    // в совместимый с существующим кодом формат QVariantMap.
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

QList<QVariantMap> DbConnector::execute(QString query, const QList<QVariant> &args)
{
    // Готовим параметризованный запрос и связываем значения через Qt SQL,
    // не допуская конкатенации пользовательских данных с SQL-строкой.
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

bool DbConnector::executeSafe(QString query, const QList<QVariant> &args)
{
    // Выполняем команды изменения данных и явно возвращаем признак ошибки.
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

int DbConnector::getOrCreateHours(double lectures, double seminars, double labs, double tests, double consult, double exam, double total, double review, double self_study, double individualClasses)
{
    // Повторно используем идентификатор одинакового набора часов, чтобы
    // импорт учебных планов не создавал дубли в HOURS.
    const double totalHours = lectures + seminars + labs + tests + consult + exam
                            + review + self_study + individualClasses;
    qDebug() << "[DbConnector] getOrCreateHours:" << lectures << seminars << labs << tests << consult << exam
             << "Total:" << total << "Calculated total:" << totalHours
             << "Review:" << review << "SelfStudy:" << self_study;
    QString selectQuery = "SELECT hours_id FROM HOURS WHERE "
                          "ABS(lectures - ?) < 0.0001 AND ABS(seminars - ?) < 0.0001 AND "
                          "ABS(labs - ?) < 0.0001 AND ABS(tests - ?) < 0.0001 AND "
                          "ABS(consult - ?) < 0.0001 AND ABS(exam - ?) < 0.0001 AND "
                          "ABS(total - ?) < 0.0001 AND ABS(total_hours - ?) < 0.0001 AND "
                          "ABS(review - ?) < 0.0001 AND ABS(self_study - ?) < 0.0001 AND "
                          "ABS(individual_classes - ?) < 0.0001;";

    QList<QVariant> args = {
        lectures, seminars, labs, tests, consult, exam, total, totalHours,
        review, self_study, individualClasses
    };
    auto results = execute(selectQuery, args);
    
    if (!results.isEmpty()) {
        return results.first()["hours_id"].toInt();
    }
    
    QString insertQuery = "INSERT INTO HOURS "
                          "(lectures, seminars, labs, tests, consult, exam, total, total_hours, "
                          "review, self_study, individual_classes) "
                          "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";
    
    if (executeSafe(insertQuery, args)) {
        auto lastId = execute("SELECT last_insert_rowid() as id;");
        if (!lastId.isEmpty()) {
            return lastId.first()["id"].toInt();
        }
    }
    
    return -1;
}
