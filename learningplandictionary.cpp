#include "learningplandictionary.h"
#include "plx-parser/plxparser.h"
#include <QFileDialog>
#include <QMessageBox>

LearningPlanDictionary::LearningPlanDictionary(QString windowName) : BaseDictionary(windowName)
{
    table = new QTableView(this);
    get();
    prepareTable();

    mainLayout->addWidget(table);
}

void LearningPlanDictionary::get()
{
    auto data = conn->execute("SELECT lp.lp_id, lp.lp_year, lp.learning_form, s.name "
                             "FROM LEARNING_PLAN lp "
                             "JOIN SPECIALISATION s ON lp.specialisation = s.specialisation_id;");

    if (data.isEmpty())
    {
        qDebug() << "Учебные планы не найдены\n";
    }

    model.clear();
    model.setColumnCount(4);
    model.setHorizontalHeaderLabels({"ID", "Год", "Форма обучения", "Специализация"});

    for (const QVariantMap &row : std::as_const(data)) {
        QString id = row["lp_id"].toString();
        QString year = row["lp_year"].toString();
        QString form = row["learning_form"].toString();
        QString spec = row["name"].toString();

        QStandardItem* itemId = new QStandardItem(id);
        QStandardItem* itemYear = new QStandardItem(year);
        QStandardItem* itemForm = new QStandardItem(form);
        QStandardItem* itemSpec = new QStandardItem(spec);

        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);

        model.appendRow({itemId, itemYear, itemForm, itemSpec});
    }
}

void LearningPlanDictionary::addData()
{
    QList<FieldInfo> fields = {
        {"Год:", FieldType::Int}
    };

    UniversalEntityForm form(fields, this);
    form.setWindowTitle("Импорт учебного плана");

    if (form.exec() == QDialog::Accepted)
    {
        QString year = form.getValues()[0].toString();
        
        QString filePath = QFileDialog::getOpenFileName(this, "Выберите учебный план", "", "Планы (*.plx)");
        if (filePath.isEmpty()) return;

        PlxParser parser;
        parser.setYear(year);
        
        if (parser.parse(filePath)) {
            if (parser.saveToDatabase()) {
                QMessageBox::information(this, "Успех", "Учебный план успешно импортирован");
                get();
            } else {
                QMessageBox::critical(this, "Ошибка", "Не удалось сохранить данные в базу");
            }
        } else {
            QMessageBox::critical(this, "Ошибка", "Ошибка при парсинге файла");
        }
    }
}

void LearningPlanDictionary::removeData()
{
    QModelIndex index = table->currentIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    if (conn->executeSafe("DELETE FROM LEARNING_PLAN WHERE lp_id = ?;", {id})) {
        get();
    }
}

void LearningPlanDictionary::editData()
{
    QModelIndex index = table->currentIndex();
    if (!index.isValid()) return;

    QVariant id = model.data(model.index(index.row(), 0));
    QVariant currentYear = model.data(model.index(index.row(), 1));

    QList<FieldInfo> fields = {
        {"Год:", FieldType::Int}
    };

    UniversalEntityForm form(fields, this);
    form.setWindowTitle("Редактирование учебного плана");
    // Примечание: UniversalEntityForm пока не поддерживает установку начального значения
    
    if (form.exec() == QDialog::Accepted)
    {
        QVariant newYear = form.getValues()[0];
        if (conn->executeSafe("UPDATE LEARNING_PLAN SET lp_year = ? WHERE lp_id = ?;", {newYear, id})) {
            get();
        }
    }
}
