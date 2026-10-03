#ifndef POWERDICTIONARY_H
#define POWERDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

// Справочник ученых степеней.
class PowerDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void addData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;

public:
    PowerDictionary(QString windowName);
};

#endif // POWERDICTIONARY_H
