#ifndef NEWSTREAMFORM_H
#define NEWSTREAMFORM_H

#include <QDialog>
#include <QComboBox>
#include <QListWidget>
#include <QLineEdit>
#include "dbconnector.h"

class NewStreamForm : public QDialog
{
    Q_OBJECT
public:
    explicit NewStreamForm(QWidget *parent = nullptr);

private slots:
    void saveStream();

private:
    QComboBox *lecturerCombo;
    QLineEdit *nameEdit;
    QListWidget *groupsList;
    QListWidget *disciplinesList;
};

#endif
