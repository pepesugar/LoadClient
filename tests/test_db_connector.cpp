#include <QStringList>
#include <QTemporaryDir>
#include "dbconnector.h"
#include "testutil.h"

// Набор тестов схемы DbConnector: подменяем путь базы во временный каталог,
// проверяем автосоздание схемы, ключевые таблицы и включённый foreign_keys.
int runSchemaTests()
{
    static QTemporaryDir tempDir; // static: живёт дольше открытого соединения
    const QString dbPath = tempDir.filePath("test_client.db");
    DbConnector::setDatabasePathForTests(dbPath);

    DbConnector *db = DbConnector::instance();

    // Схема должна создаться при первом запуске на пустом файле.
    auto tables = db->execute(
        "SELECT name FROM sqlite_master WHERE type='table'");
    QStringList names;
    for (const auto &row : tables)
        names << row["name"].toString();

    check(!dbPath.isEmpty() && tables.isEmpty() == false,
          "база открыта по тестовому пути");
    check(names.contains("DISCIPLINE"), "таблица DISCIPLINE создана");
    check(names.contains("GROUP"), "таблица GROUP создана");
    check(names.contains("LOAD"), "таблица LOAD создана");
    check(names.contains("LECTURER"), "таблица LECTURER создана");
    check(names.contains("HOURS"), "таблица HOURS создана");
    check(names.contains("LEARNING_PLAN"), "таблица LEARNING_PLAN создана");
    check(names.contains("LOAD_STREAM"), "таблица LOAD_STREAM создана");
    check(names.contains("LOAD_BUNDLE"), "таблица LOAD_BUNDLE создана");
    check(names.contains("LOAD_BUNDLE_ITEM"), "таблица LOAD_BUNDLE_ITEM создана");
    check(names.contains("LOAD_PART"), "таблица LOAD_PART создана");

    // Миграция колонок: is_expanded должна быть в LOAD_STREAM.
    auto streamColumns = db->execute("PRAGMA table_info(LOAD_STREAM);");
    bool hasExpanded = false;
    for (const auto &col : streamColumns)
        if (col["name"].toString() == "is_expanded")
            hasExpanded = true;
    check(hasExpanded, "LOAD_STREAM.is_expanded существует");

    // Колонка LOAD.part_id ссылается на часть строки с каскадным удалением.
    bool hasPartId = false;
    for (const auto &col : db->execute("PRAGMA table_info(LOAD);"))
        if (col["name"].toString() == "part_id")
            hasPartId = true;
    check(hasPartId, "LOAD.part_id существует");
    bool partCascade = false;
    for (const auto &fkRow : db->execute("PRAGMA foreign_key_list(LOAD);"))
        if (fkRow["from"].toString() == "part_id"
            && fkRow["table"].toString() == "LOAD_PART"
            && fkRow["on_delete"].toString() == "CASCADE")
            partCascade = true;
    check(partCascade, "LOAD.part_id ссылается на LOAD_PART с ON DELETE CASCADE");

    // foreign_keys обязателен на уровне соединения.
    auto fk = db->execute("PRAGMA foreign_keys;");
    check(!fk.isEmpty() && fk.first()["foreign_keys"].toInt() == 1,
          "PRAGMA foreign_keys включён");

    // Базовые данные: роли заполнены.
    auto roles = db->execute("SELECT COUNT(*) AS cnt FROM ROLE;");
    check(!roles.isEmpty() && roles.first()["cnt"].toInt() >= 2,
          "базовые роли заполнены");

    return 0;
}

