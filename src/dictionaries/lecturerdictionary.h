#ifndef LECTURERDICTIONARY_H
#define LECTURERDICTIONARY_H

#include "basedictionary.h"
#include "universalentityform.h"

// Справочник преподавателей и их связей с физическими лицами.
class LecturerDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void addData() override;
    bool deleteRecord(const QVariant& id) override;
    void editData() override;

public:
    LecturerDictionary(QString windowName);
};

#endif // LECTURERDICTIONARY_H
