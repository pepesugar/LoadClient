#ifndef HOURSDICTIONARY_H
#define HOURSDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

class HoursDictionary : public BaseDictionary
{
    Q_OBJECT
private:
    void get() override;
    void addData() override;
    void removeData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;
public:
    HoursDictionary(QString);
};

#endif // HOURSDICTIONARY_H
