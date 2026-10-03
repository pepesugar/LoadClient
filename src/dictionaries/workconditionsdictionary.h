#ifndef WORKCONDITIONSDICTIONARY_H
#define WORKCONDITIONSDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

// Справочник условий трудоустройства.
class WorkConditionsDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void addData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;

public:
    WorkConditionsDictionary(QString windowName);
};

#endif // WORKCONDITIONSDICTIONARY_H
