#include "universalentityform.h"

// Строим поля диалога по описаниям типов и подключаем стандартную кнопочную панель.
UniversalEntityForm::UniversalEntityForm(const QList<FieldInfo> &fields, const QString &title, QWidget *parent) : QDialog(parent)
{
    setWindowTitle(title);
    auto *layout = new QFormLayout(this);

    for (const auto &info : fields) {
        QWidget *input = nullptr;
        if (info.type == FieldType::Text || info.type == FieldType::Password) {
            auto *le = new QLineEdit(this);
            if (info.type == FieldType::Password) {
                le->setEchoMode(QLineEdit::Password);
            }
            if (info.initialValue.isValid()) {
                le->setText(info.initialValue.toString());
            }
            input = le;
        } else if (info.type == FieldType::Int) {
            auto *sb = new QSpinBox(this);
            sb->setMaximum(100000);
            if (info.initialValue.isValid()) {
                sb->setValue(info.initialValue.toInt());
            }
            input = sb;
        } else if (info.type == FieldType::Double) {
            auto *dsb = new QDoubleSpinBox(this);
            dsb->setMaximum(100000.0);
            dsb->setDecimals(1);
            if (info.initialValue.isValid()) {
                dsb->setValue(info.initialValue.toDouble());
            }
            input = dsb;
        } else if (info.type == FieldType::List) {
            auto *cb = new QComboBox(this);
            int initialIndex = -1;
            for (int i = 0; i < info.options.size(); ++i) {
                QVariant id = (i < info.optionIds.size()) ? info.optionIds[i] : i;
                cb->addItem(info.options[i], id);
                if (info.initialValue.isValid() && id == info.initialValue) {
                    initialIndex = i;
                }
            }
            if (initialIndex != -1) {
                cb->setCurrentIndex(initialIndex);
            }
            input = cb;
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
        else if (auto *dsb = qobject_cast<QDoubleSpinBox*>(w)) values << dsb->value();
        else if (auto *cb = qobject_cast<QComboBox*>(w)) values << cb->currentData();
    }
    return values;
}
