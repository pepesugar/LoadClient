#include "plxparser.h"
#include "../sqliteconnector.h"
#include <QFile>
#include <QDebug>
#include <QXmlStreamReader>

PlxParser::PlxParser() {}

bool PlxParser::parse(const QString &filePath)
{
    departments.clear();
    workKinds.clear();
    disciplinesMap.clear();
    structuredDisciplines.clear();
    disciplineAttestations.clear();
    planInfo.clear();
    rawPlanEntries.clear();

    qDebug() << "[PlxParser] Starting parse of:" << filePath;
    parseXml(filePath);

    qDebug() << "[PlxParser] XML parsing finished. Raw entries:" << rawPlanEntries.size();
    if (!rawPlanEntries.isEmpty()) {
        processPlanEntries();
    }
    return true;
}

void PlxParser::parseXml(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) return;

    QXmlStreamReader xml(&file);
    QStringList elementStack;
    int currentCourse = 1;
    int currentSemester = 1;

    while (!xml.atEnd() && !xml.hasError()) {
        QXmlStreamReader::TokenType token = xml.readNext();

        if (token == QXmlStreamReader::StartElement) {
            QString name = xml.name().toString();
            elementStack.append(name);
            QXmlStreamAttributes attrs = xml.attributes();

            if (name == "ПланыСтроки") {
                int code = attrs.value("Код").toInt();
                if (code == 0) code = attrs.value("КодДисциплины").toInt();
                QString dName = attrs.value("Наименование").toString();
                if (dName.isEmpty()) dName = attrs.value("Дисциплина").toString();

                if (code != 0) {
                    disciplinesMap[code] = dName;
                    DisciplineData disc;
                    disc.code = code;
                    disc.name = dName;
                    structuredDisciplines[code] = disc;

                    QString a1 = attrs.value("АТТЕСТАЦИЯ_1").toString();
                    QString a2 = attrs.value("АТТЕСТАЦИЯ_2").toString();
                    if (!a1.isEmpty()) disciplineAttestations[code].append(a1);
                    if (!a2.isEmpty()) disciplineAttestations[code].append(a2);
                }
            }
            else if (name == "Строка" || name.contains("Часы") || name.contains("Работа") || name == "ПунктПлана") {
                QString parent = (elementStack.size() >= 2) ? elementStack[elementStack.size()-2] : "";
                
                if (parent.contains("ВидыРабот") || name.contains("ВидРаботы")) {
                    int wkCode = attrs.value("Код").toInt();
                    if (wkCode == 0) wkCode = attrs.value("КодВидаРаботы").toInt();
                    QString wkName = attrs.value("Наименование").toString();
                    if (wkName.isEmpty()) wkName = attrs.value("Название").toString();
                    if (wkCode != 0 && !wkName.isEmpty()) workKinds[wkCode] = wkName;
                }
                else if (parent == "ПланыСтроки") {
                    if (attrs.hasAttribute("Курс")) currentCourse = attrs.value("Курс").toInt();
                    if (attrs.hasAttribute("Семестр")) currentSemester = attrs.value("Семестр").toInt();
                }
                else {
                    int dCode = attrs.value("КодОбъекта").toInt();
                    if (dCode == 0) dCode = attrs.value("КодСтроки").toInt();
                    if (dCode == 0) dCode = attrs.value("КодДисциплины").toInt();

                    if (dCode != 0) {
                        RawPlanEntry entry;
                        entry.discCode = dCode;
                        entry.workKindCode = attrs.value("КодВидаРаботы").toInt();
                        entry.course = attrs.value("Курс").toInt();
                        if (entry.course == 0) entry.course = currentCourse;
                        entry.semester = attrs.value("Семестр").toInt();
                        if (entry.semester == 0) entry.semester = currentSemester;
                        
                        QString valStr = attrs.value("Количество").toString();
                        if (valStr.isEmpty()) valStr = attrs.value("Значение").toString();
                        entry.value = valStr.replace(",", ".").toDouble();
                        rawPlanEntries.append(entry);
                    }
                }
            }
            else if (name == "ООП" || name == "ООП_Данные") {
                planInfo["specialisation"] = attrs.value("Направление").toString();
                if (planInfo["specialisation"].toString().isEmpty())
                    planInfo["specialisation"] = attrs.value("Название").toString();
                planInfo["specialisation_code"] = attrs.value("Шифр").toString();
            }
            else if (name == "План") {
                if (!planInfo.contains("lp_year")) {
                    planInfo["lp_year"] = attrs.value("ГодНачалаПодготовки").toString();
                }
            }
            else if (name == "Документ") {
                if (!planInfo.contains("learning_form")) {
                    QString f = attrs.value("КодФормыОбучения").toString();
                    if (f=="1") planInfo["learning_form"] = "Очная";
                    else if (f=="2") planInfo["learning_form"] = "Заочная";
                    else if (f=="3") planInfo["learning_form"] = "Очно-заочная";
                }
            }
        }
        else if (token == QXmlStreamReader::EndElement) {
            elementStack.removeLast();
        }
    }
    file.close();
}

