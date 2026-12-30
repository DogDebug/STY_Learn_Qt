#pragma once

#include <QAbstractListModel>
#include <QCache>
#include <QDateTime>
#include <QImage>
#include <QSet>
#include <QSortFilterProxyModel>

// Model 底层仓库保存的就是 Sticker 对象。缩略图单独缓存，不写进清单。
struct Sticker {
    QString path;
    QString name;
    QStringList tags;
    int rating = 0;
    QDateTime added = QDateTime::currentDateTimeUtc();
};

// ============================================================
// 自定义列表模型：继承 QAbstractListModel
// - rowCount 告诉 View 有多少行；
// - data 按 role 返回显示、编辑、缩略图等数据；
// - setData 把 View/Delegate 的编辑结果写回底层数据；
// - 增删行通过 begin/end 通知 View。
// ============================================================
class StickerModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Role { PathRole = Qt::UserRole + 1, TagsRole, RatingRole, AddedRole };
    explicit StickerModel(const QString &fileName, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    bool edit(int row, const QString &name, const QStringList &tags, int rating);
    bool removeRows(int row, int count, const QModelIndex &parent = {}) override;
    int append(const QList<Sticker> &items);
    void openLibrary();
    int importJson(const QString &path);
    bool exportJson(const QString &path);
    bool contains(const QString &path) const;
    static QStringList parseTags(QString text);

signals:
    void errorOccurred(const QString &reason);
    void thumbnailRequested(const QString &path) const;

private:
    bool save(const QString &fileName, const QList<Sticker> &items);
    bool read(const QString &fileName, QList<Sticker> &items);
    void requestThumbnail(const QString &path);

    QString m_fileName;
    QList<Sticker> m_items;
    QCache<QString, QImage> m_thumbnails{128};
    QSet<QString> m_loading;
    bool m_readOnly = false;
};

class StickerFilter : public QSortFilterProxyModel {
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    void setCriteria(const QString &text, int minimum);

protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;

private:
    QString m_text;
    int m_minimum = 0;
};
