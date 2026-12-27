#include "linkboard.h"

#include <QRandomGenerator>

#include <algorithm>

void LinkBoard::reset(int rows, int columns, int kinds)
{
    Q_ASSERT(rows > 0 && rows <= MaxRows && columns > 0 && columns <= MaxColumns);
    Q_ASSERT((rows * columns) % 2 == 0 && kinds > 0 && kinds <= PatternCount);
    m_rows = rows;
    m_columns = columns;
    m_remainingPairs = rows * columns / 2;
    m_tiles = {};

    QList<int> tiles;
    for (int pair = 0; pair < m_remainingPairs; ++pair) {
        const int kind = 1 + pair % kinds;
        tiles.append(kind);
        tiles.append(kind);
    }
    std::shuffle(tiles.begin(), tiles.end(), *QRandomGenerator::global());

    int index = 0;
    for (int row = 1; row <= m_rows; ++row) {
        for (int column = 1; column <= m_columns; ++column) {
            m_tiles[row][column] = tiles[index++];
        }
    }
    reshuffleIfBlocked();
}

int LinkBoard::tileAt(QPoint cell) const
{
    if (cell.x() < 1 || cell.x() > m_columns || cell.y() < 1 || cell.y() > m_rows) {
        return 0;
    }
    return m_tiles[cell.y()][cell.x()];
}

bool LinkBoard::clearLine(QPoint from, QPoint to) const
{
    if (from.x() != to.x() && from.y() != to.y()) {
        return false;
    }
    if (from == to) {
        return true;
    }

    const QPoint delta = to - from;
    const QPoint step(qBound(-1, delta.x(), 1), qBound(-1, delta.y(), 1));
    // 起点和终点由调用方判断；这里只检查线段中间有没有被牌挡住。
    for (QPoint cell = from + step; cell != to; cell += step) {
        if (tileAt(cell) != 0) {
            return false;
        }
    }
    return true;
}

QList<QPoint> LinkBoard::pathBetween(QPoint from, QPoint to) const
{
    if (from == to || tileAt(from) == 0 || tileAt(from) != tileAt(to)) {
        return {};
    }
    if (clearLine(from, to)) {
        return {from, to};
    }

    // 一次转弯：只有两种转角，转角必须是空格。
    for (const QPoint corner : {QPoint(from.x(), to.y()), QPoint(to.x(), from.y())}) {
        if (tileAt(corner) == 0 && clearLine(from, corner) && clearLine(corner, to)) {
            return {from, corner, to};
        }
    }

    // 两次转弯：找到共用的中间列或中间行，连外侧空圈也一起检查。
    for (int column = 0; column <= m_columns + 1; ++column) {
        const QPoint first(column, from.y());
        const QPoint second(column, to.y());
        if (first == second || tileAt(first) || tileAt(second)) {
            continue;
        }
        if (clearLine(from, first) && clearLine(first, second) && clearLine(second, to)) {
            return {from, first, second, to};
        }
    }
    for (int row = 0; row <= m_rows + 1; ++row) {
        const QPoint first(from.x(), row);
        const QPoint second(to.x(), row);
        if (first == second || tileAt(first) || tileAt(second)) {
            continue;
        }
        if (clearLine(from, first) && clearLine(first, second) && clearLine(second, to)) {
            return {from, first, second, to};
        }
    }
    return {};
}

bool LinkBoard::removePair(QPoint from, QPoint to)
{
    if (pathBetween(from, to).isEmpty()) {
        return false;
    }
    m_tiles[from.y()][from.x()] = 0;
    m_tiles[to.y()][to.x()] = 0;
    --m_remainingPairs;
    return true;
}

QList<QPoint> LinkBoard::occupiedCells() const
{
    QList<QPoint> cells;
    for (int row = 1; row <= m_rows; ++row) {
        for (int column = 1; column <= m_columns; ++column) {
            if (m_tiles[row][column] != 0) {
                cells.append(QPoint(column, row));
            }
        }
    }
    return cells;
}

bool LinkBoard::hasMatch() const
{
    const auto cells = occupiedCells();
    for (qsizetype first = 0; first < cells.size(); ++first) {
        for (qsizetype second = first + 1; second < cells.size(); ++second) {
            if (!pathBetween(cells[first], cells[second]).isEmpty()) {
                return true;
            }
        }
    }
    return false;
}

bool LinkBoard::reshuffleIfBlocked()
{
    if (m_remainingPairs == 0 || hasMatch()) {
        return false;
    }

    // 死局只重排剩余牌，已消除的格子和牌的种类数量保持不变。
    const auto cells = occupiedCells();
    QList<int> kinds;
    for (const QPoint cell : cells) {
        kinds.append(tileAt(cell));
    }
    std::shuffle(kinds.begin(), kinds.end(), *QRandomGenerator::global());

    // 按行排列的前两张牌在同一行时直连，分属两行时可从左边绕行。
    // 把第一张的同款换到第二个位置，可保证洗牌后下一步一定可走。
    const auto partner = std::find(kinds.begin() + 1, kinds.end(), kinds.front());
    Q_ASSERT(partner != kinds.end());
    std::iter_swap(kinds.begin() + 1, partner);
    for (qsizetype index = 0; index < cells.size(); ++index) {
        const QPoint cell = cells[index];
        m_tiles[cell.y()][cell.x()] = kinds[index];
    }
    return true;
}