// Однократная миграция базы из каталога старого имени приложения.
int runMigrationTests()
{
    QTemporaryDir tempDir;
    const QString legacyPath = tempDir.filePath("nir6_client/client_data.db");
    const QString newPath = tempDir.filePath("LoadClient/client_data.db");
    QDir().mkpath(tempDir.filePath("nir6_client"));
    QDir().mkpath(tempDir.filePath("LoadClient"));

    {
        QFile legacy(legacyPath);
        check(legacy.open(QIODevice::WriteOnly), "старая база создана");
        legacy.write("legacy-db");
    }
    {
        QFile wal(legacyPath + "-wal");
        check(wal.open(QIODevice::WriteOnly), "WAL старой базы создан");
        wal.write("wal");
    }

    check(DbConnector::migrateLegacyDatabase(legacyPath, newPath),
          "миграция переносит старую базу");
    check(QFile::exists(newPath), "база появилась по новому пути");
    check(!QFile::exists(legacyPath), "старая база больше не существует");
    check(QFile::exists(newPath + "-wal") && !QFile::exists(legacyPath + "-wal"),
          "файл WAL перенесён вместе с базой");

    // Повторная миграция не должна перезаписывать уже существующую новую базу.
    {
        QFile legacy(legacyPath);
        check(legacy.open(QIODevice::WriteOnly), "вторая старая база создана");
        legacy.write("legacy-db-2");
    }
    check(!DbConnector::migrateLegacyDatabase(legacyPath, newPath),
          "повторная миграция пропускается");
    QFile newDb(newPath);
    check(newDb.open(QIODevice::ReadOnly), "новая база открыта для чтения");
    check(newDb.readAll() == "legacy-db", "существующая новая база не перезаписана");

    return 0;
}

// Справочные данные для тестов объединения строк.
struct BundleEnv
{
    int plan1Id = 0;
    int plan2Id = 0;
    int groupP1a = 0, groupP1b = 0, groupP2a = 0;
    int discP1a = 0, discP1b = 0, discP2a = 0;
    int lecturerId = 0;
};

namespace {

// Вставляем строку и возвращаем id вставленной записи (last_insert_rowid).
int insertWithId(DbConnector *db, const QString &query, const QList<QVariant> &args = {})
{
    if (!db->executeSafe(query, args))
        return 0;
    auto rows = db->execute("SELECT last_insert_rowid() AS id;");
    return rows.isEmpty() ? 0 : rows.first()["id"].toInt();
}

// Готовим минимальную среду: два учебных плана, группы в них,
// преподаватель и дисциплины с одинаковыми и разными курсом/семестром.
BundleEnv seedBundleEnv(DbConnector *db)
{
    BundleEnv env;
    const int specialisationId = insertWithId(
        db, "INSERT INTO SPECIALISATION (code, name) VALUES ('09.03.01', 'Тест-специализация');");
    env.plan1Id = insertWithId(
        db, "INSERT INTO LEARNING_PLAN (lp_year, learning_form, specialisation) "
            "VALUES ('2026', 1, ?);", {specialisationId});
    env.plan2Id = insertWithId(
        db, "INSERT INTO LEARNING_PLAN (lp_year, learning_form, specialisation) "
            "VALUES ('2027', 1, ?);", {specialisationId});
    env.groupP1a = insertWithId(
        db, "INSERT INTO \"GROUP\" (name, learning_plan_id, count) VALUES ('при231', ?, 20);",
        {env.plan1Id});
    env.groupP1b = insertWithId(
        db, "INSERT INTO \"GROUP\" (name, learning_plan_id, count) VALUES ('при232', ?, 21);",
        {env.plan1Id});
    env.groupP2a = insertWithId(
        db, "INSERT INTO \"GROUP\" (name, learning_plan_id, count) VALUES ('ивт231', ?, 22);",
        {env.plan2Id});
    const int userId = insertWithId(
        db, "INSERT INTO USER (name, surname, email, password) "
            "VALUES ('Иван', 'Тестов', 'bundle-test@local', 'x');");
    env.lecturerId = insertWithId(db, "INSERT INTO LECTURER (user_id) VALUES (?);", {userId});
    const int hoursId = db->getOrCreateHours(2, 1, 0, 0, 0, 0);
    env.discP1a = insertWithId(
        db, "INSERT INTO DISCIPLINE (discipline_name, learning_plan, hours, course, semester, department_id) "
            "VALUES ('Математика', ?, ?, 1, 1, 9999);", {env.plan1Id, hoursId});
    env.discP1b = insertWithId(
        db, "INSERT INTO DISCIPLINE (discipline_name, learning_plan, hours, course, semester, department_id) "
            "VALUES ('Физика', ?, ?, 1, 1, 9999);", {env.plan1Id, hoursId});
    env.discP2a = insertWithId(
        db, "INSERT INTO DISCIPLINE (discipline_name, learning_plan, hours, course, semester, department_id) "
            "VALUES ('Химия', ?, ?, 2, 1, 9999);", {env.plan2Id, hoursId});
    return env;
}

// Считаем записи LOAD для пары (дисциплина, группа).
int loadCount(DbConnector *db, int disciplineId, int groupId)
{
    auto rows = db->execute("SELECT COUNT(*) AS cnt FROM LOAD WHERE discipline_id = ? AND group_id = ?;",
                            {disciplineId, groupId});
    return rows.isEmpty() ? -1 : rows.first()["cnt"].toInt();
}

} // namespace

