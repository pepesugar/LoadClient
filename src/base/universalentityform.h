#ifndef UNIVERSALENTITYFORM_H
#define UNIVERSALENTITYFORM_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QDialogButtonBox>

enum class FieldType { Text, Int, Double, List, Password };

struct FieldInfo {
    QString label;
    FieldType type;
    QStringList options = {}; // Для ComboBox
    QList<QVariant> optionIds = {}; // Скрытые ID для ComboBox
    QVariant initialValue = QVariant(); 
};

// Универсальный диалог ввода полей, используемый для добавления и редактирования сущностей.
class UniversalEntityForm : public QDialog
{
    Q_OBJECT

private:
    QList<QWidget*> inputs;
public:
    UniversalEntityForm(const QList<FieldInfo> &fields, const QString &title = "Добавление записи", QWidget *parent = nullptr);
    QList<QVariant> getValues() const;
};

#endif // UNIVERSALENTITYFORM_H
