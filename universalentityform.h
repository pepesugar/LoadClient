#ifndef UNIVERSALENTITYFORM_H
#define UNIVERSALENTITYFORM_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QComboBox>
#include <QDialogButtonBox>

enum class FieldType { Text, Int, Double, List, Password };

struct FieldInfo {
    QString label;
    FieldType type;
    QStringList options = {}; // Для ComboBox
    QList<QVariant> optionIds = {}; // Скрытые ID для ComboBox
};

class UniversalEntityForm : public QDialog
{
    Q_OBJECT

private:
    QList<QWidget*> inputs;
public:
    UniversalEntityForm(const QList<FieldInfo> &fields, QWidget *parent = nullptr);
    QList<QVariant> getValues() const;
};

#endif // UNIVERSALENTITYFORM_H
