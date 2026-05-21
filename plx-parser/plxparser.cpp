#include "plxparser.h"
#include <QFile>
#include <QDebug>

PlxParser::PlxParser()
{
}

bool PlxParser::parse(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "Failed to open file:" << filePath;
        return false;
    }

    QXmlStreamReader xml(&file);

    while (!xml.atEnd() && !xml.hasError()) {
        QXmlStreamReader::TokenType token = xml.readNext();

        if (token == QXmlStreamReader::StartElement) {
            QString name = xml.name().toString();
            QXmlStreamAttributes attrs = xml.attributes();

            if (name == "Кафедры") {
                int code = attrs.value("Код").toInt();
                QString depName = attrs.value("Название").toString();
                departments.append({code, depName});
            } else if (name == "СправочникВидыРабот") {
                int code = attrs.value("Код").toInt();
                QString workName = attrs.value("Название").toString();
                workKinds[code] = workName;
            } else if (name == "ПланыСтроки") {
                int code = attrs.value("Код").toInt();
                QString discName = attrs.value("Дисциплина").toString();
                disciplinesMap[code] = discName;
            } else if (name == "ПланыНовыеЧасы") {
                int discCode = attrs.value("КодОбъекта").toInt();
                int workKindCode = attrs.value("КодВидаРаботы").toInt();
                int course = attrs.value("Курс").toInt();
                int semester = attrs.value("Семестр").toInt();
                int value = attrs.value("Количество").toInt();

                QString discName = disciplinesMap.value(discCode);
                if (discName.contains("Блок")) continue;

                if (!structuredDisciplines.contains(discCode)) {
                    structuredDisciplines[discCode] = {discCode, discName, {}};
                }

                if (!structuredDisciplines[discCode].semesters.contains(semester)) {
                    structuredDisciplines[discCode].semesters[semester] = {course, semester, {}, {}};
                }

                SemesterData &semData = structuredDisciplines[discCode].semesters[semester];
                QString workName = workKinds.value(workKindCode, QString("Type %1").arg(workKindCode));

                if (workKindCode >= 1 && workKindCode <= 5) {
                    semData.attestations.append(workName);
                    if (value > 0) {
                        semData.hoursBreakdown[workName] += value;
                    }
                } else if (workKindCode == 101 || workKindCode == 102 || workKindCode == 103 ||
                           workKindCode == 104 || workKindCode == 105 || workKindCode == 107 ||
                           workKindCode == 108 || workKindCode == 113 || workKindCode == 141) {
                    semData.hoursBreakdown[workName] += value;
                }
            } else if (name == "План") {
                planInfo["year"] = attrs.value("ГодНачалаПодготовки").toString();
            } else if (name == "ООП") {
                planInfo["spec_code"] = attrs.value("Шифр").toString();
                planInfo["spec_name"] = attrs.value("Название").toString();
                planInfo["std_number"] = attrs.value("НомерДокумента").toString();
                QString dateStr = attrs.value("ДатаДокумента").toString();
                planInfo["std_date"] = dateStr.split('T').at(0);
            } else if (name == "Документ") {
                planInfo["edu_level"] = attrs.value("КодУровняОбразования").toInt();
                planInfo["learning_form"] = attrs.value("КодФормыОбучения").toInt();
                QString lastName = attrs.value("LastName").toString();
                QStringList parts = lastName.split(' ');
                if (parts.size() >= 3) {
                    QString specYear = parts[2].left(4);
                    planInfo["spec_name"] = planInfo["spec_name"].toString() + " " + specYear;
                }
                
                QString lastWrite = attrs.value("LastWrite").toString();
                if (!lastWrite.isEmpty()) {
                    QString datePart = lastWrite.split(' ').at(0);
                    QString yearPart = datePart.split('.').last();
                    if (yearPart.length() == 4) {
                        planInfo["year"] = yearPart;
                    }
                }
            }
        }
    }

    if (xml.hasError()) {
        qDebug() << "XML Error:" << xml.errorString();
        return false;
    }

    return true;
}

