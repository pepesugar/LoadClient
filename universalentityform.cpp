#include "universalentityform.h"

UniversalEntityForm::UniversalEntityForm(const QList<FieldInfo> &fields, QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Добавление записи");
    auto *layout = new QFormLayout(this); // Выравнивание компонентов формы

    for (const auto &info : fields) {
        QWidget *input = nullptr;
        if (info.type == FieldType::Text) input = new QLineEdit(this);
        else if (info.type == FieldType::Int) {
            auto *sb = new QSpinBox(this);
            sb->setMaximum(100000);
            input = sb;
        }

        if (input) {
            layout->addRow(info.label, input);
            inputs.append(input); // Сохраняем указатели для получения данных
        }
    }

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addRow(buttons);
}

QList<QVariant> UniversalEntityForm::getValues() const
{
    QList<QVariant> values;
    for (auto *w : inputs) {
        if (auto *le = qobject_cast<QLineEdit*>(w)) values << le->text();
        else if (auto *sb = qobject_cast<QSpinBox*>(w)) values << sb->value();
    }
    return values;
}