void PlxParser::processPlanEntries()
{
    for (const auto &entry : rawPlanEntries) {
        if (!structuredDisciplines.contains(entry.discCode)) {
            DisciplineData disc;
            disc.code = entry.discCode;
            disc.name = disciplinesMap.value(entry.discCode, "Unknown " + QString::number(entry.discCode));
            structuredDisciplines[entry.discCode] = disc;
        }
        auto &disc = structuredDisciplines[entry.discCode];
        int key = entry.course * 100 + entry.semester;
        if (!disc.semesters.contains(key)) {
            SemesterData sd; sd.course = entry.course; sd.semester = entry.semester;
            disc.semesters[key] = sd;
        }
        QString wkName = workKinds.value(entry.workKindCode, "Type " + QString::number(entry.workKindCode));
        disc.semesters[key].hoursBreakdown[wkName] += entry.value;
    }

    for (auto it = structuredDisciplines.begin(); it != structuredDisciplines.end(); ++it) {
        int dCode = it.key();
        if (disciplineAttestations.contains(dCode)) {
            for (auto &sem : it.value().semesters) {
                for (const QString &aRaw : disciplineAttestations[dCode]) {
                    bool ok; int c = aRaw.toInt(&ok);
                    QString aName = ok ? workKinds.value(c, "Type "+aRaw) : aRaw;
                    sem.attestations.append({ok?c:0, aName});
                }
            }
        }
    }
}

bool PlxParser::saveToDatabase()
{
    SQLiteConnector *conn = SQLiteConnector::instance();
    conn->execute("BEGIN TRANSACTION;");

    QString lpYear = planInfo.value("lp_year").toString();
    QString specName = planInfo.value("specialisation").toString();
    QString specCode = planInfo.value("specialisation_code").toString();
    if (specName.isEmpty()) specName = "Unknown";
    if (specCode.isEmpty()) specCode = "00.00.00";

    auto res = conn->execute("SELECT specialisation_id FROM SPECIALISATION WHERE name=?;", {specName});
    int sId;
    if (res.isEmpty()) {
        conn->executeSafe("INSERT INTO SPECIALISATION (name, code) VALUES (?,?);", {specName, specCode});
        sId = conn->execute("SELECT last_insert_rowid() as id;").first()["id"].toInt();
    } else sId = res.first()["specialisation_id"].toInt();

    conn->executeSafe("INSERT INTO LEARNING_PLAN (lp_year, learning_form, specialisation) VALUES (?,?,?);",
                      {lpYear, planInfo.value("learning_form", "Очная"), sId});
    int lpId = conn->execute("SELECT last_insert_rowid() as id;").first()["id"].toInt();

    for (auto &disc : structuredDisciplines) {
        for (auto &sem : disc.semesters) {
            QStringList atts;
            for(auto &a : sem.attestations) atts << a.second;
            if (sem.hoursBreakdown.contains("Экзамен") && !atts.contains("Экзамен")) atts << "Экзамен";
            
            QString afName = atts.isEmpty() ? "Нет" : atts.join(" + ");
            auto afRes = conn->execute("SELECT af_id FROM ATTEST_FORM WHERE af_name=?;", {afName});
            int afId;
            if (afRes.isEmpty()) {
                conn->executeSafe("INSERT INTO ATTEST_FORM (af_name) VALUES (?);", {afName});
                afId = conn->execute("SELECT last_insert_rowid() as id;").first()["id"].toInt();
            } else afId = afRes.first()["af_id"].toInt();

            double lec = sem.hoursBreakdown.value("Лекции", 0);
            double pr = sem.hoursBreakdown.value("Семинары",0)+sem.hoursBreakdown.value("Практические занятия",0)+sem.hoursBreakdown.value("Практика",0);
            double lab = sem.hoursBreakdown.value("Лабораторные занятия",0)+sem.hoursBreakdown.value("Лабораторные работы",0);
            double ex = sem.hoursBreakdown.value("Экзамен", 0);

            conn->executeSafe("INSERT INTO HOURS (lectures, seminars, labs, exam) VALUES (?,?,?,?);", {lec, pr, lab, ex});
            int hId = conn->execute("SELECT last_insert_rowid() as id;").first()["id"].toInt();

            conn->executeSafe("INSERT INTO DISCIPLINE (discipline_name, attest_form, learning_plan, hours, course, semester) VALUES (?,?,?,?,?,?);",
                              {disc.name, afId, lpId, hId, sem.course, sem.semester});
        }
    }
    conn->execute("COMMIT;");
    return true;
}

void PlxParser::setYear(const QString &year) { planInfo["lp_year"] = year; }
