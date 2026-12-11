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
    const QList<QPair<int, int>> rows{
        {env.discP1a, env.groupP1a}, {env.discP1a, env.groupP1b}};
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
    check(db->createBundle({{env.discP1b, env.groupP1a}}, &oneRowError) == 0 &&
              !oneRowError.isEmpty(),
          "объединение из одной строки отклонено");

    // Занятая строка — отказ с сообщением.
    QString busyError;
    check(db->createBundle({{env.discP1a, env.groupP1a}, {env.discP1b, env.groupP1b}},
                           &busyError) == 0 && !busyError.isEmpty(),
          "повторное объединение занятой строки отклонено");

    // Разные курс и семестр — отказ с сообщением.
    QString crossCourseError;
    check(db->createBundle({{env.discP1b, env.groupP1a}, {env.discP2a, env.groupP2a}},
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
