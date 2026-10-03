#include "plxparser.h"
#include "../src/db_connector/sqliteconnector.h"
#include <QFile>
#include <QDebug>
#include <QXmlStreamReader>
#include <QDateTime>
#include <QFileInfo>
#include <algorithm>
#include <cstdio>

#include <iostream>

// Конструктор оставляет парсер готовым к заполнению данными очередного файла.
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
    learningFormsMap.clear();
    educationLevelsMap.clear();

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
                    if (dNameVal.startsWith("Элективные дисциплины") || dNameVal.startsWith("Модуль")) {
                        qDebug() << "[PlxParser] Skipping meta-entry:" << dNameVal;
                        continue;
                    }

                    int code = qAbs(dCodeVal.toInt());
                    QString deptCode = attrs.value("КодКафедры").toString();
                    int dId = deptCode.isEmpty() ? 9999 : qAbs(deptCode.toInt());
                    
                    if (dId == 9999) {
                        qDebug() << "[PlxParser] WARNING: Discipline" << dNameVal << "has no department code assigned (mapped to 9999).";
                    }
                    
                    if (code != 0) {
                        disciplinesMap[code] = dNameVal;
                        std::cout << "[PlxParser] Mapped discipline: " << code << " -> " << dNameVal.toStdString() << " DeptCode: " << (deptCode.isEmpty() ? "EMPTY" : deptCode.toStdString()) << std::endl;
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

                if (!amountVal.isEmpty()) {
                    QString objCodeVal = attrs.value("КодОбъекта").toString();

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
            if (name == "Титул" || name == "План" || name == "Документ" || name == "УчебныйПлан" || name == "ООП" || name == "Планы" || name == "Факультеты" ) {
                if (planInfo.value("lp_year").toString().isEmpty()) {
                    QString year = attrs.value("ГодНачалаПодготовки").toString();
                    if (year.isEmpty()) year = attrs.value("Год").toString();
                    planInfo["lp_year"] = year;
                }
                
                if (planInfo.value("specialisation").toString().isEmpty()) {
                    QString spec = attrs.value("Название").toString();
                    planInfo["specialisation"] = spec;
                }
                
                if (planInfo.value("specialisation_code").toString().isEmpty()) {
                    QString code = attrs.value("Шифр").toString();
                    if (code.isEmpty()) code = attrs.value("Код").toString();
                    planInfo["specialisation_code"] = code;
                }

                if (name == "ООП") {
                    QString elCode = attrs.value("УровеньОбразования").toString();
                    if (!elCode.isEmpty()) {
                        planInfo["selected_el_id_oop"] = elCode.toInt();
                    }
                }

                if (name == "Документ") {
                    QString lfCode = attrs.value("КодФормыОбучения").toString();
                    if (!lfCode.isEmpty()) {
                        planInfo["selected_lf_id"] = lfCode.toInt();
                    }
                    QString elCodeDoc = attrs.value("КодУровняОбразования").toString();
                    if (!elCodeDoc.isEmpty()) {
                        planInfo["selected_el_id_doc"] = elCodeDoc.toInt();
                    }
                }

                if (name == "Факультеты")
                {
                    QString type = attrs.value("Тип").toString();
                    QString institute = attrs.value("Факультет").toString();
                    type += institute;

                    if (!type.isEmpty())
                    {
                        planInfo["type_institute"] = type;
                    }
                }
            }

            if (name == "ФормаОбучения") {
                int code = attrs.value("Код").toInt();
                QString lfName = attrs.value("ФормаОбучения").toString();
                if (code != 0 && !lfName.isEmpty()) {
                    learningFormsMap[code] = lfName;
                }
            }

            if (name == "Уровень_образования") {
                int code = attrs.value("Код_записи").toInt();
                QString elName = attrs.value("Уровень").toString();
                if (code != 0 && !elName.isEmpty()) {
                    educationLevelsMap[code] = elName;
                }
            }
        }
    }

    if (planInfo.contains("selected_lf_id")) {
        int id = planInfo["selected_lf_id"].toInt();
        if (learningFormsMap.contains(id)) {
            planInfo["learning_form_name"] = learningFormsMap[id];
            qDebug() << "[PlxParser] Selected learning form:" << learningFormsMap[id] << "(code" << id << ")";
        }
    }

    int elIdToResolve = -1;
    if (planInfo.contains("selected_el_id_doc")) {
        elIdToResolve = planInfo["selected_el_id_doc"].toInt();
    } else if (planInfo.contains("selected_el_id_oop")) {
        elIdToResolve = planInfo["selected_el_id_oop"].toInt();
    }

    if (elIdToResolve != -1) {
        if (educationLevelsMap.contains(elIdToResolve)) {
            planInfo["education_level_name"] = educationLevelsMap[elIdToResolve];
            qDebug() << "[PlxParser] Selected education level:" << educationLevelsMap[elIdToResolve] << "(code" << elIdToResolve << ")";
        }
    }

    file.close();
}

