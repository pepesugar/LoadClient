#include "learningplandictionary.h"
#include "plx-parser/plxparser.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSpinBox>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QDate>
#include <QSet>
#include <algorithm>

LearningPlanDictionary::LearningPlanDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

void LearningPlanDictionary::get()
{
    auto data = conn->execute("SELECT lp.lp_id, lp.lp_year, lp.learning_form, s.name, lp.last_update, lp.filename "
                             "FROM LEARNING_PLAN lp "
                             "JOIN SPECIALISATION s ON lp.specialisation = s.specialisation_id "
                             "ORDER BY lp.lp_id DESC;");

    if (data.isEmpty())
    {
        qDebug() << "Учебные планы не найдены\n";
    }

    model.clear();
    model.setColumnCount(6);
    model.setHorizontalHeaderLabels({"ID", "Год", "Форма обучения", "Специализация", "Дата загрузки", "Файл"});

    for (const QVariantMap &row : std::as_const(data)) {
        QList<QStandardItem*> items;
        items << new QStandardItem(row["lp_id"].toString());
        items << new QStandardItem(row["lp_year"].toString());
        items << new QStandardItem(row["learning_form"].toString());
        items << new QStandardItem(row["name"].toString());
        items << new QStandardItem(row["last_update"].toString());
        items << new QStandardItem(row["filename"].toString());

        items[0]->setFlags(items[0]->flags() & ~Qt::ItemIsEditable);

        model.appendRow(items);
    }
}

void LearningPlanDictionary::prepareTable()
{
    BaseDictionary::prepareTable();
    
    // Включаем интерактивный режим для всех колонок
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    
    // Устанавливаем разумные начальные размеры
    table->setColumnWidth(0, 50);  // ID
    table->setColumnWidth(1, 60);  // Год
    table->setColumnWidth(2, 120); // Форма
    table->setColumnWidth(3, 300); // Специализация
    table->setColumnWidth(4, 150); // Дата
    table->setColumnWidth(5, 200); // Файл
    
    table->horizontalHeader()->setStretchLastSection(true);
}

void LearningPlanDictionary::addData()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Импорт учебного плана");
    auto *layout = new QFormLayout(&dialog);

    auto *yearInput = new QSpinBox(&dialog);
    yearInput->setMaximum(100000);
    yearInput->setValue(QDate::currentDate().year());
    layout->addRow("Год:", yearInput);

    auto *fileRow = new QWidget(&dialog);
    auto *fileLayout = new QHBoxLayout(fileRow);
    fileLayout->setContentsMargins(0, 0, 0, 0);
    auto *pathEdit = new QLineEdit(&dialog);
    pathEdit->setReadOnly(true);
    auto *browseBtn = new QPushButton("Обзор...", &dialog);
    fileLayout->addWidget(pathEdit);
    fileLayout->addWidget(browseBtn);
    layout->addRow("Файл плана:", fileRow);

    QString selectedPath;
    connect(browseBtn, &QPushButton::clicked, [&]() {
        QString filePath = QFileDialog::getOpenFileName(&dialog, "Выберите учебный план", "", "Планы (*.plx)");
        if (!filePath.isEmpty()) {
            pathEdit->setText(filePath);
            selectedPath = filePath;
        }
    });

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(buttons);

    if (dialog.exec() == QDialog::Accepted && !selectedPath.isEmpty())
    {
        QString year = QString::number(yearInput->value());
        PlxParser parser;

        if (parser.parse(selectedPath)) {
            parser.setYear(year);
            
            // ПРЕДПРОСМОТР
            QDialog preview(this);
            preview.setWindowTitle("Предпросмотр данных плана");
            preview.resize(1000, 600);
            auto *pLayout = new QVBoxLayout(&preview);
            
            auto *tw = new QTableWidget(&preview);
            auto structured = parser.getStructuredDisciplines();
            
            // Собираем все уникальные коды работ, которые есть в данных
            QSet<QString> workCodes;
            for(auto &d : structured) for(auto &s : d.semesters) {
                for(auto it = s.hoursBreakdown.begin(); it != s.hoursBreakdown.end(); ++it)
                    workCodes.insert(it.key());
            }
            QStringList sortedCodes = workCodes.values();
            std::sort(sortedCodes.begin(), sortedCodes.end());
            
            tw->setColumnCount(4 + sortedCodes.size());
            QStringList headers = {"Дисциплина", "Курс", "Сем.", "Атт."};
            for(const QString &c : sortedCodes) headers << "Код " + c;
            tw->setHorizontalHeaderLabels(headers);
            
            int row = 0;
            for(auto &disc : structured) {
                for(auto &sem : disc.semesters) {
                    tw->insertRow(row);
                    tw->setItem(row, 0, new QTableWidgetItem(disc.name));
                    tw->setItem(row, 1, new QTableWidgetItem(QString::number(sem.course)));
                    tw->setItem(row, 2, new QTableWidgetItem(QString::number(sem.semester)));
                    
                    QStringList atts;
                    for(auto &a : sem.attestations) atts << a.second;
                    tw->setItem(row, 3, new QTableWidgetItem(atts.join(", ")));
                    
                    for(int i=0; i < sortedCodes.size(); ++i) {
                        double val = sem.hoursBreakdown.value(sortedCodes[i], 0);
                        tw->setItem(row, 4 + i, new QTableWidgetItem(QString::number(val)));
                    }
                    row++;
                }
            }
            tw->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
            pLayout->addWidget(tw);
            
            auto *pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &preview);
            pButtons->button(QDialogButtonBox::Ok)->setText("Импортировать в БД");
            connect(pButtons, &QDialogButtonBox::accepted, &preview, &QDialog::accept);
            connect(pButtons, &QDialogButtonBox::rejected, &preview, &QDialog::reject);
            pLayout->addWidget(pButtons);
            
            if (preview.exec() == QDialog::Accepted) {
                if (parser.saveToDatabase()) {
                    QMessageBox::information(this, "Успех", "Учебный план успешно импортирован");
                    get();
                } else {
                    QMessageBox::critical(this, "Ошибка", "Не удалось сохранить данные в базу");
                }
            }
        } else {
            QMessageBox::critical(this, "Ошибка", "Ошибка при парсинге файла");
        }
    }
}

