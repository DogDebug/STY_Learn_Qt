#pragma once

#include <QListView>
#include <QStandardItemModel>
#include <QThreadPool>

// 一页只保留九张缩略图。翻页后丢弃旧的解码结果，避免大目录占满内存。
class PreviewGrid : public QListView {
public:
    explicit PreviewGrid(QWidget *parent);
    ~PreviewGrid() override;
    void display(const QStringList &paths, const QStringList &states);
    void updateTile(int row, const QString &path, const QString &state);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    QStandardItemModel m_model;
    QThreadPool m_pool;
};
