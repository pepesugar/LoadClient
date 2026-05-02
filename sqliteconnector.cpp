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
