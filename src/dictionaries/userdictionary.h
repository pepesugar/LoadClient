#ifndef USERDICTIONARY_H
#define USERDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

// Справочник пользователей и физических лиц приложения.
class UserDictionary : public BaseDictionary
{
    Q_OBJECT
private:
    void get() override;
    void addData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;
public:
    UserDictionary(QString);
};

#endif // USERDICTIONARY_H
