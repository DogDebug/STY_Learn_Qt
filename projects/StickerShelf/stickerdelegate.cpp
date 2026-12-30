#include "stickerdelegate.h"
#include "stickermodel.h"

#include <QMouseEvent>
#include <QListView>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace {
constexpr int StarWidth = 25;

QRect starArea(const QRect &item)
{
    // 绘制和命中检测共用一份坐标，窗口缩放后仍能点中同一颗星。
    return {item.left() + 17, item.bottom() - 39, StarWidth * 5, 25};
}

QPolygonF starShape()
{
    QPolygonF points;
    for (int i = 0; i < 10; ++i) {
        const double angle = qDegreesToRadians(36.0 * i - 90);
        const double radius = i % 2 == 0 ? 9.5 : 4.9;
        points << QPointF(qCos(angle) * radius, qSin(angle) * radius);
    }
    return points;
}
}

QSize StickerDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &) const
{
    const auto *view = qobject_cast<const QListView *>(option.widget);
    if (view && view->gridSize().isValid()) {
        return view->gridSize();
    }
    return {218, 248};
}

void StickerDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                            const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    const bool selected = option.state.testFlag(QStyle::State_Selected);
    const bool hover = option.state.testFlag(QStyle::State_MouseOver);
    const QRect card = option.rect.adjusted(6, 6, -6, -6);
    painter->setPen(QPen(selected ? QColor("#6447cd") : QColor(hover ? "#baaff0" : "#e2dfea"),
                         selected ? 2 : 1));
    painter->setBrush(Qt::white);
    painter->drawRoundedRect(card, 15, 15);

    static const QColor paper[]{"#ffe3eb", "#daefff", "#efe6ff", "#fff0cf",
                                "#dfedff", "#d9f4e9", "#ffeadb", "#eae4fd"};
    const QRect frame = card.adjusted(9, 9, -9, -95);
    QPainterPath clip;
    clip.addRoundedRect(frame, 10, 10);
    painter->fillPath(clip, paper[index.row() % 8]);
    painter->save();
    painter->setClipPath(clip);
    const auto decoration = index.data(Qt::DecorationRole);
    const QImage image = decoration.value<QImage>();
    if (image.isNull()) {
        painter->setPen(QColor("#584e70"));
        painter->drawText(frame, Qt::AlignCenter, decoration.isValid() ? tr("原图不可用") : tr("加载中…"));
    } else {
        const QSize limit = image.hasAlphaChannel() ? frame.size() - QSize(24, 28) : frame.size();
        QRect target(QPoint(), image.size().scaled(limit, Qt::KeepAspectRatio));
        target.moveCenter(frame.center());
        painter->drawImage(target, image);
    }
    painter->restore();

    QFont font = option.font;
    font.setPixelSize(16);
    font.setWeight(QFont::DemiBold);
    painter->setFont(font);
    painter->setPen(QColor("#282439"));
    QRect line(card.left() + 14, frame.bottom() + 8, card.width() - 28, 23);
    painter->drawText(line, Qt::AlignVCenter, painter->fontMetrics().elidedText(
        index.data().toString(), Qt::ElideRight, line.width()));

    const auto tags = index.data(StickerModel::TagsRole).toStringList();
    font.setPixelSize(12);
    font.setWeight(QFont::Normal);
    painter->setFont(font);
    painter->setPen(QColor("#756c89"));
    line.translate(0, 22);
    const QString tagLine = tags.isEmpty() ? tr("未添加标签") : "#" + tags.join("   #");
    painter->drawText(line, Qt::AlignVCenter, painter->fontMetrics().elidedText(
        tagLine, Qt::ElideRight, line.width()));

    // 逐个绘制星形：前 rating 个高亮，其余灰色。
    const int rating = index.data(StickerModel::RatingRole).toInt();
    const QRect stars = starArea(option.rect);
    painter->translate(stars.left() + StarWidth / 2, stars.center().y());
    painter->setPen(Qt::NoPen);
    static const QPolygonF star = starShape();
    for (int i = 0; i < 5; ++i) {
        painter->setBrush(i < rating ? QColor("#f5a326") : QColor("#dedbe7"));
        painter->drawPolygon(star);
        painter->translate(StarWidth, 0);
    }
    painter->restore();
}

bool StickerDelegate::editorEvent(QEvent *event, QAbstractItemModel *model,
                                  const QStyleOptionViewItem &option, const QModelIndex &index)
{
    if (event->type() != QEvent::MouseButtonRelease) {
        return false;
    }
    auto *mouse = static_cast<QMouseEvent *>(event);
    const QRect stars = starArea(option.rect);
    if (mouse->button() != Qt::LeftButton || !stars.contains(mouse->pos())) {
        return false;
    }
    const int rating = (mouse->pos().x() - stars.left()) / StarWidth + 1;
    // View 绑定的是 Proxy，这里由代理把 setData 转发到源模型。
    const int previous = index.data(StickerModel::RatingRole).toInt();
    return model->setData(index, rating == previous ? 0 : rating, StickerModel::RatingRole);
}
