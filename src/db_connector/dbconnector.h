#ifndef SQLITECONNECTOR_H
#define SQLITECONNECTOR_H

#include <QObject>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QPair>
#include <QSqlDatabase>
#include <QVariant>

// Singleton
// Единая точка доступа к локальной SQLite-базе, включая создание схемы и безопасное выполнение запросов.
class DbConnector : public QObject
{
    Q_OBJECT

private:
    QSqlDatabase database;

    DbConnector(const DbConnector&) = delete;
    DbConnector& operator=(const DbConnector&) = delete;

    DbConnector();
    ~DbConnector();
    void createSchema(); // Запускается гарантированно после открытия хэндлера

public:
    static DbConnector* instance();

    // Подмена пути к базе только для тестов: вызвать до первого instance().
    static void setDatabasePathForTests(const QString &path);

    void updateBase();
    QList<QVariantMap> execute(QString query);
    QList<QVariantMap> execute(QString query, const QList<QVariant> &args);
    bool executeSafe(QString query, const QList<QVariant> &args = {});
    int createLectureStream(int lecturerId, const QString &name,
                            const QList<int> &groupIds, const QList<int> &disciplineIds);
    bool deleteLectureStream(int streamId);
    bool setStreamExpanded(int streamId, bool expanded);
    // Объединение строк общей нагрузки: rows — пары (discipline_id, group_id).
    // Возвращает id объединения или 0 при отказе (текст причины — в errorText).
    int createBundle(const QList<QPair<int, int>> &rows, QString *errorText = nullptr);
    bool deleteBundle(int bundleId);
    bool setBundleExpanded(int bundleId, bool expanded);
    // Назначает преподавателя всем строкам объединения (lecturerId <= 0 — снимает).
    bool setBundleLecturer(int bundleId, int lecturerId);
    int getOrCreateHours(double lectures, double seminars, double labs, double tests, double consult, double exam,
                         double total = 0, double review = 0, double self_study = 0, double individualClasses = 0);
};

#endif // SQLITECONNECTOR_H
