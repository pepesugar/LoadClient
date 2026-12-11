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

    // Миграция колонок: is_expanded должна быть в LOAD_STREAM.
    auto streamColumns = db->execute("PRAGMA table_info(LOAD_STREAM);");
    bool hasExpanded = false;
    for (const auto &col : streamColumns)
        if (col["name"].toString() == "is_expanded")
            hasExpanded = true;
    check(hasExpanded, "LOAD_STREAM.is_expanded существует");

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