void PlxParser::processPlanEntries()
{
    qDebug() << "[PlxParser] Total raw entries found:" << rawPlanEntries.size();
    
    for (const auto &entry : rawPlanEntries) {
        int dCode = qAbs(entry.discCode);
        
        if (!disciplinesMap.contains(dCode)) {
            continue;
        }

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

        // Собираем формы аттестации (коды 1-9)
        if (entry.workKindCode >= WorkKind::Exam && entry.workKindCode <= WorkKind::Essay) {
            QString attName;
            switch(entry.workKindCode) {
                case WorkKind::Exam: attName = "Экзамен"; break;
                case WorkKind::Credit: attName = "Зачет"; break;
                case WorkKind::CreditWithGrade: attName = "Зачет с оценкой"; break;
                case WorkKind::CourseProject: attName = "Курсовой проект"; break;
                case WorkKind::CourseWork: attName = "Курсовая работа"; break;
                case WorkKind::ControlWork: attName = "Контрольная работа"; break;
                case WorkKind::HomeControlWork: attName = "Домашняя контрольная работа"; break;
                case WorkKind::Grade: attName = "Оценка"; break;
                case WorkKind::Essay: attName = "Эссе"; break;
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
    
    qDebug() << "[PlxParser] Disciplines before phantom filtering:" << structuredDisciplines.size();

    auto it = structuredDisciplines.begin();
    while (it != structuredDisciplines.end()) {
        double totalHours = 0;
        bool hasAttestation = false;
        
        auto semIt = it.value().semesters.begin();
        while (semIt != it.value().semesters.end()) {
            double semHours = 0;
            for (auto hit = semIt.value().hoursBreakdown.begin(); hit != semIt.value().hoursBreakdown.end(); ++hit) {
                int wk = hit.key().toInt();
                if (wk != WorkKind::ZET && wk != WorkKind::TotalHours && wk != WorkKind::ReattestedHours) {
                    semHours += hit.value();
                }
            }
            if (semHours < 15.0 && semIt.value().attestations.isEmpty()) {
                semIt = it.value().semesters.erase(semIt);
            } else {
                totalHours += semHours;
                if (!semIt.value().attestations.isEmpty()) {
                    hasAttestation = true;
                }
                ++semIt;
            }
        }

        if (it.value().semesters.isEmpty() || (totalHours < 5.0 && !hasAttestation)) {
            qDebug() << "[PlxParser] Removing phantom discipline:" << it.value().name << "Total Hours:" << totalHours;
            it = structuredDisciplines.erase(it);
        } else {
            ++it;
        }
    }
    
    qDebug() << "[PlxParser] Disciplines final count:" << structuredDisciplines.size();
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

    QString lfName = planInfo.value("learning_form_name", "Очная").toString();
    auto lfRes = conn->execute("SELECT lf_id FROM LEARNING_FORM WHERE lf_name=?;", {lfName});
    int lfId;
    if (lfRes.isEmpty()) {
        conn->executeSafe("INSERT INTO LEARNING_FORM (lf_name) VALUES (?);", {lfName});
        lfId = conn->execute("SELECT last_insert_rowid() as id;").first()["id"].toInt();
    } else lfId = lfRes.first()["lf_id"].toInt();

    QString elName = planInfo.value("education_level_name", "Не указан").toString();
    auto elRes = conn->execute("SELECT el_id FROM EDUCATION_LEVEL WHERE el_name=?;", {elName});
    int elId;
    if (elRes.isEmpty()) {
        conn->executeSafe("INSERT INTO EDUCATION_LEVEL (el_name) VALUES (?);", {elName});
        elId = conn->execute("SELECT last_insert_rowid() as id;").first()["id"].toInt();
    } else elId = elRes.first()["el_id"].toInt();

    conn->executeSafe("INSERT INTO LEARNING_PLAN (lp_year, learning_form, specialisation, last_update, filename, education_level) VALUES (?,?,?,?,?,?);",
                      {lpYear, lfId, sId, lastUpdate, filename, elId});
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
            if (sem.hoursBreakdown.value(QString::number(WorkKind::Exam), 0) > 0 && !atts.contains("Экзамен")) {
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

            double lec = sem.hoursBreakdown.value(QString::number(WorkKind::Lectures), 0);
            double pr = sem.hoursBreakdown.value(QString::number(WorkKind::PracticalClasses), 0) + 
                        sem.hoursBreakdown.value(QString::number(WorkKind::Seminars), 0) + 
                        sem.hoursBreakdown.value(QString::number(WorkKind::ClassroomHours), 0);
            double lab = sem.hoursBreakdown.value(QString::number(WorkKind::LaboratoryClasses), 0);
            double tests = sem.hoursBreakdown.value(QString::number(WorkKind::ControlHours), 0) + 
                           sem.hoursBreakdown.value(QString::number(WorkKind::ControlWorkHours), 0);
            double consult = sem.hoursBreakdown.value(QString::number(WorkKind::Consultations), 0) + 
                             sem.hoursBreakdown.value(QString::number(WorkKind::ConsultationsBy), 0);
            double review = sem.hoursBreakdown.value(QString::number(WorkKind::Reviewing), 0) + 
                            sem.hoursBreakdown.value(QString::number(WorkKind::ExternalReviewing), 0);
            double self_study = sem.hoursBreakdown.value(QString::number(WorkKind::SelfStudy), 0);
            double ex = sem.hoursBreakdown.value(QString::number(WorkKind::Exam), 0);
            double cpc = sem.hoursBreakdown.value(QString::number(WorkKind::IndividualClasses), 0);
            
            // Если код 1 (экзамен) равен 1, скорее всего это флаг, а не часы
            double ex_hours = (ex > 1.5) ? ex : 0; 

            double total = sem.hoursBreakdown.value(QString::number(WorkKind::TotalHours), 0);
            if (total == 0) total = sem.hoursBreakdown.value("100", 0);
            if (total == 0) total = sem.hoursBreakdown.value(QString::number(WorkKind::GroupExercises), 0);

            if (total == 0) {
                total = lec + pr + lab + tests + consult + ex_hours + cpc + review + self_study;
            }

            if (lec == 0 && pr == 0 && lab == 0 && ex_hours == 0 && total > 0) {
                 tests = total; // Fallback for specific plans where only total is given
            }

            int hId = conn->getOrCreateHours(lec, pr, lab, tests, consult, ex_hours, total, review, self_study);

            qDebug() << "[PlxParser] Inserting discipline:" << disc.name 
                     << "deptId:" << disc.departmentId
                     << "afId:" << afId
                     << "lpId:" << lpId
                     << "hId:" << hId;

            if (disc.departmentId == 0) {
                qDebug() << "[PlxParser] WARNING: departmentId is 0, forcing to 9999";
                disc.departmentId = 9999;
            }

            // Проверка и создание кафедры, если она отсутствует
            if (disc.departmentId != 0 && disc.departmentId != 9999) {
                auto dRes = conn->execute("SELECT department_id FROM DEPARTMENT WHERE department_id=?;", {disc.departmentId});
                if (dRes.isEmpty()) {
                    QString deptName = "Кафедра №" + QString::number(disc.departmentId);
                    conn->executeSafe("INSERT INTO DEPARTMENT (department_id, name) VALUES (?, ?);", {disc.departmentId, deptName});
                    std::cout << "[PlxParser] Auto-created department: " << disc.departmentId << std::endl;
                }
            }

            conn->executeSafe("INSERT INTO DISCIPLINE (discipline_name, attest_form, learning_plan, hours, course, semester, department_id) VALUES (?,?,?,?,?,?,?);",
                              {disc.name, afId, lpId, hId, sem.course, sem.semester, disc.departmentId});
        }
    }
    conn->execute("COMMIT;");
    return true;
}

void PlxParser::setYear(const QString &year) { planInfo["lp_year"] = year; }
