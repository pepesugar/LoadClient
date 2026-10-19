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

// Инициализируем окно справочника и загружаем его первоначальное состояние.
LearningPlanDictionary::LearningPlanDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

// Читаем строки справочника из SQLite и полностью обновляем модель таблицы.
void LearningPlanDictionary::get()
{
    auto data = conn->execute("SELECT lp.lp_id, lp.lp_year, lf.lf_name as learning_form, el.el_name as education_level, COALESCE(NULLIF(s.short_name, ''), s.name) as name, lp.last_update, lp.filename "
                             "FROM LEARNING_PLAN lp "
                             "JOIN SPECIALISATION s ON lp.specialisation = s.specialisation_id "
                             "LEFT JOIN LEARNING_FORM lf ON lp.learning_form = lf.lf_id "
                             "LEFT JOIN EDUCATION_LEVEL el ON lp.education_level = el.el_id "
                             "ORDER BY lp.lp_id DESC;");

    if (data.isEmpty())
    {
        qDebug() << "Учебные планы не найдены\n";
    }

    model.removeRows(0, model.rowCount());
    model.setColumnCount(7);
    model.setHorizontalHeaderLabels({"ID", "Год", "Форма обучения", "Уровень образования", "Специализация", "Дата загрузки", "Файл"});

    for (const QVariantMap &row : std::as_const(data)) {
        QList<QStandardItem*> items;
        items << new QStandardItem(row["lp_id"].toString());
        items << new QStandardItem(row["lp_year"].toString());
        items << new QStandardItem(row["learning_form"].toString());
        items << new QStandardItem(row["education_level"].toString());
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
    
    table->setColumnWidth(0, 50);
    table->setColumnWidth(1, 60);
    table->setColumnWidth(2, 120);
    table->setColumnWidth(3, 150);
    table->setColumnWidth(4, 250);
    table->setColumnWidth(5, 150);
    table->setColumnWidth(6, 200);
    
    table->horizontalHeader()->setStretchLastSection(true);
}

// Показываем форму новой записи и добавляем введённые значения в SQLite.
void LearningPlanDictionary::addData()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Импорт учебного плана");
    auto *layout = new QFormLayout(&dialog);


    auto *fileRow = new QWidget(&dialog);
    auto *fileLayout = new QHBoxLayout(fileRow);
    fileLayout->setContentsMargins(0, 0, 0, 0);
    auto *pathEdit = new QLineEdit(&dialog);
    pathEdit->setReadOnly(true);
    pathEdit->setPlaceholderText("Выберите один или несколько файлов...");
    auto *browseBtn = new QPushButton("Обзор...", &dialog);
    fileLayout->addWidget(pathEdit);
    fileLayout->addWidget(browseBtn);
    layout->addRow("Файлы планов:", fileRow);

    QStringList selectedPaths;
    connect(browseBtn, &QPushButton::clicked, [&]() {
        QStringList filePaths = QFileDialog::getOpenFileNames(&dialog, "Выберите учебные планы", "", "Планы (*.plx)");
        if (!filePaths.isEmpty()) {
            pathEdit->setText(QString("Выбрано файлов: %1").arg(filePaths.size()));
            selectedPaths = filePaths;
        }
    });

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(buttons);

    if (dialog.exec() == QDialog::Accepted && !selectedPaths.isEmpty())
    {
        int successCount = 0;
        int failCount = 0;

        for (const QString &path : selectedPaths) {
            PlxParser parser;
            if (parser.parse(path)) {
                if (parser.saveToDatabase()) {
                    successCount++;
                } else {
                    failCount++;
                }
            } else {
                failCount++;
            }
        }

        if (failCount == 0) {
            QMessageBox::information(this, "Успех", QString("Успешно импортировано планов: %1").arg(successCount));
        } else {
            QMessageBox::warning(this, "Завершено с ошибками", 
                                 QString("Импортировано: %1\nОшибок: %2").arg(successCount).arg(failCount));
        }
        get();
    }
}

// Обрабатываем специальное удаление справочника с учётом связанных записей.
void LearningPlanDictionary::removeData()
{
    removeSelectedData("Удалить выбранные учебные планы и все связанные с ними дисциплины, группы и распределения?");
}

// Удаляем запись по первичному ключу и сообщаем вызывающему коду результат.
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

// Получаем выбранную строку, редактируем её через форму и сохраняем изменения.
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
