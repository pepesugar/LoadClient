#include "universalentityform.h"
#include <QPushButton>
#include <QMessageBox>
#include <utility>

// Строим поля диалога по описаниям типов и подключаем стандартную кнопочную панель.
UniversalEntityForm::UniversalEntityForm(const QList<FieldInfo> &fields, const QString &title, QWidget *parent) : QDialog(parent)
{
    setWindowTitle(title);
    setModal(true);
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
            cb->setEnabled(!info.options.isEmpty());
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

            if (info.options.isEmpty()) {
                auto *createButton = new QPushButton("Создать запись", this);
                createButton->setEnabled(true);
                connect(createButton, &QPushButton::clicked, this, [this, cb, info, createButton]() mutable {
                    if (!info.createOption) {
                        QMessageBox::information(
                            this, "Список пуст",
                            "Для этого списка нет доступной формы создания. "
                            "Сначала добавьте запись в соответствующем справочнике.");
                        return;
                    }
                    if (!info.createOption()) return;

                    QStringList options;
                    QList<QVariant> optionIds;
                    if (info.reloadOptions) {
                        info.reloadOptions(options, optionIds);
                    }
                    cb->clear();
                    for (int i = 0; i < options.size(); ++i) {
                        cb->addItem(options[i], i < optionIds.size() ? optionIds[i] : i);
                    }
                    cb->setEnabled(!options.isEmpty());
                    createButton->setEnabled(options.isEmpty());
                    if (options.isEmpty()) {
                        QMessageBox::warning(this, "Список пуст",
                                             "Запись не была создана. Заполните справочник и повторите попытку.");
                    }
                });

                auto *row = new QWidget(this);
                auto *rowLayout = new QHBoxLayout(row);
                rowLayout->setContentsMargins(0, 0, 0, 0);
                rowLayout->addWidget(cb);
                rowLayout->addWidget(createButton);
                layout->addRow(info.label, row);
                inputs.append(cb);
                continue;
            }

            input = cb;
        }

        if (input) {
            layout->addRow(info.label, input);
            inputs.append(input); // Сохраняем указатели для получения данных
        }
    }

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        for (QWidget *input : std::as_const(inputs)) {
            if (auto *combo = qobject_cast<QComboBox *>(input);
                combo && combo->count() == 0) {
                QMessageBox::warning(this, "Необходимо выбрать значение",
                                     "Сначала создайте запись для пустого списка.");
                combo->setFocus();
                return;
            }
        }
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addRow(buttons);

    if (!inputs.isEmpty()) {
        inputs.first()->setFocus();
    }
    resize(420, sizeHint().height());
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
