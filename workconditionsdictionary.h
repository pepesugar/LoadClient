#ifndef WORKCONDITIONSDICTIONARY_H
#define WORKCONDITIONSDICTIONARY_H

#include "basedictionary.h"

class WorkConditionsDictionary : public BaseDictionary
{
    Q_OBJECT

private:
    void get() override;
    void push() override;
    void addData() override;
    void removeData() override;
    void editData() override;

public:
    WorkConditionsDictionary(QString windowName);
};

#endif // WORKCONDITIONSDICTIONARY_H
