#include "newstreamform.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QMessageBox>

NewStreamForm::NewStreamForm(QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Создание лекционного потока");
    setModal(true);
    auto *layout = new QFormLayout(this);
    lecturerCombo = new QComboBox(this);
    nameEdit = new QLineEdit(this);
    groupsList = new QListWidget(this);
    disciplinesList = new QListWidget(this);
    groupsList->setSelectionMode(QAbstractItemView::MultiSelection);
    disciplinesList->setSelectionMode(QAbstractItemView::MultiSelection);

    DbConnector *db = DbConnector::instance();
    for (const auto &row : db->execute(
             "SELECT l.lecturer_id, u.surname || ' ' || u.name || ' ' || IFNULL(u.third_name, '') AS fio "
             "FROM LECTURER l JOIN USER u ON l.user_id = u.user_id ORDER BY fio;")) {
        lecturerCombo->addItem(row["fio"].toString(), row["lecturer_id"]);
    }
    for (const auto &row : db->execute(
             "SELECT g.group_id, g.name || ' [' || IFNULL(lp.lp_year, '') || ']' AS label "
             "FROM \"GROUP\" g LEFT JOIN LEARNING_PLAN lp ON lp.lp_id = g.learning_plan_id ORDER BY g.name;")) {
        auto *item = new QListWidgetItem(row["label"].toString(), groupsList);
        item->setData(Qt::UserRole, row["group_id"]);
    }
    for (const auto &row : db->execute(
             "SELECT d.discipline_id, d.discipline_name || ' [' || IFNULL(lp.lp_year, '') || ']' AS label "
             "FROM DISCIPLINE d LEFT JOIN LEARNING_PLAN lp ON lp.lp_id = d.learning_plan "
             "ORDER BY d.discipline_name;")) {
        auto *item = new QListWidgetItem(row["label"].toString(), disciplinesList);
        item->setData(Qt::UserRole, row["discipline_id"]);
    }

    layout->addRow("Преподаватель:", lecturerCombo);
    layout->addRow("Название потока:", nameEdit);
    layout->addRow("Группы потока:", groupsList);
    layout->addRow("Дисциплины:", disciplinesList);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &NewStreamForm::saveStream);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addRow(buttons);
    nameEdit->setFocus();
    resize(520, 620);
}

void NewStreamForm::saveStream()
{
    QList<int> groupIds;
    for (auto *item : groupsList->selectedItems()) {
        groupIds.append(item->data(Qt::UserRole).toInt());
    }
    QList<int> disciplineIds;
    for (auto *item : disciplinesList->selectedItems()) {
        disciplineIds.append(item->data(Qt::UserRole).toInt());
    }

    if (lecturerCombo->currentData().toInt() <= 0 || groupIds.isEmpty() || disciplineIds.isEmpty()) {
        QMessageBox::warning(this, "Поток", "Выберите преподавателя, хотя бы одну группу и дисциплину.");
        return;
    }

    if (DbConnector::instance()->createLectureStream(
            lecturerCombo->currentData().toInt(), nameEdit->text().trimmed(), groupIds, disciplineIds) < 0) {
        QMessageBox::critical(this, "Поток", "Не удалось сохранить поток.");
        return;
    }
    accept();
}
