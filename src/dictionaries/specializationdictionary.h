#ifndef SPECIALIZATIONDICTIONARY_H
#define SPECIALIZATIONDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

// Справочник направлений подготовки и специализаций.
class SpecializationDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void addData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;

public:
    SpecializationDictionary(QString windowName);
};

#endif // SPECIALIZATIONDICTIONARY_H
