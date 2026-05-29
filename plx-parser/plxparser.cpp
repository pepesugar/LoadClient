#include "plxparser.h"
#include "../sqliteconnector.h"
#include <QFile>
#include <QDebug>
#include <QXmlStreamReader>
#include <cstdio>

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
    int currentCourse = 0;
    int currentSemester = 0;

    while (!xml.atEnd()) {
        QXmlStreamReader::TokenType token = xml.readNext();
        if (xml.hasError()) break;

        if (token == QXmlStreamReader::StartElement) {
            QString name = xml.name().toString(); 
            QXmlStreamAttributes attrs = xml.attributes();
            
            // 1. Поиск дисциплин по атрибутам
            QString dCodeVal = attrs.value("Код").toString();
            if (dCodeVal.isEmpty()) dCodeVal = attrs.value("КодСтроки").toString();
            
            QString dNameVal = attrs.value("Наименование").toString();
            if (dNameVal.isEmpty()) dNameVal = attrs.value("Дисциплина").toString();
            
            if (!dCodeVal.isEmpty() && !dNameVal.isEmpty()) {
                int code = qAbs(dCodeVal.toInt());
                if (code != 0) {
                    disciplinesMap[code] = dNameVal;
                    if (!structuredDisciplines.contains(code)) {
                        DisciplineData disc;
                        disc.code = code;
                        disc.name = dNameVal;
                        structuredDisciplines[code] = disc;
                    }
                }
            }

            // 2. Отслеживание курса и семестра
            if (name == "Курс") {
                currentCourse = attrs.value("Номер").toInt();
            } else if (name == "Семестр") {
                currentSemester = attrs.value("Номер").toInt();
            }

            // 3. Поиск часов по наличию атрибута 'Количество' или 'Значение'
            QString amountVal = attrs.value("Количество").toString();
            if (amountVal.isEmpty()) amountVal = attrs.value("Значение").toString();

            if (!amountVal.isEmpty()) {
                QString objCodeVal = attrs.value("КодОбъекта").toString();
                if (objCodeVal.isEmpty()) objCodeVal = attrs.value("КодСтроки").toString();
                if (objCodeVal.isEmpty() && (name.contains("Часы") || name.contains("Пункт"))) {
                    objCodeVal = attrs.value("Код").toString();
                }

                if (!objCodeVal.isEmpty()) {
                    int dCode = qAbs(objCodeVal.toInt());
                    double value = amountVal.replace(",", ".").toDouble();
                    
                    if (dCode != 0 && value > 0) {
                        RawPlanEntry entry;
                        entry.discCode = dCode;
                        entry.value = value;
                        
                        entry.workKindCode = attrs.value("КодВидаРаботы").toInt();
                        if (entry.workKindCode == 0) entry.workKindCode = attrs.value("Код").toInt();

                        entry.course = attrs.value("Курс").toInt();
                        if (entry.course == 0) entry.course = currentCourse;
                        
                        entry.semester = attrs.value("Семестр").toInt();
                        if (entry.semester == 0) entry.semester = currentSemester;

                        if (entry.workKindCode != 0) {
                            rawPlanEntries.append(entry);
                        }
                    }
                }
            }
            
            // 4. Метаданные (Титул/План)
            if (name == "Титул" || name == "План" || name == "Документ") {
                if (planInfo.value("lp_year").toString().isEmpty())
                    planInfo["lp_year"] = attrs.value("ГодНачалаПодготовки").toString();
                
                if (planInfo.value("specialisation").toString().isEmpty())
                    planInfo["specialisation"] = attrs.value("Название").toString();
                
                if (planInfo.value("specialisation_code").toString().isEmpty())
                    planInfo["specialisation_code"] = attrs.value("Шифр").toString();
            }
        }
    }
    file.close();
}

    fprintf(stderr, "[PlxParser] File size: %lld bytes\n", file.size());

    QXmlStreamReader xml(&file);
    int currentCourse = 0;
    int currentSemester = 0;

    fprintf(stderr, "[PlxParser] Starting XML stream reading...\n");

    while (!xml.atEnd()) {
        QXmlStreamReader::TokenType token = xml.readNext();
        if (xml.hasError()) {
             fprintf(stderr, "[PlxParser] XML Error: %s at line %lld\n", xml.errorString().toLocal8Bit().constData(), xml.lineNumber());
             break;
        }

        if (token == QXmlStreamReader::StartElement) {
            QString name = xml.name().toString(); 
            QXmlStreamAttributes attrs = xml.attributes();
            
            // 1. Поиск дисциплин по атрибутам
            QString dCodeVal = attrs.value("Код").toString();
            if (dCodeVal.isEmpty()) dCodeVal = attrs.value("КодСтроки").toString();
            
            QString dNameVal = attrs.value("Наименование").toString();
            if (dNameVal.isEmpty()) dNameVal = attrs.value("Дисциплина").toString();
            
            if (!dCodeVal.isEmpty() && !dNameVal.isEmpty()) {
                int code = qAbs(dCodeVal.toInt());
                if (code != 0) {
                    disciplinesMap[code] = dNameVal;
                    if (!structuredDisciplines.contains(code)) {
                        DisciplineData disc;
                        disc.code = code;
                        disc.name = dNameVal;
                        structuredDisciplines[code] = disc;
                    }
                }
            }

            // 2. Отслеживание курса и семестра
            if (name == "Курс") {
                currentCourse = attrs.value("Номер").toInt();
            } else if (name == "Семестр") {
                currentSemester = attrs.value("Номер").toInt();
            }

            // 3. Поиск часов по наличию атрибута 'Количество' или 'Значение'
            QString amountVal = attrs.value("Количество").toString();
            if (amountVal.isEmpty()) amountVal = attrs.value("Значение").toString();

            if (!amountVal.isEmpty()) {
                QString objCodeVal = attrs.value("КодОбъекта").toString();
                if (objCodeVal.isEmpty()) objCodeVal = attrs.value("КодСтроки").toString();
                if (objCodeVal.isEmpty() && (name.contains("Часы") || name.contains("Пункт"))) {
                    objCodeVal = attrs.value("Код").toString();
                }

                if (!objCodeVal.isEmpty()) {
                    int dCode = qAbs(objCodeVal.toInt());
                    double value = amountVal.replace(",", ".").toDouble();
                    
                    if (dCode != 0 && value > 0) {
                        RawPlanEntry entry;
                        entry.discCode = dCode;
                        entry.value = value;
                        
                        entry.workKindCode = attrs.value("КодВидаРаботы").toInt();
                        if (entry.workKindCode == 0) entry.workKindCode = attrs.value("Код").toInt();

                        entry.course = attrs.value("Курс").toInt();
                        if (entry.course == 0) entry.course = currentCourse;
                        
                        entry.semester = attrs.value("Семестр").toInt();
                        if (entry.semester == 0) entry.semester = currentSemester;

                        if (entry.workKindCode != 0) {
                            rawPlanEntries.append(entry);
                        }
                    }
                }
            }
            
            // 4. Метаданные (Титул/План)
            if (name == "Титул" || name == "План" || name == "Документ") {
                if (planInfo.value("lp_year").toString().isEmpty())
                    planInfo["lp_year"] = attrs.value("ГодНачалаПодготовки").toString();
                
                if (planInfo.value("specialisation").toString().isEmpty())
                    planInfo["specialisation"] = attrs.value("Название").toString();
                
                if (planInfo.value("specialisation_code").toString().isEmpty())
                    planInfo["specialisation_code"] = attrs.value("Шифр").toString();
            }
        }
    }
    file.close();
}

