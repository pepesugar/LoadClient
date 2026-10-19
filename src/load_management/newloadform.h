#ifndef NEWLOADFORM_H
#define NEWLOADFORM_H

#include <QDialog>
#include <QComboBox>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include "dbconnector.h"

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
    QPushButton *cancelBtn;

    void loadData();
};

#endif // NEWLOADFORM_H
