#ifndef DISCIPLINEDICTIONARY_H
#define DISCIPLINEDICTIONARY_H

#include "basedictionary.h"

// Справочник дисциплин, связанных с учебными планами и часами.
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
    void prepareTable() override;
};

#endif // DISCIPLINEDICTIONARY_H
