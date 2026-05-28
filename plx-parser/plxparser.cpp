#include "plxparser.h"
#include <QFile>
#include <QDebug>

PlxParser::PlxParser()
{
}

bool PlxParser::parse(const QString &filePath)
{
    departments.clear();
    workKinds.clear();
    disciplinesMap.clear();
    structuredDisciplines.clear();
    planInfo.clear();
    rawPlanEntries.clear();

    parseXml(filePath);

    if (!rawPlanEntries.isEmpty())
        processPlanEntries();

    return true;
}

void PlxParser::parseXml(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Failed to open file:" << filePath;
        return;
    }

    QXmlStreamReader xml(&file);

    QString currentElement;
    QString discCodeStr, discName;
    int course = 1, semester = 1;
    QStringList currentAttestations;
    QStringList elementStack;

    while (!xml.atEnd() && !xml.hasError()) {
        QXmlStreamReader::TokenType token = xml.readNext();

        if (token == QXmlStreamReader::StartElement) {
            elementStack.append(xml.name().toString());
            currentElement = xml.name().toString();

            if (currentElement == "ПланыСтроки") {
                QXmlStreamAttributes attrs = xml.attributes();
                discCodeStr = attrs.value("КодДисциплины").toString();
                discName = attrs.value("Наименование").toString();

                QString form = attrs.value("ФормаОбучения").toString();
                if (!planInfo.contains("learning_form"))
                    planInfo["learning_form"] = form;

                QString discCodeAttr = attrs.value("КодДисциплины").toString();
                if (!disciplinesMap.contains(discCodeAttr.toInt()))
                    disciplinesMap[discCodeAttr.toInt()] = discName;

                currentAttestations.clear();

                if (attrs.hasAttribute("АТТЕСТАЦИЯ_1")) {
                    int code = attrs.value("АТТЕСТАЦИЯ_1").toInt();
                    currentAttestations.append(workKinds.value(code, "Type " + QString::number(code)));
                }
                if (attrs.hasAttribute("АТТЕСТАЦИЯ_2")) {
                    int code = attrs.value("АТТЕСТАЦИЯ_2").toInt();
                    currentAttestations.append(workKinds.value(code, "Type " + QString::number(code)));
                }

                DisciplineData disc;
                disc.code = discCodeAttr.toInt();
                disc.name = discName;

                QString courseStr = attrs.value("Курс").toString();
                QString semStr = attrs.value("Семестр").toString();
                course = courseStr.toInt();
                semester = semStr.toInt();

                structuredDisciplines[disc.code] = disc;
            }

            else if (currentElement == "ООП") {
                QXmlStreamAttributes attrs = xml.attributes();
                planInfo["specialisation"] = attrs.value("Направление").toString();
                planInfo["specialisation_id"] = attrs.value("КодНаправления").toString();
            }

        } else if (token == QXmlStreamReader::EndElement) {
            QString endElement = xml.name().toString();
            if (!elementStack.isEmpty())
                elementStack.removeLast();
            if (endElement == "ПланыСтроки") {
                int code = discCodeStr.toInt();
                if (structuredDisciplines.contains(code)) {
                    auto &disc = structuredDisciplines[code];
                    for (auto &semKvp : disc.semesters) {
                        for (const QString &att : currentAttestations) {
                            int wkCode = workKinds.key(att, 0);
                            if (wkCode == 0) {
                                for (auto it = workKinds.begin(); it != workKinds.end(); ++it) {
                                    if (it.value() == att) { wkCode = it.key(); break; }
                                }
                            }
                            bool exists = false;
                            for (const auto &a : semKvp.attestations) {
                                if (a.second == att) { exists = true; break; }
                            }
                            if (!exists)
                                semKvp.attestations.append({wkCode, att});
                        }
                    }
                }
            }
        }
    }

    if (xml.hasError()) {
        qDebug() << "XML Error:" << xml.errorString();
    }

    file.close();
}

void PlxParser::processPlanEntries()
{
    for (const auto &entry : rawPlanEntries) {
        if (!structuredDisciplines.contains(entry.discCode)) {
            DisciplineData disc;
            disc.code = entry.discCode;
            disc.name = disciplinesMap.value(entry.discCode,
                "Unknown " + QString::number(entry.discCode));
            structuredDisciplines[entry.discCode] = disc;
        }

        auto &disc = structuredDisciplines[entry.discCode];
        int key = entry.course * 100 + entry.semester;
        if (!disc.semesters.contains(key)) {
            SemesterData sd;
            sd.course = entry.course;
            sd.semester = entry.semester;
            disc.semesters[key] = sd;
        }
        auto &sem = disc.semesters[key];

        QString wkName = workKinds.value(entry.workKindCode);
        if (wkName.isEmpty())
            wkName = "Type " + QString::number(entry.workKindCode);
        sem.hoursBreakdown[wkName] = sem.hoursBreakdown.value(wkName, 0) + entry.value;
    }
}