bool PlxParser::saveToDatabase()
{
    SQLiteConnector *conn = SQLiteConnector::instance();

    // 1. Departments
    for (const auto &dep : departments) {
        conn->executeSafe("INSERT OR IGNORE INTO DEPARTMENT (department_id, institute, name) VALUES (?, ?, ?);", {dep.first, "", dep.second});
    }

    // 2. Specialisation
    QString specCode = planInfo["spec_code"].toString();
    auto res = conn->execute(QString("SELECT specialisation_id FROM SPECIALISATION WHERE code = '%1'").arg(specCode));
    int specId = -1;
    if (!res.isEmpty()) {
        specId = res[0]["specialisation_id"].toInt();
    } else {
        conn->executeSafe("INSERT INTO SPECIALISATION (code, name, level, standard_number, standard_year) VALUES (?, ?, ?, ?, ?);",
                          {specCode, planInfo["spec_name"], planInfo["edu_level"], planInfo["std_number"], planInfo["std_date"]});
        auto resNew = conn->execute(QString("SELECT specialisation_id FROM SPECIALISATION WHERE code = '%1'").arg(specCode));
        if (!resNew.isEmpty()) specId = resNew[0]["specialisation_id"].toInt();
    }

    if (specId == -1) return false;

    // 3. Learning Plan
    conn->executeSafe("INSERT INTO LEARNING_PLAN (lp_year, learning_form, specialisation) VALUES (?, ?, ?);",
                      {planInfo["year"], planInfo["learning_form"], specId});
    auto resLp = conn->execute("SELECT last_insert_rowid() as id;");
    int lpId = resLp.isEmpty() ? -1 : resLp[0]["id"].toInt();

    if (lpId == -1) return false;

    // 4. Disciplines, Hours, Attest Forms
    for (const DisciplineData &disc : structuredDisciplines) {
        for (const SemesterData &sem : disc.semesters) {
            // Attestation forms
            bool exam = false, midterm = false, courseWork = false, practWork = false;
            for (const QString &att : sem.attestations) {
                QString lowerAtt = att.toLower();
                if (lowerAtt.contains("экзамен")) exam = true;
                if (lowerAtt.contains("зачет")) midterm = true;
                if (lowerAtt.contains("курсовая") || lowerAtt.contains("курсовой")) courseWork = true;
                if (lowerAtt.contains("практическая")) practWork = true;
            }

            auto resAf = conn->execute(QString("SELECT af_id FROM ATTEST_FORM WHERE exam = %1 AND midterm = %2 AND course_work = %3 AND pract_work = %4")
                                       .arg(exam).arg(midterm).arg(courseWork).arg(practWork));
            int afId = -1;
            if (!resAf.isEmpty()) {
                afId = resAf[0]["af_id"].toInt();
            } else {
                conn->executeSafe("INSERT INTO ATTEST_FORM (exam, midterm, course_work, pract_work) VALUES (?, ?, ?, ?);",
                                  {exam, midterm, courseWork, practWork});
                auto resAfNew = conn->execute("SELECT last_insert_rowid() as id;");
                if (!resAfNew.isEmpty()) afId = resAfNew[0]["id"].toInt();
            }

            // Hours
            int lectures = sem.hoursBreakdown.value("Лекционные занятия", 0);
            int seminars = sem.hoursBreakdown.value("Семинарские занятия", 0) + sem.hoursBreakdown.value("Практические занятия", 0);
            int labs = sem.hoursBreakdown.value("Лабораторные занятия", 0);
            int tests = sem.hoursBreakdown.value("Контроль", 0) + sem.hoursBreakdown.value("Контрольные работы", 0);
            int consult = sem.hoursBreakdown.value("Консультации", 0);
            int examHours = sem.hoursBreakdown.value("Экзамен", 0);

            auto resH = conn->execute(QString("SELECT hours_id FROM HOURS WHERE lectures = %1 AND seminars = %2 AND labs = %3 AND tests = %4 AND consult = %5 AND exam = %6")
                                      .arg(lectures).arg(seminars).arg(labs).arg(tests).arg(consult).arg(examHours));
            int hoursId = -1;
            if (!resH.isEmpty()) {
                hoursId = resH[0]["hours_id"].toInt();
            } else {
                conn->executeSafe("INSERT INTO HOURS (lectures, seminars, labs, tests, consult, exam) VALUES (?, ?, ?, ?, ?, ?);",
                                  {lectures, seminars, labs, tests, consult, examHours});
                auto resHNew = conn->execute("SELECT last_insert_rowid() as id;");
                if (!resHNew.isEmpty()) hoursId = resHNew[0]["id"].toInt();
            }

            // Discipline
            conn->executeSafe("INSERT INTO DISCIPLINE (discipline_name, attest_form, learning_plan, hours, course, semester) VALUES (?, ?, ?, ?, ?, ?);",
                              {disc.name, afId, lpId, hoursId, sem.course, sem.semester});
        }
    }

    return true;
}
