#ifndef TITLEDICTIONARY_H
#define TITLEDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

// Справочник ученых званий.
class TitleDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void addData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;

public:
    TitleDictionary(QString windowName);
};

#endif // TITLEDICTIONARY_H