void LearningPlanDictionary::removeData()
{
    auto selectedRows = table->selectionModel()->selectedRows();
    if (selectedRows.isEmpty()) {
        QModelIndex current = table->currentIndex();
        if (current.isValid()) {
            selectedRows.append(current);
        }
    }
    
    if (selectedRows.isEmpty()) return;

    auto reply = QMessageBox::question(this, "Подтверждение",
        QString("Удалить выбранные учебные планы (%1) и все связанные с ними дисциплины, группы и распределения?").arg(selectedRows.size()),
        QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) return;

    QList<QVariant> ids;
    for (const auto& proxyIdx : selectedRows) {
        QModelIndex srcIdx = proxyModel->mapToSource(proxyIdx);
        ids << model.data(model.index(srcIdx.row(), 0));
    }

    for (const auto& id : ids) {
        deleteRecord(id);
    }
    get();
}

bool LearningPlanDictionary::deleteRecord(const QVariant& id)
{
    conn->execute("BEGIN TRANSACTION;");

    // 1. Удаляем нагрузку, связанную с дисциплинами этого плана
    conn->executeSafe("DELETE FROM LOAD WHERE discipline_id IN "
                      "(SELECT discipline_id FROM DISCIPLINE WHERE learning_plan = ?);", {id});

    // 2. Удаляем дисциплины
    conn->executeSafe("DELETE FROM DISCIPLINE WHERE learning_plan = ?;", {id});

    // 3. Удаляем нагрузку, связанную с группами этого плана
    conn->executeSafe("DELETE FROM LOAD WHERE group_id IN "
                      "(SELECT group_id FROM \"GROUP\" WHERE learning_plan_id = ?);", {id});

    // 5. Удаляем данные о студентах для групп этого плана
    conn->executeSafe("DELETE FROM STUDENTS_BY_GROUP WHERE group_id IN "
                      "(SELECT group_id FROM \"GROUP\" WHERE learning_plan_id = ?);", {id});

    // 6. Удаляем группы
    conn->executeSafe("DELETE FROM \"GROUP\" WHERE learning_plan_id = ?;", {id});

    // 7. Удаляем сам учебный план
    bool ok = conn->executeSafe("DELETE FROM LEARNING_PLAN WHERE lp_id = ?;", {id});

    conn->execute("COMMIT;");

    return ok;
}

void LearningPlanDictionary::editData()
{
    QModelIndex index = currentSourceIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));

    QList<FieldInfo> fields = {
        {"Год:", FieldType::Int}
    };

    UniversalEntityForm form(fields, "Редактирование учебного плана", this);
    
    if (form.exec() == QDialog::Accepted)
    {
        QVariant newYear = form.getValues()[0];
        QString lastUpdate = QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm:ss");
        if (conn->executeSafe("UPDATE LEARNING_PLAN SET lp_year = ?, last_update = ? WHERE lp_id = ?;", {newYear, lastUpdate, id})) {
            get();
        }
    }
}
