#include "newloadform.h"
#include <QMessageBox>

// Создаём форму импорта нагрузки: план, дисциплина, группы и значения часов.
NewLoadForm::NewLoadForm(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Создание нагрузки");
    setModal(true);
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    lecturerCombo = new QComboBox();
    disciplineCombo = new QComboBox();
    // Делаем дисциплины доступными
    disciplineCombo->setEnabled(true);
    
    groupsLayout = new QVBoxLayout();
    hoursTable = new QTableWidget(1, 6);
    hoursTable->setHorizontalHeaderLabels({"Лекции", "Семинары", "Лаб", "Зачет", "Конс", "Экз"});
    
    addGroupBtn = new QPushButton("Добавить группу");
    saveBtn = new QPushButton("Сохранить");
    cancelBtn = new QPushButton("Отмена");

    mainLayout->addWidget(new QLabel("Преподаватель:"));
    mainLayout->addWidget(lecturerCombo);
    mainLayout->addWidget(new QLabel("Дисциплина:"));
    mainLayout->addWidget(disciplineCombo);
    mainLayout->addWidget(new QLabel("Группы:"));
    mainLayout->addLayout(groupsLayout);
    mainLayout->addWidget(addGroupBtn);
    mainLayout->addWidget(new QLabel("Часы:"));
    mainLayout->addWidget(hoursTable);
    auto *buttonsLayout = new QHBoxLayout();
    buttonsLayout->addStretch();
    buttonsLayout->addWidget(saveBtn);
    buttonsLayout->addWidget(cancelBtn);
    mainLayout->addLayout(buttonsLayout);

    connect(addGroupBtn, &QPushButton::clicked, this, &NewLoadForm::addGroupRow);
    connect(saveBtn, &QPushButton::clicked, this, &NewLoadForm::saveLoad);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    loadData();
    addGroupRow();
    lecturerCombo->setFocus();
    resize(560, 620);
}

void NewLoadForm::loadData() {
    DbConnector* conn = DbConnector::instance();
    auto lecturers = conn->execute("SELECT l.lecturer_id, u.surname || ' ' || u.name || ' ' || u.third_name as fio FROM LECTURER l JOIN USER u ON l.user_id = u.user_id");
    for(const auto &l : lecturers) {
        lecturerCombo->addItem(l["fio"].toString(), l["lecturer_id"].toInt());
    }

    auto disciplines = conn->execute("SELECT discipline_id, discipline_name FROM DISCIPLINE");
    for(const auto &d : disciplines) {
        disciplineCombo->addItem(d["discipline_name"].toString(), d["discipline_id"].toInt());
    }
}

void NewLoadForm::addGroupRow() {
    DbConnector* conn = DbConnector::instance();
    QComboBox *groupCombo = new QComboBox();
    auto groups = conn->execute("SELECT group_id, name, learning_plan_id FROM \"GROUP\"");
    for(const auto &g : groups) {
        groupCombo->addItem(g["name"].toString(), g["group_id"].toInt());
    }
    
    connect(groupCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        QComboBox* senderCombo = qobject_cast<QComboBox*>(sender());
        if (senderCombo) {
            const int groupId = senderCombo->itemData(index).toInt();
            auto plan = DbConnector::instance()->execute(
                "SELECT learning_plan_id FROM \"GROUP\" WHERE group_id = ?;", {groupId});
            if (!plan.isEmpty()) {
                updateDisciplineList(plan.first()["learning_plan_id"].toInt());
            }
            senderCombo->setProperty("groupId", groupId);
        }
    });

    groupsLayout->addWidget(groupCombo);
    
    // Принудительно вызываем обновление для первой группы
    if (groupCombo->count() > 0) {
        const int groupId = groupCombo->itemData(0).toInt();
        auto plan = DbConnector::instance()->execute(
            "SELECT learning_plan_id FROM \"GROUP\" WHERE group_id = ?;", {groupId});
        if (!plan.isEmpty()) {
            updateDisciplineList(plan.first()["learning_plan_id"].toInt());
        }
        groupCombo->setProperty("groupId", groupId);
    }
}

void NewLoadForm::updateDisciplineList(int lpId) {
    DbConnector* conn = DbConnector::instance();
    disciplineCombo->clear();
    auto disciplines = conn->execute("SELECT d.discipline_id, "
                                     "d.discipline_name || ' (Курс ' || d.course || ', Сем ' || d.semester || ', Аттестация: ' || IFNULL(af.af_name, 'нет') || ')' as display_name "
                                     "FROM DISCIPLINE d "
                                     "LEFT JOIN ATTEST_FORM af ON d.attest_form = af.af_id "
                                     "WHERE d.learning_plan = ?", {lpId});
    for(const auto &d : disciplines) {
        disciplineCombo->addItem(d["display_name"].toString(), d["discipline_id"].toInt());
    }
}

void NewLoadForm::saveLoad() {
    DbConnector* conn = DbConnector::instance();
    if (lecturerCombo->currentData().toInt() <= 0 ||
        disciplineCombo->currentData().toInt() <= 0 ||
        groupsLayout->count() == 0) {
        QMessageBox::warning(this, "Нагрузка",
                             "Выберите преподавателя, занятие и хотя бы одну группу.");
        return;
    }

    conn->execute("BEGIN TRANSACTION;");

    double l = hoursTable->item(0, 0) ? hoursTable->item(0, 0)->text().toDouble() : 0;
    double s = hoursTable->item(0, 1) ? hoursTable->item(0, 1)->text().toDouble() : 0;
    double lab = hoursTable->item(0, 2) ? hoursTable->item(0, 2)->text().toDouble() : 0;
    double t = hoursTable->item(0, 3) ? hoursTable->item(0, 3)->text().toDouble() : 0;
    double c = hoursTable->item(0, 4) ? hoursTable->item(0, 4)->text().toDouble() : 0;
    double e = hoursTable->item(0, 5) ? hoursTable->item(0, 5)->text().toDouble() : 0;

    int hoursId = conn->getOrCreateHours(l, s, lab, t, c, e);

    for (int i = 0; i < groupsLayout->count(); ++i) {
        QComboBox *cb = qobject_cast<QComboBox*>(groupsLayout->itemAt(i)->widget());
        if (!cb) continue;
        if (cb->property("groupId").toInt() <= 0) {
            QMessageBox::warning(this, "Нагрузка", "Не удалось определить выбранную группу.");
            conn->execute("ROLLBACK;");
            return;
        }

        if (!conn->executeSafe("INSERT INTO LOAD (lecturer_id, group_id, discipline_id, hours_id) VALUES (?, ?, ?, ?)",
                               {lecturerCombo->currentData(), cb->property("groupId"), disciplineCombo->currentData(), hoursId})) {
            QMessageBox::critical(this, "Ошибка", "Не удалось сохранить запись для группы " + cb->currentText());
            conn->execute("ROLLBACK;");
            return;
        }
    }

    conn->execute("COMMIT;");
    accept();
}
