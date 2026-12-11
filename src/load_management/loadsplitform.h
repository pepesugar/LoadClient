#ifndef LOADSPLITFORM_H
#define LOADSPLITFORM_H

#include <QCheckBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QList>
#include <QPushButton>

#include "dbconnector.h"
#include "loaddistributormodel.h"

// Диалог размножения строки нагрузки: для каждого вида занятий показывает остаток часов,
// позволяет отметить виды и указать, сколько часов вынести в новую строку-дубликат.
class LoadSplitForm : public QDialog
{
    Q_OBJECT

public:
    explicit LoadSplitForm(const LoadRow &row, QWidget *parent = nullptr);

    // Часы, выбранные к выносу в дубликат (по отмеченным видам занятий).
    WorkHours takenHours() const;

private:
    struct HourItem {
        QCheckBox *check = nullptr;
        QDoubleSpinBox *spin = nullptr;
        QLabel *remainder = nullptr;
    };

    QList<HourItem> m_items;
    QPushButton *m_saveButton = nullptr;

    // Кнопка «Размножить» доступна, только если вынесено хотя бы что-то.
    void updateSaveState();
};

#endif // LOADSPLITFORM_H
