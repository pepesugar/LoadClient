#ifndef GROUPDICTIONARY_H
#define GROUPDICTIONARY_H

#include "basedictionary.h"

class GroupDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void addData() override;
    void removeData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;

public:
    GroupDictionary(QString);
};

#endif // GROUPDICTIONARY_H
