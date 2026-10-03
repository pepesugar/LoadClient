#include "teacherdelegate.h"

// Делегат использует стандартную инициализацию QStyledItemDelegate.
TeacherDelegate::TeacherDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *TeacherDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                      const QModelIndex &) const
{
    QComboBox *editor = new QComboBox(parent);
    editor->setFrame(false);

    auto db = SQLiteConnector::instance();
    auto lecturers = db->execute(
        "SELECT l.lecturer_id, u.surname || ' ' || u.name as fio "
        "FROM LECTURER l "
        "JOIN USER u ON l.user_id = u.user_id"
    );

    editor->addItem("—", 0);
    for (const auto& lecturer : lecturers) {
        editor->addItem(lecturer["fio"].toString(), lecturer["lecturer_id"]);
    }

    return editor;
}

void TeacherDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QString value = index.model()->data(index, Qt::DisplayRole).toString();
    QComboBox *comboBox = static_cast<QComboBox*>(editor);
    comboBox->setCurrentText(value);
}

void TeacherDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                   const QModelIndex &index) const
{
    QComboBox *comboBox = static_cast<QComboBox*>(editor);
    int lecturerId = comboBox->currentData().toInt();
    QString lecturerName = comboBox->currentText();

    if (lecturerId >= 0) {
        model->setData(index, QVariantList{lecturerId, lecturerName}, Qt::EditRole);
    }
}

void TeacherDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                           const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}