// Набор тестов операций объединения строк LOAD_BUNDLE.
// Работает по тому же соединению, что и runSchemaTests() (синглтон один).
int runBundleTests()
{
    DbConnector *db = DbConnector::instance();

    const BundleEnv env = seedBundleEnv(db);
    check(env.plan1Id > 0 && env.plan2Id > 0 && env.groupP1a > 0 && env.groupP1b > 0 &&
              env.groupP2a > 0 && env.discP1a > 0 && env.discP1b > 0 && env.discP2a > 0 &&
              env.lecturerId > 0,
          "тестовая среда для объединений создана");

    // Создание объединения из двух строк.
    const QList<BundleItemRef> rows{
        {env.discP1a, env.groupP1a, 0}, {env.discP1a, env.groupP1b, 0}};
    QString errorText;
    const int bundleId = db->createBundle(rows, &errorText);
    check(bundleId > 0, "объединение из двух строк создано");
    check(errorText.isEmpty(), "ошибка при создании не сообщена");

    auto items = db->execute("SELECT COUNT(*) AS cnt FROM LOAD_BUNDLE_ITEM WHERE bundle_id = ?;",
                             {bundleId});
    check(!items.isEmpty() && items.first()["cnt"].toInt() == 2,
          "объединение содержит две строки");

    // Одна строка — отказ с сообщением.
    QString oneRowError;
    check(db->createBundle({{env.discP1b, env.groupP1a, 0}}, &oneRowError) == 0 &&
              !oneRowError.isEmpty(),
          "объединение из одной строки отклонено");

    // Занятая строка — отказ с сообщением.
    QString busyError;
    check(db->createBundle({{env.discP1a, env.groupP1a, 0}, {env.discP1b, env.groupP1b, 0}},
                           &busyError) == 0 && !busyError.isEmpty(),
          "повторное объединение занятой строки отклонено");

    // Разные часы у строк (даже при одинаковых курсе и семестре) — отказ с сообщением.
    const int otherHoursId = db->getOrCreateHours(4, 0, 0, 0, 0, 0);
    const int discOtherHours = insertWithId(
        db, "INSERT INTO DISCIPLINE (discipline_name, learning_plan, hours, course, semester, department_id) "
            "VALUES ('История', ?, ?, 1, 1, 9999);", {env.plan1Id, otherHoursId});
    QString hoursError;
    check(db->createBundle({{env.discP1b, env.groupP1b, 0}, {discOtherHours, env.groupP2a, 0}},
                           &hoursError) == 0 && hoursError.contains("одинаковыми часами"),
          "объединение строк с разными часами отклонено");

    // Разные курс и семестр — отказ с сообщением.
    QString crossCourseError;
    check(db->createBundle({{env.discP1b, env.groupP1a, 0}, {env.discP2a, env.groupP2a, 0}},
                           &crossCourseError) == 0 && !crossCourseError.isEmpty(),
          "объединение строк с разными курсом и семестром отклонено");

    // Переключение свёрнут/развёрнут.
    check(db->setBundleExpanded(bundleId, true), "объединение развёрнуто");
    auto expanded = db->execute("SELECT is_expanded FROM LOAD_BUNDLE WHERE bundle_id = ?;",
                                {bundleId});
    check(!expanded.isEmpty() && expanded.first()["is_expanded"].toInt() == 1,
          "флаг развёрнутого состояния сохранён в базе");

    // Назначение преподавателя всем строкам объединения.
    check(db->setBundleLecturer(bundleId, env.lecturerId), "преподаватель назначен");
    check(loadCount(db, env.discP1a, env.groupP1a) == 1 &&
              loadCount(db, env.discP1a, env.groupP1b) == 1,
          "записи LOAD созданы для всех строк объединения");
    auto lecturerCheck = db->execute("SELECT COUNT(*) AS cnt FROM LOAD WHERE lecturer_id = ?;",
                                     {env.lecturerId});
    check(!lecturerCheck.isEmpty() && lecturerCheck.first()["cnt"].toInt() == 2,
          "назначен именно выбранный преподаватель");

    // Снятие преподавателя (lecturerId <= 0) удаляет записи LOAD.
    check(db->setBundleLecturer(bundleId, 0), "преподаватель снят");
    check(loadCount(db, env.discP1a, env.groupP1a) == 0 &&
              loadCount(db, env.discP1a, env.groupP1b) == 0,
          "записи LOAD удалены при снятии преподавателя");

    // Удаление объединения каскадом чистит элементы.
    check(db->deleteBundle(bundleId), "объединение удалено");
    auto leftItems = db->execute("SELECT COUNT(*) AS cnt FROM LOAD_BUNDLE_ITEM WHERE bundle_id = ?;",
                                 {bundleId});
    check(!leftItems.isEmpty() && leftItems.first()["cnt"].toInt() == 0,
          "элементы объединения удалены каскадом");
    auto leftBundle = db->execute("SELECT COUNT(*) AS cnt FROM LOAD_BUNDLE WHERE bundle_id = ?;",
                                  {bundleId});
    check(!leftBundle.isEmpty() && leftBundle.first()["cnt"].toInt() == 0,
          "само объединение удалено");

    return 0;
}

