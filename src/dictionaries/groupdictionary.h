#ifndef GROUPDICTIONARY_H
#define GROUPDICTIONARY_H

#include "basedictionary.h"

// Справочник учебных групп, связанных с учебными планами.
class GroupDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void addData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;

public:
    GroupDictionary(QString);
};

#endif // GROUPDICTIONARY_H
