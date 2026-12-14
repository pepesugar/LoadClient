#include "basedictionary.h"
#include "mainwindow.h"
#include <QPushButton>
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>

// Настраиваем общий UI справочника, модель-фильтр и команды окна.
BaseDictionary::BaseDictionary(QString windowName)
{
    conn = DbConnector::instance();
    setWindowTitle(windowName);
    container = new QWidget(this);
    mainLayout = new QVBoxLayout();

    proxyModel = new DictionaryFilterProxy(this);
    proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);

    sidePanelButtons = new QWidget(this);

    auto* addButton = new QPushButton("Добавить запись", container);
    auto* exportButton = new QPushButton("Экспорт в CSV", container);
    refreshSideButton = new QPushButton("Обновить", container);
    editSideButton = new QPushButton("Редактировать", container);
    deleteSideButton = new QPushButton("Удалить", container);

    editSideButton->setEnabled(false);
    deleteSideButton->setEnabled(false);

    connect(addButton, &QPushButton::clicked, this, &BaseDictionary::addData);
    connect(refreshSideButton, &QPushButton::clicked, this, &BaseDictionary::get);
    connect(editSideButton, &QPushButton::clicked, this, &BaseDictionary::editData);
    connect(deleteSideButton, &QPushButton::clicked, this, &BaseDictionary::removeData);
    connect(exportButton, &QPushButton::clicked, this, &BaseDictionary::exportToCSV); // Коннект экспорта

    container->setLayout(mainLayout);
    commandLayout = new QHBoxLayout();
    commandLayout->setContentsMargins(5, 5, 5, 0);
    commandLayout->setSpacing(5);
    mainLayout->addLayout(commandLayout);
    commandLayout->addWidget(addButton);
    commandLayout->addWidget(editSideButton);
    commandLayout->addWidget(deleteSideButton);
    commandLayout->addWidget(refreshSideButton);
    commandLayout->addWidget(exportButton);
    commandLayout->addStretch();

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
    table->setAlternatingRowColors(true);
    table->setTabKeyNavigation(false);
    table->installEventFilter(this);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setStretchLastSection(true);
    table->resizeColumnsToContents();
    table->verticalHeader()->hide();
    // ID нужен только модели и CRUD-операциям, пользователю он не показывается.
    table->setColumnHidden(0, true);

    QLayoutItem *child;
    while ((child = filterLayout->takeAt(0)) != nullptr) {
        if (child->widget()) {
            child->widget()->deleteLater();
        }
        delete child;
    }
    filterInputs.clear();

    // Нулевая колонка (ID) скрыта, поэтому фильтр для неё не создаём.
    for (int i = 1; i < model.columnCount(); ++i) {
        QLineEdit* edit = new QLineEdit(this);
        edit->setPlaceholderText(model.headerData(i, Qt::Horizontal).toString());
        edit->setToolTip("Фильтр для: " + edit->placeholderText());
        edit->setClearButtonEnabled(true);
        filterInputs.append(edit);
        
        connect(edit, &QLineEdit::textChanged, this, [this, i](const QString &text) {
            proxyModel->setColumnFilter(i, text);
            bool hasFilters = false;
            for (const QLineEdit *input : std::as_const(filterInputs)) {
                hasFilters = hasFilters || !input->text().isEmpty();
            }
            clearFiltersButton->setEnabled(hasFilters);
        });
        
        filterLayout->addWidget(edit);
    }

    clearFiltersButton = new QPushButton("Очистить фильтры", this);
    clearFiltersButton->setEnabled(false);
    clearFiltersButton->setToolTip("Очистить все фильтры");
    connect(clearFiltersButton, &QPushButton::clicked, this, &BaseDictionary::clearFilters);
    filterLayout->addWidget(clearFiltersButton);

    table->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table, &QTableView::customContextMenuRequested, this, &BaseDictionary::showContextMenu);
    connect(table, &QTableView::doubleClicked, this, [this](const QModelIndex &index) {
        if (index.isValid()) {
            table->setCurrentIndex(index);
            editData();
        }
    });

    connect(table->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this]() {
        updateCommandState();
    });
    updateCommandState();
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

void BaseDictionary::updateCommandState()
{
    if (!table || !table->selectionModel()) return;

    const int selectedRows = table->selectionModel()->selectedRows().size();
    editSideButton->setEnabled(selectedRows == 1);
    deleteSideButton->setEnabled(selectedRows > 0);
}

void BaseDictionary::clearFilters()
{
    for (QLineEdit *input : std::as_const(filterInputs)) {
        input->clear();
    }
}

bool BaseDictionary::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == table && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        const bool hasSelection = table->selectionModel() && table->selectionModel()->hasSelection();

        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter ||
            keyEvent->key() == Qt::Key_F2) {
            if (hasSelection && table->selectionModel()->selectedRows().size() == 1) {
                editData();
                return true;
            }
        } else if (keyEvent->key() == Qt::Key_Delete) {
            if (hasSelection) {
                removeData();
                return true;
            }
        } else if (keyEvent->key() == Qt::Key_F &&
                   keyEvent->modifiers().testFlag(Qt::ControlModifier)) {
            if (!filterInputs.isEmpty()) {
                filterInputs.first()->setFocus();
                filterInputs.first()->selectAll();
                return true;
            }
        }
    }

    return QMdiSubWindow::eventFilter(watched, event);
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

    editAction->setEnabled(table->selectionModel()->selectedRows().size() == 1);
    deleteAction->setEnabled(table->selectionModel()->hasSelection());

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