// Справочные данные для тестов размножения строки нагрузки.
struct PartEnv
{
    int groupId = 0;
    int disciplineId = 0;
    int lecturerId = 0;
};

namespace {

// Готовим строку нагрузки с известными часами (лекции 36, семинары 18,
// лабораторные 18, зачёт 4, консультации 2, экзамен 6 — всего 84) и преподавателя.
PartEnv seedPartEnv(DbConnector *db)
{
    PartEnv env;
    const int specialisationId = insertWithId(
        db, "INSERT INTO SPECIALISATION (code, name) VALUES ('02.03.01', 'Тест-специализация частей');");
    const int planId = insertWithId(
        db, "INSERT INTO LEARNING_PLAN (lp_year, learning_form, specialisation) VALUES ('2028', 1, ?);",
        {specialisationId});
    env.groupId = insertWithId(
        db, "INSERT INTO \"GROUP\" (name, learning_plan_id, count) VALUES ('тест231', ?, 25);",
        {planId});
    const int userId = insertWithId(
        db, "INSERT INTO USER (name, surname, email, password) "
            "VALUES ('Пётр', 'Частов', 'part-test@local', 'x');");
    env.lecturerId = insertWithId(db, "INSERT INTO LECTURER (user_id) VALUES (?);", {userId});
    const int hoursId = db->getOrCreateHours(36, 18, 18, 4, 2, 6);
    env.disciplineId = insertWithId(
        db, "INSERT INTO DISCIPLINE (discipline_name, learning_plan, hours, course, semester, department_id) "
            "VALUES ('Информатика', ?, ?, 1, 1, 9999);", {planId, hoursId});
    return env;
}

// Часы дубликата строки, сохранённые в базе.
WorkHours storedPartHours(DbConnector *db, int partId)
{
    WorkHours hours;
    auto rows = db->execute(
        "SELECT h.lectures, h.seminars, h.labs, h.tests, h.consult, h.exam "
        "FROM LOAD_PART p JOIN HOURS h ON p.hours_id = h.hours_id WHERE p.part_id = ?;", {partId});
    if (rows.isEmpty()) return hours;
    hours.lectures = rows.first()["lectures"].toDouble();
    hours.seminars = rows.first()["seminars"].toDouble();
    hours.labs = rows.first()["labs"].toDouble();
    hours.tests = rows.first()["tests"].toDouble();
    hours.consult = rows.first()["consult"].toDouble();
    hours.exam = rows.first()["exam"].toDouble();
    return hours;
}

// Число дубликатов у пары (дисциплина, группа).
int partCount(DbConnector *db, int disciplineId, int groupId)
{
    auto rows = db->execute("SELECT COUNT(*) AS cnt FROM LOAD_PART WHERE discipline_id = ? AND group_id = ?;",
                            {disciplineId, groupId});
    return rows.isEmpty() ? -1 : rows.first()["cnt"].toInt();
}

} // namespace

