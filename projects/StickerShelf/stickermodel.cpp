#include "stickermodel.h"

#include <QDir>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QtConcurrentRun>

namespace {
QString pathKey(const QString &path)
{
#ifdef Q_OS_WIN
    return path.toCaseFolded();
#else
    return path;
#endif
}

QImage decodeThumbnail(const QString &path)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    const QSize limit(420, 320);
    if (size.isValid() && (size.width() > limit.width() || size.height() > limit.height())) {
        reader.setScaledSize(size.scaled(limit, Qt::KeepAspectRatio));
    }
    return reader.read();
}
}

StickerModel::StickerModel(const QString &fileName, QObject *parent)
    : QAbstractListModel(parent), m_fileName(fileName)
{
    connect(this, &StickerModel::thumbnailRequested, this, &StickerModel::requestThumbnail,
            Qt::QueuedConnection);
}

int StickerModel::rowCount(const QModelIndex &parent) const
{
    // parent 有效时表示查询某个父节点下的子行，本模型没有层级，返回 0。
    return parent.isValid() ? 0 : m_items.size();
}

// View/Delegate 取数据的统一入口。绘制过程中只查缓存，把解码工作排到后台。
QVariant StickerModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const Sticker &item = m_items.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case Qt::EditRole: return item.name;
    case PathRole: return item.path;
    case TagsRole: return item.tags;
    case RatingRole: return item.rating;
    case AddedRole: return item.added;
    case Qt::ToolTipRole:
        return QString("%1\n%2\n收藏于 %3").arg(item.name, item.path,
            item.added.toLocalTime().toString("yyyy-MM-dd HH:mm"));
    case Qt::DecorationRole:
        if (const QImage *cached = m_thumbnails.object(item.path)) {
            return *cached;
        }
        emit thumbnailRequested(item.path);
        break;
    }
    return {};
}

void StickerModel::requestThumbnail(const QString &path)
{
    if (m_loading.contains(path) || m_thumbnails.contains(path)) {
        return;
    }
    m_loading.insert(path);
    auto *watcher = new QFutureWatcher<QImage>(this);
    connect(watcher, &QFutureWatcher<QImage>::finished, this, [this, watcher, path] {
        m_loading.remove(path);
        watcher->deleteLater();
        // 解码期间用户可能移除条目或改变筛选。按路径找回当前源行。
        for (int row = 0; row < rowCount(); ++row) {
            if (m_items.at(row).path == path) {
                m_thumbnails.insert(path, new QImage(watcher->result()));
                emit dataChanged(index(row), index(row), {Qt::DecorationRole});
                break;
            }
        }
    });
    watcher->setFuture(QtConcurrent::run(decodeThumbnail, path));
}

QStringList StickerModel::parseTags(QString text)
{
    QStringList tags = text.split(QRegularExpression("[,，、\\s]+"), Qt::SkipEmptyParts);
    tags.removeDuplicates();
    return tags;
}

bool StickerModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.model() != this || index.row() >= rowCount()) {
        return false;
    }
    const Sticker &item = m_items.at(index.row());
    if (role == RatingRole) {
        return edit(index.row(), item.name, item.tags, value.toInt());
    }
    if (role == Qt::EditRole) {
        return edit(index.row(), value.toString(), item.tags, item.rating);
    }
    return false;
}

bool StickerModel::edit(int row, const QString &name, const QStringList &tags, int rating)
{
    if (row < 0 || row >= rowCount() || name.trimmed().isEmpty() || rating < 0 || rating > 5) {
        return false;
    }
    // 先提交完整的新清单，写入失败时保留原来的界面和磁盘数据。
    auto next = m_items;
    next[row].name = name.trimmed();
    next[row].tags = tags;
    next[row].rating = rating;
    if (!save(m_fileName, next)) {
        return false;
    }
    m_items = next;
    // 关键：通知 View 当前单元格数据已变化，View 才会重绘。
    emit dataChanged(index(row), index(row), {Qt::DisplayRole, Qt::EditRole, TagsRole,
                                             RatingRole, Qt::ToolTipRole});
    return true;
}

bool StickerModel::contains(const QString &path) const
{
    const QString key = pathKey(path);
    for (const auto &item : m_items) {
        if (pathKey(item.path) == key) {
            return true;
        }
    }
    return false;
}

int StickerModel::append(const QList<Sticker> &items)
{
    QSet<QString> known;
    for (const auto &item : m_items) {
        known.insert(pathKey(item.path));
    }
    auto next = m_items;
    for (const auto &item : items) {
        const QString key = pathKey(item.path);
        if (!known.contains(key)) {
            next.append(item);
            known.insert(key);
        }
    }
    const int count = next.size() - rowCount();
    if (count == 0) {
        return 0;
    }
    if (!save(m_fileName, next)) {
        return -1;
    }

    // 必须严格按 beginInsertRows -> 修改数据 -> endInsertRows 顺序，
    // 这样 View、Proxy 和 selectionModel 才能同步更新。
    beginInsertRows({}, rowCount(), next.size() - 1);
    m_items = next;
    endInsertRows();
    return count;
}

