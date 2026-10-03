#ifndef TEACHERDELEGATE_H
#define TEACHERDELEGATE_H

#include <QStyledItemDelegate>
#include <QComboBox>
#include "sqliteconnector.h"

// Делегат таблицы, предоставляющий редактор выбора преподавателя и сохраняющий его в модель.
class TeacherDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit TeacherDelegate(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;

    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;

    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;
};

#endif // TEACHERDELEGATE_H
