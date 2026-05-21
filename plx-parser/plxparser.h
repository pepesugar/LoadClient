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
    QStringList attestations;
    QMap<QString, int> hoursBreakdown;
};

struct DisciplineData {
    int code;
    QString name;
    QMap<int, SemesterData> semesters;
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

    void parseXml(const QString &filePath);
};

#endif // PLXPARSER_H
