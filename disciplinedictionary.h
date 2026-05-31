#ifndef DISCIPLINEDICTIONARY_H
#define DISCIPLINEDICTIONARY_H

#include "basedictionary.h"

class DisciplineDictionary : public BaseDictionary
{
    Q_OBJECT

public:
    DisciplineDictionary(QString name);

protected:
    void get() override;
    void addData() override;
    void removeData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;
};

#endif // DISCIPLINEDICTIONARY_H
