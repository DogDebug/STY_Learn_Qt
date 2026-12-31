#include "resultmodel.h"

#include <QDir>
#include <QIcon>
#include <QLocale>
#include <QPainter>

namespace {
QIcon typeIcon(const QString &suffix)
{
    // 图标只在主线程生成，按常用文件类型复用。
    const QString ext = suffix.toLower();
    const bool image = QStringList{"png", "jpg", "bmp", "jpeg", "gif", "svg"}.contains(ext);
    const QString tag = image ? "IMG" : ext == "cpp" ? "C++" : ext == "h" ? "H" :
                        ext == "md" ? "MD" : ext == "txt" ? "TXT" : ext == "pdf" ? "PDF" : "FILE";
    static QHash<QString, QIcon> cache;
    if (!cache.contains(tag)) {
        const QColor color(tag == "C++" ? "#295ad6" : tag == "H" ? "#8242bb" : image ? "#008569"
                           : tag == "PDF" ? "#c94235" : tag == "MD" ? "#126aa2" : "#646c7e");
        QPixmap tile(72, 48);
        tile.fill(Qt::transparent);
        QPainter p(&tile);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        QColor fill = color;
        fill.setAlpha(26);
        p.setBrush(fill);
        p.drawRoundedRect(tile.rect(), 10, 10);
        p.setPen(color);
        QFont font;
        font.setBold(true);
        font.setPixelSize(21);
        p.setFont(font);
        p.drawText(tile.rect(), Qt::AlignCenter, tag);
        p.end();
        tile.setDevicePixelRatio(2);
        cache.insert(tag, QIcon(tile));
    }
    return cache.value(tag);
}
}

int ResultModel::rowCount(const QModelIndex &parent) const
{
    // parent 有效时表示查询某个父节点下的子行，本模型没有层级，返回 0。
    return parent.isValid() ? 0 : m_rows.size();
}

int ResultModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant ResultModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    static const QStringList headers{"文件名", "所在目录", "大小", "修改时间"};
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) return headers.value(section);
    return QAbstractTableModel::headerData(section, orientation, role);
}

QVariant ResultModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) return {};
    const auto &file = m_rows.at(index.row());
    if (role == Qt::ToolTipRole) return QDir::toNativeSeparators(file.folder + '/' + file.name);
    if (role == Qt::DecorationRole && index.column() == Name) return typeIcon(QFileInfo(file.name).suffix());
    if (role != Qt::DisplayRole && role != SortRole) return {};

    // 显示格式与排序值分开，避免按文本比较导致 10 KB 排在 2 KB 前面。
    switch (index.column()) {
    case Name: return file.name;
    case Folder: return QDir::toNativeSeparators(file.folder);
    case Bytes:
        if (role == SortRole) return file.bytes;
        return QLocale::c().formattedDataSize(file.bytes, 1);
    case Modified:
        if (role == SortRole) return file.modified;
        return file.modified.toString("yyyy-MM-dd  HH:mm");
    }
    return {};
}

void ResultModel::append(const FileBatch &batch)
{
    if (batch.isEmpty()) return;
    // 必须严格按 beginInsertRows -> 修改数据 -> endInsertRows 顺序，
    // 这样 View、Proxy 和 selectionModel 才能同步更新。
    beginInsertRows({}, rowCount(), rowCount() + batch.size() - 1);
    m_rows.append(batch);
    endInsertRows();
}

void ResultModel::clear()
{
    beginResetModel();
    m_rows.clear();
    endResetModel();
}
