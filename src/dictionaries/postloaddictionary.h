#ifndef POSTLOADDICTIONARY_H
#define POSTLOADDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

// Справочник должностей, используемых при описании сотрудников.
class PostLoadDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void addData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;

public:
    PostLoadDictionary(QString);
};

#endif // POSTLOADDICTIONARY_H
