#ifndef LEARNINGPLANDICTIONARY_H
#define LEARNINGPLANDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

// Справочник учебных планов с поддержкой импорта файлов PLX.
class LearningPlanDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void addData() override;
    void removeData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;
    void prepareTable() override;

public:
    LearningPlanDictionary(QString windowName);
};

#endif // LEARNINGPLANDICTIONARY_H
