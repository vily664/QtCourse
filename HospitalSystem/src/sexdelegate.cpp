#include "sexdelegate.h"

#include <QComboBox>

SexDelegate::SexDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *SexDelegate::createEditor(QWidget *parent,
                                   const QStyleOptionViewItem &option,
                                   const QModelIndex &index) const
{
    Q_UNUSED(option);
    Q_UNUSED(index);

    QComboBox *editor = new QComboBox(parent);
    editor->addItem(QStringLiteral("男"));
    editor->addItem(QStringLiteral("女"));
    editor->setFrame(false);

    // 选择后立即提交并关闭编辑器（避免手动提交策略下编辑状态残留）
    SexDelegate *self = const_cast<SexDelegate *>(this);
    connect(editor, QOverload<int>::of(&QComboBox::activated), self, [self, editor](int) {
        emit self->commitData(editor);
        emit self->closeEditor(editor, QAbstractItemDelegate::NoHint);
    });
    return editor;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QComboBox *combo = qobject_cast<QComboBox *>(editor);
    if (!combo)
        return;
    const QString value = index.data(Qt::EditRole).toString();
    const int pos = combo->findText(value);
    combo->setCurrentIndex(pos < 0 ? 0 : pos);
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    QComboBox *combo = qobject_cast<QComboBox *>(editor);
    if (!combo)
        return;
    model->setData(index, combo->currentText(), Qt::EditRole);
}

void SexDelegate::updateEditorGeometry(QWidget *editor,
                                       const QStyleOptionViewItem &option,
                                       const QModelIndex &index) const
{
    Q_UNUSED(index);
    editor->setGeometry(option.rect);
}
