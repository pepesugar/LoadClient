#include "basedictionary.h"
#include "mainwindow.h"
#include <QPushButton>
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>

// Настраиваем общий UI справочника, модель-фильтр и команды боковой панели.
BaseDictionary::BaseDictionary(QString windowName)
{
    conn = SQLiteConnector::instance();
    setWindowTitle(windowName);
    container = new QWidget(this);
    mainLayout = new QVBoxLayout();

    proxyModel = new DictionaryFilterProxy(this);
    proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);

    sidePanelButtons = new QWidget();
    auto* sideLayout = new QVBoxLayout(sidePanelButtons);
    sideLayout->setAlignment(Qt::AlignTop);

    auto* addButton = new QPushButton("Добавить запись", sidePanelButtons);
    auto* exportButton = new QPushButton("Экспорт в CSV", sidePanelButtons); // Новая кнопка
    refreshSideButton = new QPushButton("Обновить", sidePanelButtons);
    editSideButton = new QPushButton("Редактировать", sidePanelButtons);
    deleteSideButton = new QPushButton("Удалить", sidePanelButtons);

    editSideButton->setEnabled(false);
    deleteSideButton->setEnabled(false);

    connect(addButton, &QPushButton::clicked, this, &BaseDictionary::addData);
    connect(refreshSideButton, &QPushButton::clicked, this, &BaseDictionary::get);
    connect(editSideButton, &QPushButton::clicked, this, &BaseDictionary::editData);
    connect(deleteSideButton, &QPushButton::clicked, this, &BaseDictionary::removeData);
    connect(exportButton, &QPushButton::clicked, this, &BaseDictionary::exportToCSV); // Коннект экспорта

    sideLayout->addWidget(addButton);
    sideLayout->addWidget(exportButton); // Добавление кнопки в layout
    sideLayout->addWidget(refreshSideButton);
    sideLayout->addWidget(editSideButton);
    sideLayout->addWidget(deleteSideButton);


    container->setLayout(mainLayout);
    filterLayout = new QHBoxLayout();
    filterLayout->setSpacing(5);
    filterLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->addLayout(filterLayout);
    setWidget(container);
}

void BaseDictionary::prepareTable()
{
    proxyModel->setSourceModel(&model);
    table->setModel(proxyModel);
    table->setSortingEnabled(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setStretchLastSection(true);
    table->resizeColumnsToContents();
    table->verticalHeader()->hide();

    QLayoutItem *child;
    while ((child = filterLayout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }

    for (int i = 0; i < model.columnCount(); ++i) {
        QLineEdit* edit = new QLineEdit(this);
        edit->setPlaceholderText(model.headerData(i, Qt::Horizontal).toString());
        edit->setToolTip("Фильтр для: " + edit->placeholderText());
        
        connect(edit, &QLineEdit::textChanged, this, [this, i](const QString &text) {
            proxyModel->setColumnFilter(i, text);
        });
        
        filterLayout->addWidget(edit);
    }

    table->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table, &QTableView::customContextMenuRequested, this, &BaseDictionary::showContextMenu);

    connect(table->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this]() {
        bool selected = table->selectionModel()->hasSelection();
        editSideButton->setEnabled(selected);
        deleteSideButton->setEnabled(selected);
    });
}

QModelIndex BaseDictionary::currentSourceIndex() const
{
    QModelIndex idx = table->currentIndex();
    if (!idx.isValid()) return idx;
    return proxyModel->mapToSource(idx);
}

void BaseDictionary::removeData()
{
    removeSelectedData();
}

void BaseDictionary::removeSelectedData(QString confirmMessage)
{
    auto selectedRows = table->selectionModel()->selectedRows();
    if (selectedRows.isEmpty()) {
        QModelIndex current = table->currentIndex();
        if (current.isValid()) {
            selectedRows.append(current);
        }
    }
    
    if (selectedRows.isEmpty()) return;

    if (confirmMessage.isEmpty()) {
        confirmMessage = QString("Удалить выбранные записи (%1)?").arg(selectedRows.size());
    }

    auto reply = QMessageBox::question(this, "Подтверждение", confirmMessage,
                                     QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) return;

    QList<QVariant> ids;
    for (const auto& proxyIdx : selectedRows) {
        QModelIndex srcIdx = proxyModel->mapToSource(proxyIdx);
        ids << model.data(model.index(srcIdx.row(), 0));
    }

    for (const auto& id : ids) {
        deleteRecord(id);
    }
    get();
}

void BaseDictionary::showContextMenu(const QPoint &pos)
{
    QModelIndex index = table->indexAt(pos);
    if (!index.isValid()) return;

    if (!table->selectionModel()->isSelected(index)) {
        table->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    }
    table->setCurrentIndex(index);

    QMenu menu(this);
    auto *refreshAction = menu.addAction("Обновить");
    auto *editAction = menu.addAction("Редактировать");
    auto *deleteAction = menu.addAction("Удалить");
    auto *exportAction = menu.addAction("Экспорт в CSV");

    connect(refreshAction, &QAction::triggered, this, &BaseDictionary::get);
    connect(editAction, &QAction::triggered, this, &BaseDictionary::editData);
    connect(deleteAction, &QAction::triggered, this, &BaseDictionary::removeData);
    connect(exportAction, &QAction::triggered, this, &BaseDictionary::exportToCSV);

    menu.exec(table->viewport()->mapToGlobal(pos));
}

void BaseDictionary::exportToCSV() {
    QString fileName = QFileDialog::getSaveFileName(this, "Экспорт в CSV", "", "CSV Files (*.csv)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;

    QTextStream out(&file);
    // out.setCodec("UTF-8"); // Убрано, так как QTextStream по умолчанию использует UTF-8 в современных Qt

    // Заголовки
    int colCount = proxyModel->columnCount();
    for (int col = 0; col < colCount; ++col) {
        out << proxyModel->headerData(col, Qt::Horizontal).toString() << (col == colCount - 1 ? "" : ";");
    }
    out << "\n";

    // Данные
    for (int row = 0; row < proxyModel->rowCount(); ++row) {
        for (int col = 0; col < colCount; ++col) {
            QString data = proxyModel->data(proxyModel->index(row, col)).toString();
            // Экранируем кавычки
            data.replace("\"", "\"\"");
            out << "\"" << data << "\"" << (col == colCount - 1 ? "" : ";");
        }
        out << "\n";
    }
    file.close();
}
