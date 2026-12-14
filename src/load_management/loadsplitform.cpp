#include "loadsplitform.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>

namespace {

// Названия видов занятий в порядке полей часов (совпадают с колонками таблицы нагрузки).
const char *const kHourNames[6] = {
    "Лекции", "Семинары/практики", "Лабораторные", "Зачёт", "Консультации", "Экзамен"
};

} // namespace

LoadSplitForm::LoadSplitForm(const LoadRow &row, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Размножение строки нагрузки");
    setModal(true);

    // Остаток часов строки по видам занятий: после размножения он уже уменьшен на дубликаты.
    const double remainders[6] = {
        row.lectures, row.seminars, row.labs, row.tests, row.consult, row.exam
    };

    auto *mainLayout = new QVBoxLayout(this);
    auto *info = new QLabel(QString("Дисциплина: %1\nГруппа: %2").arg(row.disciplineName, row.groupName));
    mainLayout->addWidget(info);

    auto *grid = new QGridLayout();
    grid->addWidget(new QLabel("Вид занятий"), 0, 0);
    grid->addWidget(new QLabel("Осталось"), 0, 1);
    grid->addWidget(new QLabel("Вынести"), 0, 2);

    for (int i = 0; i < 6; ++i) {
        HourItem item;
        item.check = new QCheckBox(kHourNames[i]);
        item.remainder = new QLabel(QString::number(remainders[i]));
        item.spin = new QDoubleSpinBox();
        item.spin->setDecimals(2);
        item.spin->setRange(0.0, remainders[i]);
        item.spin->setValue(remainders[i]);

        // Виды занятий без остатка часов делить нельзя.
        const bool hasHours = remainders[i] > 0.0;
        item.check->setEnabled(hasHours);
        item.check->setChecked(hasHours);
        item.spin->setEnabled(hasHours);

        connect(item.check, &QCheckBox::toggled, item.spin, &QDoubleSpinBox::setEnabled);
        connect(item.check, &QCheckBox::toggled, this, &LoadSplitForm::updateSaveState);
        connect(item.spin, &QDoubleSpinBox::valueChanged, this, &LoadSplitForm::updateSaveState);

        grid->addWidget(item.check, i + 1, 0);
        grid->addWidget(item.remainder, i + 1, 1);
        grid->addWidget(item.spin, i + 1, 2);
        m_items.append(item);
    }
    mainLayout->addLayout(grid);

    auto *buttonsLayout = new QHBoxLayout();
    buttonsLayout->addStretch();
    m_saveButton = new QPushButton("Размножить");
    auto *cancelButton = new QPushButton("Отмена");
    buttonsLayout->addWidget(m_saveButton);
    buttonsLayout->addWidget(cancelButton);
    mainLayout->addLayout(buttonsLayout);

    connect(m_saveButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

    updateSaveState();
    resize(420, 320);
}

WorkHours LoadSplitForm::takenHours() const
{
    double values[6] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    for (int i = 0; i < m_items.size() && i < 6; ++i) {
        if (m_items[i].check->isChecked()) values[i] = m_items[i].spin->value();
    }

    WorkHours taken;
    taken.lectures = values[0];
    taken.seminars = values[1];
    taken.labs = values[2];
    taken.tests = values[3];
    taken.consult = values[4];
    taken.exam = values[5];
    return taken;
}

void LoadSplitForm::updateSaveState()
{
    const WorkHours taken = takenHours();
    const double sum = taken.lectures + taken.seminars + taken.labs + taken.tests + taken.consult + taken.exam;
    m_saveButton->setEnabled(sum > 0.0);
}
