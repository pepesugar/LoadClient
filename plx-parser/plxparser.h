#ifndef PLXPARSER_H
#define PLXPARSER_H

#include <QString>
#include <QXmlStreamReader>
#include <QList>
#include <QVariantMap>
#include <QMap>
#include <QStringList>
#include "../sqliteconnector.h"

struct SemesterData {
    int course;
    int semester;
    QList<QPair<int, QString>> attestations;
    QMap<QString, double> hoursBreakdown;
};

struct DisciplineData {
    int code;
    int departmentId;
    QString name;
    QMap<int, SemesterData> semesters;

    DisciplineData() : code(0), departmentId(9999) {}
};

struct RawPlanEntry {
    int discCode, workKindCode, course, semester;
    double value;
};

class PlxParser
{
public:
    PlxParser();
    bool parse(const QString &filePath);
    bool saveToDatabase();
    void setYear(const QString &year);

private:
    QList<QPair<int, QString>> departments;
    QMap<int, QString> workKinds;
    QMap<int, QString> disciplinesMap;
    QMap<int, DisciplineData> structuredDisciplines;
    QVariantMap planInfo;
    QList<RawPlanEntry> rawPlanEntries;
    QMap<int, QStringList> disciplineAttestations;

    void processPlanEntries();
    void parseXml(const QString &filePath);

public:
    QMap<int, DisciplineData> getStructuredDisciplines() const { return structuredDisciplines; }
    QMap<int, QString> getWorkKinds() const { return workKinds; }
    QVariantMap getPlanInfo() const { return planInfo; }
};

#endif // PLXPARSER_H
