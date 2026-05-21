#include "learningplandictionary.h"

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
    auto specs = conn->execute("SELECT specialisation_id, name FROM SPECIALISATION;");
    QStringList specNames;
    QList<QVariant> specIds;
    for (const auto &s : specs) {
        specNames << s["name"].toString();
        specIds << s["specialisation_id"];
    }

    QList<FieldInfo> fields = {
        {"Год:", FieldType::Int},
        {"Форма обучения:", FieldType::Text},
        {"Специализация:", FieldType::List, specNames, specIds}
    };

    UniversalEntityForm form(fields, "Добавление записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        if (conn->executeSafe("INSERT INTO LEARNING_PLAN (lp_year, learning_form, specialisation) VALUES (?, ?, ?);", data)) {
            get();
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

    int row = index.row();
    QVariant id = model.data(model.index(row, 0));
    QVariant oldYear = model.data(model.index(row, 1));
    QVariant oldForm = model.data(model.index(row, 2));
    
    auto currentSpecRes = conn->execute("SELECT specialisation FROM LEARNING_PLAN WHERE lp_id = " + id.toString());
    QVariant oldSpecId = currentSpecRes.isEmpty() ? QVariant() : currentSpecRes[0]["specialisation"];

    auto specs = conn->execute("SELECT specialisation_id, name FROM SPECIALISATION;");
    QStringList specNames;
    QList<QVariant> specIds;
    for (const auto &s : specs) {
        specNames << s["name"].toString();
        specIds << s["specialisation_id"];
    }

    QList<FieldInfo> fields = {
        {"Год:", FieldType::Int, {}, {}, oldYear},
        {"Форма обучения:", FieldType::Text, {}, {}, oldForm},
        {"Специализация:", FieldType::List, specNames, specIds, oldSpecId}
    };

    UniversalEntityForm form(fields, "Редактирование записи", this);
    if (form.exec() == QDialog::Accepted)
    {
        QList<QVariant> data = form.getValues();
        data << id;
        if (conn->executeSafe("UPDATE LEARNING_PLAN SET lp_year = ?, learning_form = ?, specialisation = ? WHERE lp_id = ?;", data)) {
            get();
        }
    }
}
