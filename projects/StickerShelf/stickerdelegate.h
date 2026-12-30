#pragma once

#include <QStyledItemDelegate>

// 自定义 Delegate 负责表情卡片的显示与评分编辑。
// 本类只重写 QStyledItemDelegate 的虚函数，没有自定义信号与槽，
// 因此不需要 Q_OBJECT。
class StickerDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override;
    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    bool editorEvent(QEvent *event, QAbstractItemModel *model,
                     const QStyleOptionViewItem &option, const QModelIndex &index) override;
};
