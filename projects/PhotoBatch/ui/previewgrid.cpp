#include "previewgrid.h"
#include "imagecodec.h"

#include <QFileInfo>
#include <QFutureWatcher>
#include <QPainter>
#include <QPainterPath>
#include <QStyledItemDelegate>
#include <QtConcurrentRun>

namespace {
enum TileRole { PathRole = Qt::UserRole + 1, StatusRole };

class TileDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        return static_cast<QListView *>(parent())->gridSize();
    }

    void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        p->save();
        p->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        const QRect tile = option.rect.adjusted(5, 5, -5, -5);
        const QRect frame = tile.adjusted(0, 0, 0, -27);
        QPainterPath clip;
        clip.addRoundedRect(frame, 9, 9);
        p->fillPath(clip, QColor("#edece8"));
        p->save();
        p->setClipPath(clip);
        const QVariant value = index.data(Qt::DecorationRole);
        const QImage image = value.value<QImage>();
        if (image.isNull()) {
            p->setPen(QColor("#807970"));
            p->drawText(frame, Qt::AlignCenter, value.isValid() ? tr("无法预览") : tr("加载中…"));
        } else {
            QRect target(QPoint(), image.size().scaled(frame.size(), Qt::KeepAspectRatio));
            target.moveCenter(frame.center());
            p->drawImage(target, image);
        }
        p->restore();
        const QString state = index.data(StatusRole).toString();
        QFont font = option.font;
        font.setPixelSize(12);
        p->setFont(font);
        const QRect line(tile.left(), frame.bottom() + 4, tile.width(), 23);
        p->setPen(QColor("#383632"));
        p->drawText(line, Qt::AlignVCenter, p->fontMetrics().elidedText(
            index.data().toString(), Qt::ElideMiddle, line.width() - 48));
        p->setPen(QColor(state == "已保存" ? "#087456" : state == "失败" ? "#c23a26" : "#847b70"));
        p->drawText(line, Qt::AlignVCenter | Qt::AlignRight, state);
        p->restore();
    }
};
}

PreviewGrid::PreviewGrid(QWidget *parent) : QListView(parent)
{
    m_pool.setMaxThreadCount(4);
    setModel(&m_model);
    setViewMode(QListView::IconMode);
    setMovement(QListView::Static);
    setResizeMode(QListView::Adjust);
    setGridSize({180, 152});
    setItemDelegate(new TileDelegate(this));
    setSelectionMode(NoSelection);
    setEditTriggers(NoEditTriggers);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAcceptDrops(false);
}

PreviewGrid::~PreviewGrid()
{
    m_pool.clear();
    m_pool.waitForDone();
}

void PreviewGrid::resizeEvent(QResizeEvent *event)
{
    QListView::resizeEvent(event);
    setGridSize({viewport()->width() / 3, viewport()->height() / 3});
}

void PreviewGrid::paintEvent(QPaintEvent *event)
{
    QListView::paintEvent(event);
    if (!m_model.rowCount()) {
        QPainter p(viewport());
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#e3dcd1"), 1, Qt::DashLine));
        p.drawRoundedRect(viewport()->rect().adjusted(5, 5, -5, -5), 14, 14);
        p.setPen(QColor("#756959"));
        p.drawText(viewport()->rect(), Qt::AlignCenter, tr("将图片或文件夹拖到这里\n\n每页可预览 9 张图片"));
    }
}

void PreviewGrid::display(const QStringList &paths, const QStringList &states)
{
    m_model.clear();
    for (int i = 0; i < paths.size(); ++i) {
        m_model.appendRow(new QStandardItem);
        updateTile(i, paths.at(i), states.at(i));
    }
}

void PreviewGrid::updateTile(int row, const QString &path, const QString &state)
{
    auto *item = m_model.item(row);
    item->setData(state, StatusRole);
    if (item->data(PathRole) == path) return;
    item->setText(QFileInfo(path).fileName());
    item->setToolTip(path);
    item->setData(path, PathRole);
    item->setData({}, Qt::DecorationRole);

    // 主线程负责 UI 和 QFutureWatcher，QtConcurrent::run 把解码任务提交给线程池。
    // 使用持久索引，翻页后旧索引会失效。不能在回调中直接捕获裸 item 指针。
    const QPersistentModelIndex index = item->index();
    auto *watcher = new QFutureWatcher<QImage>(this);
    connect(watcher, &QFutureWatcher<QImage>::finished, this, [this, watcher, index, path] {
        // QFutureWatcher 在主线程发出 finished，此时可以安全取结果并更新界面。
        if (index.isValid() && index.data(PathRole).toString() == path) {
            m_model.setData(index, watcher->result(), Qt::DecorationRole);
        }
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run(&m_pool, readPreview, path));
}