bool StickerModel::removeRows(int row, int count, const QModelIndex &parent)
{
    if (parent.isValid() || row < 0 || count <= 0 || count > rowCount() - row) {
        return false;
    }
    auto next = m_items;
    next.remove(row, count);
    if (!save(m_fileName, next)) {
        return false;
    }
    // 同样必须严格配对 beginRemoveRows/endRemoveRows。只移除收藏记录。
    beginRemoveRows({}, row, row + count - 1);
    for (int i = row; i < row + count; ++i) {
        m_thumbnails.remove(m_items.at(i).path);
    }
    m_items = next;
    endRemoveRows();
    return true;
}

bool StickerModel::save(const QString &fileName, const QList<Sticker> &items)
{
    if (m_readOnly && fileName == m_fileName) {
        emit errorOccurred("本地清单读取失败，请先检查并修复 " + fileName);
        return false;
    }
    QJsonArray array;
    for (const auto &item : items) {
        array.append(QJsonObject{{"name", item.name}, {"path", item.path},
                                 {"tags", QJsonArray::fromStringList(item.tags)},
                                 {"rating", item.rating}, {"added", item.added.toString(Qt::ISODateWithMs)}});
    }
    const QJsonDocument doc(QJsonObject{{"version", 1}, {"stickers", array}});
    const QByteArray bytes = doc.toJson(QJsonDocument::Indented);
    QSaveFile file(fileName);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        emit errorOccurred("清单保存失败，" + file.errorString());
        return false;
    }
    return true;
}

bool StickerModel::read(const QString &fileName, QList<Sticker> &items)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        emit errorOccurred("清单打开失败，" + file.errorString());
        return false;
    }
    const auto root = QJsonDocument::fromJson(file.readAll()).object();
    if (root.value("version").toInt() != 1 || !root.value("stickers").isArray()) {
        emit errorOccurred("无法识别表情包清单，请选择收藏馆导出的 JSON 文件。");
        return false;
    }

    const QDir directory = QFileInfo(fileName).absoluteDir();
    const auto entries = root.value("stickers").toArray();
    for (const auto &entry : entries) {
        const auto json = entry.toObject();
        Sticker item;
        item.path = json.value("path").toString();
        item.name = json.value("name").toString().trimmed();
        item.rating = json.value("rating").toInt(-1);
        item.added = QDateTime::fromString(json.value("added").toString(), Qt::ISODateWithMs);
        const QJsonArray tags = json.value("tags").toArray();
        for (const auto &tag : tags) {
            if (!tag.isString()) {
                emit errorOccurred("标签格式错误，请检查清单。");
                return false;
            }
            item.tags.append(tag.toString());
        }
        if (item.path.trimmed().isEmpty() || item.name.isEmpty() || !json.value("tags").isArray()
            || item.rating < 0 || item.rating > 5 || !item.added.isValid()) {
            emit errorOccurred(tr("清单中第 %1 条记录无效，导入已取消。").arg(items.size() + 1));
            return false;
        }
        if (!item.path.startsWith(":/")) {
            item.path = QDir::cleanPath(directory.absoluteFilePath(item.path));
        }
        items.append(item);
    }
    return true;
}

void StickerModel::openLibrary()
{
    if (!QFileInfo::exists(m_fileName)) {
        // 只在第一次启动时写入示例，用户清空后的空清单同样有效。
        append({
            {":/samples/1f63b.png", "心动了", {"猫猫", "喜欢"}, 5},
            {":/samples/1f60e.png", "稳住，能赢", {"自信", "日常"}, 4},
            {":/samples/1f979.png", "感动到哭", {"感动", "日常"}, 5},
            {":/samples/1f389.png", "好耶！", {"庆祝", "开心"}, 4},
            {":/samples/1f634.png", "先睡为敬", {"晚安", "日常"}, 3},
            {":/samples/1f640.png", "什么情况", {"猫猫", "震惊"}, 4},
            {":/samples/1f602.png", "笑不活了", {"开心", "日常"}, 5},
            {":/samples/1f44d.png", "给你点赞", {"赞同", "日常"}, 3}
        });
        return;
    }
    QList<Sticker> loaded;
    if (!read(m_fileName, loaded)) {
        m_readOnly = true;
        return;
    }
    beginResetModel();
    m_items = loaded;
    endResetModel();
}

int StickerModel::importJson(const QString &path)
{
    QList<Sticker> loaded;
    return read(path, loaded) ? append(loaded) : -1;
}

bool StickerModel::exportJson(const QString &path)
{
    return save(path, m_items);
}

void StickerFilter::setCriteria(const QString &text, int minimum)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
#endif
    m_text = text.trimmed();
    m_minimum = minimum;
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    endFilterChange(Direction::Rows);
#else
    invalidateFilter();
#endif
}

bool StickerFilter::filterAcceptsRow(int row, const QModelIndex &parent) const
{
    const auto item = sourceModel()->index(row, 0, parent);
    const QString name = item.data().toString();
    const QStringList tags = item.data(StickerModel::TagsRole).toStringList();
    return item.data(StickerModel::RatingRole).toInt() >= m_minimum
        && (name.contains(m_text, Qt::CaseInsensitive)
            || tags.join(' ').contains(m_text, Qt::CaseInsensitive));
}
