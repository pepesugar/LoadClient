#ifndef SQLITECONNECTOR_H
#define SQLITECONNECTOR_H

#include <QObject>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QPair>
#include <QSqlDatabase>
#include <QVariant>

// Часы по шести видам занятий, которые отображаются в таблице нагрузки.
struct WorkHours {
    double lectures = 0.0;
    double seminars = 0.0;
    double labs = 0.0;
    double tests = 0.0;
    double consult = 0.0;
    double exam = 0.0;
};

// Элемент объединения строк нагрузки: конкретная строка пары «дисциплина × группа».
// partId == 0 — исходная строка пары, иначе идентификатор её дубликата (LOAD_PART).
struct BundleItemRef {
    int disciplineId = 0;
    int groupId = 0;
    int partId = 0;
};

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

    // Однократная миграция базы из каталога старого имени приложения: переносит
    // (или копирует) файл вместе с WAL/SHM, если новой базы ещё нет.
    static bool migrateLegacyDatabase(const QString &legacyFilePath, const QString &newFilePath);

    void updateBase();
    QList<QVariantMap> execute(QString query);
    QList<QVariantMap> execute(QString query, const QList<QVariant> &args);
    bool executeSafe(QString query, const QList<QVariant> &args = {});
    int createLectureStream(int lecturerId, const QString &name,
                            const QList<int> &groupIds, const QList<int> &disciplineIds);
    bool deleteLectureStream(int streamId);
    bool setStreamExpanded(int streamId, bool expanded);
    // Объединение строк общей нагрузки: items — конкретные строки пар «дисциплина × группа»
    // (исходные или их дубликаты).
    // Возвращает id объединения или 0 при отказе (текст причины — в errorText).
    int createBundle(const QList<BundleItemRef> &items, QString *errorText = nullptr);
    bool deleteBundle(int bundleId);
    bool setBundleExpanded(int bundleId, bool expanded);
    // Назначает преподавателя всем строкам объединения (lecturerId <= 0 — снимает).
    bool setBundleLecturer(int bundleId, int lecturerId);
    // Размножение строки нагрузки: создаёт дубликат пары (disciplineId, groupId) и
    // переносит в него часы taken. sourcePartId == 0 — исходим из исходной строки пары
    // (её часы: план дисциплины минус часы всех дубликатов), иначе — из её дубликата.
    // В исходной строке должен остаться хотя бы один час.
    // Возвращает id нового дубликата или 0 при отказе (текст причины — в errorText).
    int createLoadPart(int disciplineId, int groupId, int sourcePartId, const WorkHours &taken,
                       QString *errorText = nullptr);
    // Удаляет дубликат строки нагрузки; его часы возвращаются в исходную строку.
    bool deleteLoadPart(int partId);
    int getOrCreateHours(double lectures, double seminars, double labs, double tests, double consult, double exam,
                         double total = 0, double review = 0, double self_study = 0, double individualClasses = 0);
};

#endif // SQLITECONNECTOR_H
