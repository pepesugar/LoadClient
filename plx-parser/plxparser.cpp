#include "plxparser.h"
#include "../sqliteconnector.h"
#include <QFile>
#include <QDebug>
#include <QXmlStreamReader>
#include <QDateTime>
#include <QFileInfo>
#include <algorithm>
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
    planInfo["filename"] = QFileInfo(filePath).fileName();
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
            
            // 0. Пропуск нерелевантных разделов
            if (name == "Компетенции" || name == "ПланыКомпетенции" || name == "СпискиКомпетенций") {
                xml.skipCurrentElement();
                continue;
            }

            // 1. Поиск дисциплин только в ПланыСтроки
            if (name == "ПланыСтроки") {
                QString dCodeVal = attrs.value("Код").toString();
                QString dNameVal = attrs.value("Дисциплина").toString();
                
                if (!dCodeVal.isEmpty() && !dNameVal.isEmpty()) {
                    int code = qAbs(dCodeVal.toInt());
                    QString deptCode = attrs.value("КодКафедры").toString();
                    int dId = deptCode.isEmpty() ? 9999 : qAbs(deptCode.toInt());
                    
                    if (code != 0) {
                        disciplinesMap[code] = dNameVal;
                        qDebug() << "[PlxParser] Mapped discipline:" << code << "->" << dNameVal;
                        if (!structuredDisciplines.contains(code)) {
                            DisciplineData disc;
                            disc.code = code;
                            disc.departmentId = dId;
                            disc.name = dNameVal;
                            structuredDisciplines[code] = disc;
                        }
                    }
                }
            }

            // 2. Отслеживание курса и семестра
            if (name == "Курс") {
                currentCourse = attrs.value("Номер").toInt();
            } else if (name == "Семестр") {
                currentSemester = attrs.value("Номер").toInt();
            }

            // 3. Поиск часов только в ПланыНовыеЧасы
            if (name == "ПланыНовыеЧасы") {
                QString amountVal = attrs.value("Количество").toString();
                if (amountVal.isEmpty()) amountVal = attrs.value("Значение").toString();

                if (!amountVal.isEmpty()) {
                    QString objCodeVal = attrs.value("КодОбъекта").toString();
                    if (objCodeVal.isEmpty()) objCodeVal = attrs.value("КодСтроки").toString();
                    if (objCodeVal.isEmpty()) objCodeVal = attrs.value("Код").toString();

                    if (!objCodeVal.isEmpty()) {
                        int dCode = qAbs(objCodeVal.toInt());
                        double value = amountVal.replace(",", ".").toDouble();
                        int wkCode = attrs.value("КодВидаРаботы").toInt();
                        if (wkCode == 0) wkCode = attrs.value("Код").toInt();
                        
                        // КодВарианта: 1 - семестровые часы, 2 - недельные.
                        // Мы предпочитаем семестровые (большие значения).
                        int variantCode = attrs.value("КодВарианта").toInt();
                        if (variantCode == 2 && value < 15) {
                            // Пропускаем недельные часы, если они явно помечены и малы
                            continue; 
                        }

                        if (dCode != 0 && value > 0) {
                            RawPlanEntry entry;
                            entry.discCode = dCode;
                            entry.value = value;
                            entry.workKindCode = wkCode;
                            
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
            }
            
            // 4. Метаданные (Титул/План/ООП)
            if (name == "Титул" || name == "План" || name == "Документ" || name == "УчебныйПлан" || name == "ООП") {
                if (planInfo.value("lp_year").toString().isEmpty()) {
                    QString year = attrs.value("ГодНачалаПодготовки").toString();
                    if (year.isEmpty()) year = attrs.value("Год").toString();
                    planInfo["lp_year"] = year;
                }
                
                if (planInfo.value("specialisation").toString().isEmpty()) {
                    QString spec = attrs.value("Название").toString();
                    if (spec.isEmpty()) spec = attrs.value("Направление").toString();
                    if (spec.isEmpty()) spec = attrs.value("Наименование").toString();
                    if (spec.isEmpty()) spec = attrs.value("Специальность").toString();
                    planInfo["specialisation"] = spec;
                }
                
                if (planInfo.value("specialisation_code").toString().isEmpty()) {
                    QString code = attrs.value("Шифр").toString();
                    if (code.isEmpty()) code = attrs.value("Код").toString();
                    planInfo["specialisation_code"] = code;
                }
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
            disc.departmentId = 9999;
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

        // Собираем формы аттестации (коды 1-5)
        if (entry.workKindCode >= 1 && entry.workKindCode <= 5) {
            QString attName;
            switch(entry.workKindCode) {
                case 1: attName = "Экзамен"; break;
                case 2: attName = "Зачет"; break;
                case 3: attName = "Зачет с оценкой"; break;
                case 4: attName = "Курсовой проект"; break;
                case 5: attName = "Курсовая работа"; break;
            }
            
            bool found = false;
            for(auto &p : disc.semesters[key].attestations) {
                if(p.first == entry.workKindCode) { found = true; break; }
            }
            if(!found) {
                disc.semesters[key].attestations.append({entry.workKindCode, attName});
            }
        }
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
    if (specName.isEmpty()) specName = planInfo.value("filename").toString();
    if (specName.isEmpty()) specName = "Unknown";
    if (specCode.isEmpty()) specCode = "00.00.00";

    auto res = conn->execute("SELECT specialisation_id FROM SPECIALISATION WHERE name=?;", {specName});
    int sId;
    if (res.isEmpty()) {
        conn->executeSafe("INSERT INTO SPECIALISATION (name, code) VALUES (?,?);", {specName, specCode});
        sId = conn->execute("SELECT last_insert_rowid() as id;").first()["id"].toInt();
    } else sId = res.first()["specialisation_id"].toInt();

    QString lastUpdate = QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm:ss");
    QString filename = planInfo.value("filename").toString();

    conn->executeSafe("INSERT INTO LEARNING_PLAN (lp_year, learning_form, specialisation, last_update, filename) VALUES (?,?,?,?,?);",
                      {lpYear, planInfo.value("learning_form", "Очная"), sId, lastUpdate, filename});
    int lpId = conn->execute("SELECT last_insert_rowid() as id;").first()["id"].toInt();

    for (auto it = structuredDisciplines.begin(); it != structuredDisciplines.end(); ++it) {
        auto &disc = it.value();
        qDebug() << "[PlxParser DEBUG] Processing discipline:" << disc.name 
                 << "| Code:" << disc.code 
                 << "| DeptID:" << disc.departmentId;

        for (auto &sem : disc.semesters) {
            QStringList atts;
            // Сортируем аттестации по коду, чтобы они шли в логичном порядке (Экзамен, потом остальное)
            auto sortedAtts = sem.attestations;
            std::sort(sortedAtts.begin(), sortedAtts.end(), [](const QPair<int, QString> &a, const QPair<int, QString> &b) {
                return a.first < b.first;
            });

            for(auto &a : sortedAtts) atts << a.second;
            
            // Если часов на экзамен > 0, но в аттестациях его нет (редкий случай для старых форматов)
            if (sem.hoursBreakdown.value("1", 0) > 0 && !atts.contains("Экзамен")) {
                atts.prepend("Экзамен");
            }
            
            QString afName = atts.isEmpty() ? "Нет" : atts.join(" + ");
            
            auto afRes = conn->execute("SELECT af_id FROM ATTEST_FORM WHERE af_name=?;", {afName});
            int afId;
            if (afRes.isEmpty()) {
                conn->executeSafe("INSERT INTO ATTEST_FORM (af_name) VALUES (?);", {afName});
                afId = conn->execute("SELECT last_insert_rowid() as id;").first()["id"].toInt();
            } else {
                afId = afRes.first()["af_id"].toInt();
            }

            double lec = sem.hoursBreakdown.value("101", 0);
            double pr = sem.hoursBreakdown.value("103", 0) + sem.hoursBreakdown.value("104", 0);
            double lab = sem.hoursBreakdown.value("102", 0);
            double tests = sem.hoursBreakdown.value("108", 0) + sem.hoursBreakdown.value("113", 0);
            double consult = sem.hoursBreakdown.value("141", 0);
            double ex = sem.hoursBreakdown.value("1", 0);
            double cpc = sem.hoursBreakdown.value("105", 0);
            
            // Если код 1 (экзамен) равен 1, скорее всего это флаг, а не часы
            double ex_hours = (ex > 1.5) ? ex : 0; 

            double total = sem.hoursBreakdown.value("1000", 0);
            if (total == 0) total = sem.hoursBreakdown.value("100", 0);
            if (total == 0) total = sem.hoursBreakdown.value("109", 0);

            if (total == 0) {
                total = lec + pr + lab + tests + consult + ex_hours + cpc;
            }

            if (lec == 0 && pr == 0 && lab == 0 && ex_hours == 0 && total > 0) {
                 tests = total; // Fallback for specific plans where only total is given
            }

            int hId = conn->getOrCreateHours(lec, pr, lab, tests, consult, ex_hours, total);

            qDebug() << "[PlxParser] Inserting discipline:" << disc.name 
                     << "deptId:" << disc.departmentId
                     << "afId:" << afId
                     << "lpId:" << lpId
                     << "hId:" << hId;

            if (disc.departmentId == 0) {
                qDebug() << "[PlxParser] WARNING: departmentId is 0, forcing to 9999";
                disc.departmentId = 9999;
            }

            conn->executeSafe("INSERT INTO DISCIPLINE (discipline_name, attest_form, learning_plan, hours, course, semester, department_id) VALUES (?,?,?,?,?,?,?);",
                              {disc.name, afId, lpId, hId, sem.course, sem.semester, disc.departmentId});
        }
    }
    conn->execute("COMMIT;");
    return true;
}

void PlxParser::setYear(const QString &year) { planInfo["lp_year"] = year; }
