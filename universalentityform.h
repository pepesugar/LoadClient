#ifndef UNIVERSALENTITYFORM_H
#define UNIVERSALENTITYFORM_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QDialogButtonBox>

enum class FieldType { Text, Int, Double };

struct FieldInfo {
    QString label;
    FieldType type;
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