void PlxParser::processPlanEntries()
{
    qDebug() << "[PlxParser] Total raw entries found:" << rawPlanEntries.size();
    
    for (const auto &entry : rawPlanEntries) {
        int dCode = qAbs(entry.discCode);
        
        if (!structuredDisciplines.contains(dCode)) {
            DisciplineData disc;
            disc.code = dCode;
            disc.name = disciplinesMap.value(dCode, "Дисциплина " + QString::number(dCode));
            structuredDisciplines[dCode] = disc;
        }

        auto &disc = structuredDisciplines[dCode];
        
        int course = entry.course > 0 ? entry.course : 1;
        int semester = entry.semester > 0 ? entry.semester : 1;
        int key = course * 100 + semester;

        if (!disc.semesters.contains(key)) {
            SemesterData sd;
            sd.course = course;
            sd.semester = semester;
            disc.semesters[key] = sd;
        }

        QString wkKey = QString::number(entry.workKindCode);
        disc.semesters[key].hoursBreakdown[wkKey] += entry.value;
    }
    
    qDebug() << "[PlxParser] Disciplines after processing:" << structuredDisciplines.size();
}

bool PlxParser::saveToDatabase()
{
    SQLiteConnector *conn = SQLiteConnector::instance();
    conn->execute("BEGIN TRANSACTION;");

    qDebug() << "[PlxParser] saveToDatabase: structuredDisciplines size =" << structuredDisciplines.size();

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

    for (auto it = structuredDisciplines.begin(); it != structuredDisciplines.end(); ++it) {
        auto &disc = it.value();
        for (auto &sem : disc.semesters) {
            QStringList atts;
            for(auto &a : sem.attestations) atts << a.second;
            
            if ((sem.hoursBreakdown.contains("1") || sem.hoursBreakdown.contains("Экзамен")) && !atts.contains("Экзамен")) {
                atts << "Экзамен";
            }
            
            QString afName = atts.isEmpty() ? "Нет" : atts.join(" + ");
            auto afRes = conn->execute("SELECT af_id FROM ATTEST_FORM WHERE af_name=?;", {afName});
            int afId;
            if (afRes.isEmpty()) {
                conn->executeSafe("INSERT INTO ATTEST_FORM (af_name) VALUES (?);", {afName});
                afId = conn->execute("SELECT last_insert_rowid() as id;").first()["id"].toInt();
            } else afId = afRes.first()["af_id"].toInt();

            double lec = sem.hoursBreakdown.value("101", 0);
            double pr = sem.hoursBreakdown.value("103", 0) + sem.hoursBreakdown.value("104", 0);
            double lab = sem.hoursBreakdown.value("102", 0);
            double tests = sem.hoursBreakdown.value("108", 0) + sem.hoursBreakdown.value("113", 0);
            double consult = sem.hoursBreakdown.value("141", 0);
            double ex = sem.hoursBreakdown.value("1", 0);

            if (lec == 0 && pr == 0 && lab == 0 && ex == 0) {
                 double total = sem.hoursBreakdown.value("1000", 0);
                 if (total > 0) tests = total;
            }

            int hId = conn->getOrCreateHours(lec, pr, lab, tests, consult, ex);

            conn->executeSafe("INSERT INTO DISCIPLINE (discipline_name, attest_form, learning_plan, hours, course, semester) VALUES (?,?,?,?,?,?);",
                              {disc.name, afId, lpId, hId, sem.course, sem.semester});
        }
    }
    conn->execute("COMMIT;");
    return true;
}

void PlxParser::setYear(const QString &year) { planInfo["lp_year"] = year; }
