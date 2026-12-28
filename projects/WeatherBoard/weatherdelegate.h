#pragma once

#include <QStyledItemDelegate>

// 将 Model 的 weather roles 绘制为独立天气卡片，列表仍负责滚动与索引。
class WeatherDelegate : public QStyledItemDelegate {
public:
    explicit WeatherDelegate(QObject *parent = nullptr);
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
};
