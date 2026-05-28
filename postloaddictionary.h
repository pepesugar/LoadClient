#ifndef POSTLOADDICTIONARY_H
#define POSTLOADDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

class PostLoadDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void addData() override;
    void removeData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;

public:
    PostLoadDictionary(QString);
};

#endif // POSTLOADDICTIONARY_H
