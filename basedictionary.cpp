#include "basedictionary.h"

BaseDictionary::BaseDictionary(QString windowName)
{
    conn = SQLiteConnector::instance();
    setWindowTitle(windowName);
    container = new QWidget(this);
    mainLayout = new QVBoxLayout();

    container->setLayout(mainLayout);
    setWidget(container);
}

void BaseDictionary::prepareTable()
{
    table->setModel(&model);
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->hide();
    table->resizeColumnsToContents();
}
