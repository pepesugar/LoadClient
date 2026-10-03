#ifndef FINANCINGSOURCESDICTIONARY_H
#define FINANCINGSOURCESDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

// Справочник источников финансирования учебной деятельности.
class FinancingSourcesDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void addData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;

public:
    FinancingSourcesDictionary(QString windowName);
};

#endif // FINANCINGSOURCESDICTIONARY_H
