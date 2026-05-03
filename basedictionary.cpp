#include "basedictionary.h"
#include <QPushButton>

BaseDictionary::BaseDictionary(QString windowName)
{
    conn = SQLiteConnector::instance();
    setWindowTitle(windowName);
    container = new QWidget(this);
    mainLayout = new QVBoxLayout();

    auto *addButton = new QPushButton("Добавить запись", this);
    connect(addButton, &QPushButton::clicked, this, &BaseDictionary::addData);
    mainLayout->addWidget(addButton);

    container->setLayout(mainLayout);
    setWidget(container);
}

void BaseDictionary::prepareTable()
{
    table->setModel(&model);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->hide();

    table->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table, &QTableView::customContextMenuRequested, this, &BaseDictionary::showContextMenu);
}

void BaseDictionary::showContextMenu(const QPoint &pos)
{
    QModelIndex index = table->indexAt(pos);
    if (!index.isValid()) return;

    QMenu menu(this);
    auto *editAction = menu.addAction("Редактировать");
    auto *deleteAction = menu.addAction("Удалить");

    connect(editAction, &QAction::triggered, this, &BaseDictionary::editData);
    connect(deleteAction, &QAction::triggered, this, &BaseDictionary::removeData);

    menu.exec(table->viewport()->mapToGlobal(pos));
}
