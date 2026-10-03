#ifndef NEWLOADFORM_H
#define NEWLOADFORM_H

#include <QDialog>
#include <QComboBox>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include "sqliteconnector.h"

// Диалог создания новой записи нагрузки с выбором плана, дисциплины, групп и часов.
class NewLoadForm : public QDialog {
    Q_OBJECT
public:
    explicit NewLoadForm(QWidget *parent = nullptr);

private slots:
    void addGroupRow();
    void saveLoad();
    void updateDisciplineList(int lpId);

private:
    QComboBox *lecturerCombo;
    QComboBox *disciplineCombo;
    QVBoxLayout *groupsLayout;
    QTableWidget *hoursTable;
    QPushButton *addGroupBtn;
    QPushButton *saveBtn;

    void loadData();
};

#endif // NEWLOADFORM_H
