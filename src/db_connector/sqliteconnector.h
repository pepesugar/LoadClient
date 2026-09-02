#ifndef SQLITECONNECTOR_H
#define SQLITECONNECTOR_H

#include <QObject>
#include <QStandardPaths>
#include <QDir>
#include <QFile>

#include <sqlite3.h>

#include <QVariant>
#include <QCryptographicHash>

// Singleton
class SQLiteConnector : public QObject
{
    Q_OBJECT

private:
    sqlite3* handler = nullptr;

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
