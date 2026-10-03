#ifndef DEPARTMENTSDICTIONARY_H
#define DEPARTMENTSDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

// Справочник кафедр: отображение и CRUD-операции над подразделениями.
class DepartmentsDictionary : public BaseDictionary
{
    Q_OBJECT
private:
    void get() override;
    void addData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;
public:
    DepartmentsDictionary(QString);
};

#endif // DEPARTMENTSDICTIONARY_H
