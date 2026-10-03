#ifndef PLXPARSER_H
#define PLXPARSER_H

#include <QString>
#include <QXmlStreamReader>
#include <QList>
#include <QVariantMap>
#include <QMap>
#include <QStringList>
#include "../src/db_connector/sqliteconnector.h"

// Данные одного курса/семестра: формы аттестации и распределение часов по видам работ.
struct SemesterData {
    int course;
    int semester;
    QList<QPair<int, QString>> attestations;
    QMap<QString, double> hoursBreakdown;
};

// Нормализованная дисциплина с кафедрой и набором семестров.
struct DisciplineData {
    int code;
    int departmentId;
    QString name;
    QMap<int, SemesterData> semesters;

    DisciplineData() : code(0), departmentId(9999) {}
};

// Сырая строка PLX, ожидающая группировки по дисциплине и семестру.
struct RawPlanEntry {
    int discCode, workKindCode, course, semester;
    double value;
};

namespace WorkKind {
    const int Exam = 1;
    const int Credit = 2;
    const int CreditWithGrade = 3;
    const int CourseProject = 4;
    const int CourseWork = 5;
    const int ControlWork = 6;
    const int HomeControlWork = 7;
    const int Grade = 8;
    const int Essay = 9;
    const int Report = 10;
    const int RGR = 11;
    const int OtherControls = 49;

    const int ZET = 50;
    const int Weeks = 51;

    const int Management = 52;
    const int Reviewing = 53;
    const int ExternalReviewing = 54;
    const int ConsultationsBy = 55;
    const int Chairman = 56;
    const int CommissionMember = 57;
    const int Secretary = 58;
    const int OverviewLectures = 59;
    const int NormControl = 60;
    const int Duty = 61;

    const int Lectures = 101;
    const int LaboratoryClasses = 102;
    const int PracticalClasses = 103;
    const int Seminars = 104;
    const int IndividualClasses = 105;
    const int SelfStudyControl = 106;
    const int SelfStudy = 107;
    const int ControlHours = 108;
    const int GroupExercises = 109;
    const int GroupClasses = 110;
    const int TacticalClasses = 111;
    const int CommandStaffExercises = 112;
    const int ControlWorkHours = 113;
    const int CourseProjecting = 114;
    const int SelfStudyGuided = 115;
    const int ClinicalPracticals = 116;
    const int MethodologicalClasses = 117;
    const int MedicalHistoryKeeping = 118;
    const int Conferences = 119;
    const int SmallGroupClasses = 139;
    const int IndividualProject = 140;
    const int Consultations = 141;
    const int ClassroomHours = 142;

    const int TotalHours = 1000;
    const int ReattestedHours = 1004;
}

// Импортёр PLX/XML: извлекает план, нормализует дисциплины и сохраняет результат в SQLite.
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
    QMap<int, QString> learningFormsMap;
    QMap<int, QString> educationLevelsMap;

    void processPlanEntries();
    void parseXml(const QString &filePath);

public:
    QMap<int, DisciplineData> getStructuredDisciplines() const { return structuredDisciplines; }
    QMap<int, QString> getWorkKinds() const { return workKinds; }
    QVariantMap getPlanInfo() const { return planInfo; }
};

#endif // PLXPARSER_H
