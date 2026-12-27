#pragma once

#include <QList>
#include <QPoint>

#include <array>

// 棋盘带一圈恒为空的边界，允许连线从牌阵外侧绕行。
// 坐标使用 QPoint，x 是列，y 是行，最外圈的坐标从 0 开始。
class LinkBoard {
public:
    static constexpr int PatternCount = 10;

    void reset(int rows, int columns, int kinds);
    int tileAt(QPoint cell) const;
    QList<QPoint> pathBetween(QPoint from, QPoint to) const;
    bool removePair(QPoint from, QPoint to);
    bool reshuffleIfBlocked();

    int rows() const { return m_rows; }
    int columns() const { return m_columns; }
    int remainingPairs() const { return m_remainingPairs; }

private:
    static constexpr int MaxRows = 8;
    static constexpr int MaxColumns = 10;

    QList<QPoint> occupiedCells() const;
    bool clearLine(QPoint from, QPoint to) const;
    bool hasMatch() const;

    std::array<std::array<int, MaxColumns + 2>, MaxRows + 2> m_tiles{};
    int m_rows = 4;
    int m_columns = 6;
    int m_remainingPairs = 0;
};
