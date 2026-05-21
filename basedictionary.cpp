#include "basedictionary.h"
#include "mainwindow.h"
#include <QPushButton>

BaseDictionary::BaseDictionary(QString windowName)
{
    conn = SQLiteConnector::instance();
    setWindowTitle(windowName);
    container = new QWidget(this);
    mainLayout = new QVBoxLayout();

    sidePanelButtons = new QWidget();
    auto* sideLayout = new QVBoxLayout(sidePanelButtons);
    sideLayout->setAlignment(Qt::AlignTop);

    auto* addButton = new QPushButton("Добавить запись", sidePanelButtons);
    editSideButton = new QPushButton("Редактировать", sidePanelButtons);
    deleteSideButton = new QPushButton("Удалить", sidePanelButtons);

    editSideButton->setEnabled(false);
    deleteSideButton->setEnabled(false);

    connect(addButton, &QPushButton::clicked, this, &BaseDictionary::addData);
    connect(editSideButton, &QPushButton::clicked, this, &BaseDictionary::editData);
    connect(deleteSideButton, &QPushButton::clicked, this, &BaseDictionary::removeData);

    sideLayout->addWidget(addButton);
    sideLayout->addWidget(editSideButton);
    sideLayout->addWidget(deleteSideButton);

    container->setLayout(mainLayout);
    setWidget(container);
}

void BaseDictionary::prepareTable()
{
    table->setModel(&model);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->hide();

    table->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table, &QTableView::customContextMenuRequested, this, &BaseDictionary::showContextMenu);

    connect(table->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this]() {
        bool selected = table->selectionModel()->hasSelection();
        editSideButton->setEnabled(selected);
        deleteSideButton->setEnabled(selected);
    });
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