void PlxParser::setYear(const QString &year)
{
    planInfo["lp_year"] = year;
}

bool PlxParser::saveToDatabase()
{
    SQLiteConnector *conn = SQLiteConnector::instance();

    QString lpYear = planInfo.value("lp_year").toString();
    QString learningForm = planInfo.value("learning_form").toString();
    QString specName = planInfo.value("specialisation").toString();

    auto specResult = conn->execute(
        "SELECT specialisation_id FROM SPECIALISATION WHERE name = ?;", {specName});
    int specId;
    if (specResult.isEmpty()) {
        conn->executeSafe(
            "INSERT INTO SPECIALISATION (name) VALUES (?);", {specName});
        specResult = conn->execute(
            "SELECT last_insert_rowid();");
        specId = specResult.first()["last_insert_rowid()"].toInt();
    } else {
        specId = specResult.first()["specialisation_id"].toInt();
    }

    QVariantList lpParams = {lpYear, learningForm, specId};
    conn->executeSafe(
        "INSERT INTO LEARNING_PLAN (lp_year, learning_form, specialisation) VALUES (?, ?, ?);",
        lpParams);

    auto lpResult = conn->execute("SELECT last_insert_rowid();");
    int lpId = lpResult.first()["last_insert_rowid()"].toInt();

    for (auto &discKvp : structuredDisciplines) {
        auto &disc = discKvp;

        for (auto &semKvp : disc.semesters) {
            auto &sem = semKvp;

            // Insert WORK_KIND rows for each distinct work kind referenced
            for (const auto &att : sem.attestations) {
                conn->executeSafe(
                    "INSERT OR IGNORE INTO WORK_KIND (work_kind_id, work_kind_name) VALUES (?, ?);",
                    {att.first, att.second});
            }
            for (auto it = sem.hoursBreakdown.begin(); it != sem.hoursBreakdown.end(); ++it) {
                conn->executeSafe(
                    "INSERT OR IGNORE INTO WORK_KIND (work_kind_name) VALUES (?);",
                    {it.key()});
            }

            // Build sem.attestations with work kind name only (codes already paired)
            QStringList attNames;
            for (const auto &att : sem.attestations) {
                QString name = att.second;
                if (!attNames.contains(name))
                    attNames.append(name);
            }

            // Create ATTEST_FORM with a joined name
            QString afName;
            if (attNames.isEmpty()) {
                afName = "Нет";
            } else {
                afName = attNames.join(" + ");
            }

            // Check if this ATTEST_FORM already exists
            auto afResult = conn->execute(
                "SELECT af_id FROM ATTEST_FORM WHERE af_name = ?;", {afName});
            int afId;
            if (afResult.isEmpty()) {
                conn->executeSafe(
                    "INSERT INTO ATTEST_FORM (af_name) VALUES (?);", {afName});
                afResult = conn->execute("SELECT last_insert_rowid();");
                afId = afResult.first()["last_insert_rowid()"].toInt();
            } else {
                afId = afResult.first()["af_id"].toInt();
            }

            // Link work kinds to attest form
            for (const QString &attName : attNames) {
                auto wkResult = conn->execute(
                    "SELECT work_kind_id FROM WORK_KIND WHERE work_kind_name = ?;", {attName});
                if (!wkResult.isEmpty()) {
                    int wkId = wkResult.first()["work_kind_id"].toInt();
                    conn->executeSafe(
                        "INSERT OR IGNORE INTO ATTEST_FORM_ITEM (af_id, work_kind_id) VALUES (?, ?);",
                        {afId, wkId});
                }
            }

            // Create HOURS row
            int lectures = sem.hoursBreakdown.value("Лекции", 0);
            int seminars = sem.hoursBreakdown.value("Семинары", 0) +
                           sem.hoursBreakdown.value("Семинарские занятия", 0);
            int labs = sem.hoursBreakdown.value("Лабораторные занятия", 0);
            int tests = sem.hoursBreakdown.value("Контрольные работы", 0) +
                        sem.hoursBreakdown.value("Контроль", 0);
            int consult = sem.hoursBreakdown.value("Консультации", 0);
            int exam = sem.hoursBreakdown.value("Экзамен", 0);

            QVariantList hoursParams = {lectures, seminars, labs, tests, consult, exam};
            conn->executeSafe(
                "INSERT INTO HOURS (lectures, seminars, labs, tests, consult, exam) "
                "VALUES (?, ?, ?, ?, ?, ?);", hoursParams);

            auto hoursResult = conn->execute("SELECT last_insert_rowid();");
            int hoursId = hoursResult.first()["last_insert_rowid()"].toInt();

            // Insert DISCIPLINE
            QVariantList discParams = {disc.name, afId, lpId, hoursId, sem.course, sem.semester};
            conn->executeSafe(
                "INSERT INTO DISCIPLINE (discipline_name, attest_form, learning_plan, hours, course, semester) "
                "VALUES (?, ?, ?, ?, ?, ?);", discParams);
        }
    }

    return true;
}
