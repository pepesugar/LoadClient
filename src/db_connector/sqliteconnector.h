#ifndef SQLITECONNECTOR_H
#define SQLITECONNECTOR_H

#include <QObject>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QVariant>

// Singleton
// Единая точка доступа к локальной SQLite-базе, включая создание схемы и безопасное выполнение запросов.
class SQLiteConnector : public QObject
{
    Q_OBJECT

private:
    QSqlDatabase database;

    SQLiteConnector(const SQLiteConnector&) = delete;
    SQLiteConnector& operator=(const SQLiteConnector&) = delete;

    SQLiteConnector();
    ~SQLiteConnector();
    void createSchema(); // Запускается гарантированно после открытия хэндлера

public:
    static SQLiteConnector* instance();
    void updateBase();
    QList<QVariantMap> execute(QString query);
    QList<QVariantMap> execute(QString query, const QList<QVariant> &args);
    bool executeSafe(QString query, const QList<QVariant> &args = {});
    int getOrCreateHours(double lectures, double seminars, double labs, double tests, double consult, double exam, double total = 0, double review = 0, double self_study = 0);
};

#endif // SQLITECONNECTOR_H