// Набор тестов размножения строки нагрузки (LOAD_PART).
int runLoadPartTests()
{
    DbConnector *db = DbConnector::instance();
    const PartEnv env = seedPartEnv(db);
    check(env.groupId > 0 && env.disciplineId > 0 && env.lecturerId > 0,
          "тестовая среда для размножения создана");

    // Отказы: часы больше часов строки, ничего не выбрано, выносятся все часы, отрицательные часы.
    QString tooMuchError;
    WorkHours tooMuch;
    tooMuch.lectures = 40;
    check(db->createLoadPart(env.disciplineId, env.groupId, 0, tooMuch, &tooMuchError) == 0 &&
              !tooMuchError.isEmpty(),
          "вынос часов больше часов строки отклонён");
    QString emptyError;
    check(db->createLoadPart(env.disciplineId, env.groupId, 0, WorkHours{}, &emptyError) == 0 &&
              !emptyError.isEmpty(),
          "вынос без выбранных часов отклонён");
    QString allError;
    WorkHours all;
    all.lectures = 36; all.seminars = 18; all.labs = 18; all.tests = 4; all.consult = 2; all.exam = 6;
    check(db->createLoadPart(env.disciplineId, env.groupId, 0, all, &allError) == 0 &&
              !allError.isEmpty(),
          "вынос всех часов строки отклонён");
    QString negativeError;
    WorkHours negative;
    negative.labs = -1;
    check(db->createLoadPart(env.disciplineId, env.groupId, 0, negative, &negativeError) == 0 &&
              !negativeError.isEmpty(),
          "отрицательные часы отклонены");
    check(partCount(db, env.disciplineId, env.groupId) == 0,
          "после отказов дубликаты не созданы");

    // Размножение исходной строки: лабораторные уходят в дубликат.
    WorkHours labs;
    labs.labs = 18;
    const int labsPartId = db->createLoadPart(env.disciplineId, env.groupId, 0, labs);
    check(labsPartId > 0, "дубликат с лабораторными создан из исходной строки");
    const WorkHours labsHours = storedPartHours(db, labsPartId);
    check(labsHours.labs == 18 && labsHours.lectures == 0 && labsHours.seminars == 0,
          "у дубликата только вынесенные часы");

    // Деление внутри вида: 18 из 36 часов лекций уходят во второй дубликат.
    WorkHours halfLectures;
    halfLectures.lectures = 18;
    const int lecturesPartId = db->createLoadPart(env.disciplineId, env.groupId, 0, halfLectures);
    check(lecturesPartId > 0, "дубликат с частью лекций создан");
    check(partCount(db, env.disciplineId, env.groupId) == 2, "у строки два дубликата");

    // Часы исходной строки уменьшились: осталось 18 лекций, вынести 20 нельзя.
    QString overError;
    WorkHours over;
    over.lectures = 20;
    check(db->createLoadPart(env.disciplineId, env.groupId, 0, over, &overError) == 0 &&
              !overError.isEmpty(),
          "вынос часов сверх остатка исходной строки отклонён");

    // Деление самого дубликата: 10 из 18 лекций уходят в новый дубликат.
    WorkHours tenLectures;
    tenLectures.lectures = 10;
    const int thirdPartId = db->createLoadPart(env.disciplineId, env.groupId, lecturesPartId, tenLectures);
    check(thirdPartId > 0, "дубликат разделён повторно");
    const WorkHours reduced = storedPartHours(db, lecturesPartId);
    const WorkHours taken = storedPartHours(db, thirdPartId);
    check(reduced.lectures == 8 && taken.lectures == 10,
          "часы дубликата-источника уменьшены, у нового — вынесенные");
    QString missingError;
    check(db->createLoadPart(env.disciplineId, env.groupId, 999999, tenLectures, &missingError) == 0 &&
              !missingError.isEmpty(),
          "несуществующий дубликат-источник отклонён");

    // Два дубликата с одинаковыми часами можно объединить между собой.
    WorkHours threeLectures;
    threeLectures.lectures = 3;
    const int equalPartA = db->createLoadPart(env.disciplineId, env.groupId, 0, threeLectures);
    const int equalPartB = db->createLoadPart(env.disciplineId, env.groupId, 0, threeLectures);
    QString bundleError;
    const int splitBundleId = db->createBundle(
        {{env.disciplineId, env.groupId, equalPartA}, {env.disciplineId, env.groupId, equalPartB}},
        &bundleError);
    check(splitBundleId > 0, "объединение двух дубликатов с одинаковыми часами создано");
    auto bundleItems = db->execute(
        "SELECT COUNT(*) AS cnt, COUNT(part_id) AS parts FROM LOAD_BUNDLE_ITEM WHERE bundle_id = ?;",
        {splitBundleId});
    check(!bundleItems.isEmpty() && bundleItems.first()["cnt"].toInt() == 2 &&
              bundleItems.first()["parts"].toInt() == 2,
          "в объединении два отдельных дубликата");
    check(db->deleteBundle(splitBundleId), "объединение с дубликатами удалено");
    check(db->deleteLoadPart(equalPartA) && db->deleteLoadPart(equalPartB),
          "дубликаты для теста объединения удалены");

    // Преподаватель дубликата хранится в LOAD с part_id и удаляется вместе с дубликатом.
    const int labsHoursId = db->execute("SELECT hours_id FROM LOAD_PART WHERE part_id = ?;", {labsPartId})
                                .first()["hours_id"].toInt();
    check(db->executeSafe(
              "INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id, part_id) VALUES (?, ?, ?, ?, ?);",
              {env.lecturerId, env.groupId, env.disciplineId, labsHoursId, labsPartId}),
          "запись LOAD дубликата создана");
    check(db->deleteLoadPart(labsPartId), "дубликат удалён");
    auto leftLoads = db->execute("SELECT COUNT(*) AS cnt FROM LOAD WHERE part_id = ?;", {labsPartId});
    check(leftLoads.isEmpty() || leftLoads.first()["cnt"].toInt() == 0,
          "запись LOAD дубликата удалена вместе с ним");
    check(partCount(db, env.disciplineId, env.groupId) == 2, "остальные дубликаты не затронуты");
    check(!db->deleteLoadPart(0) && !db->deleteLoadPart(-5), "удаление с неверным id отклонено");

    // После удаления дубликата его часы снова доступны исходной строке.
    const int labsAgainId = db->createLoadPart(env.disciplineId, env.groupId, 0, labs);
    check(labsAgainId > 0, "часы удалённого дубликата вернулись в исходную строку");

    return 0;
}
