#include "mergeboard.h"

#include <QRandomGenerator>

void MergeBoard::reset(int size)
{
    m_size = qBound(3, size, MaxSize);
    m_tiles = {};
    m_score = 0;
    spawnTile();
    spawnTile();
}

QPoint MergeBoard::positionInLine(Direction direction, int line, int offset) const
{
    // 按移动方向从靠边的一侧读入，四个方向就能共用同一套合并逻辑。
    switch (direction) {
    case Direction::Left:  return {offset, line};
    case Direction::Right: return {m_size - 1 - offset, line};
    case Direction::Up:    return {line, offset};
    case Direction::Down:  return {line, m_size - 1 - offset};
    }
    Q_UNREACHABLE();
}

bool MergeBoard::move(Direction direction)
{
    bool changed = false;
    for (int line = 0; line < m_size; ++line) {
        Line numbers{};
        int count = 0;
        for (int offset = 0; offset < m_size; ++offset) {
            const QPoint cell = positionInLine(direction, line, offset);
            const quint64 value = tileAt(cell.y(), cell.x());
            if (value != 0) {
                numbers[count++] = value;
            }
        }

        // 去掉空格后，从靠边的一侧依次合并；刚合成的方块本轮不再合并。
        Line merged{};
        int write = 0;
        for (int read = 0; read < count; ++read) {
            quint64 value = numbers[read];
            if (read + 1 < count && value == numbers[read + 1]) {
                value *= 2;
                m_score += value;
                ++read;
            }
            merged[write++] = value;
        }

        for (int offset = 0; offset < m_size; ++offset) {
            const QPoint cell = positionInLine(direction, line, offset);
            quint64 &value = m_tiles[cell.y()][cell.x()];
            if (value != merged[offset]) {
                changed = true;
                value = merged[offset];
            }
        }
    }
    return changed;
}

QPoint MergeBoard::spawnTile()
{
    std::array<QPoint, MaxSize * MaxSize> empty{};
    int count = 0;
    for (int row = 0; row < m_size; ++row) {
        for (int column = 0; column < m_size; ++column) {
            if (tileAt(row, column) == 0) {
                empty[count++] = QPoint(column, row);
            }
        }
    }
    if (count == 0) {
        return {-1, -1};
    }

    auto *random = QRandomGenerator::global();
    const QPoint cell = empty[random->bounded(count)];
    m_tiles[cell.y()][cell.x()] = random->bounded(10) == 0 ? 4 : 2;
    return cell;
}

bool MergeBoard::canMove() const
{
    for (int row = 0; row < m_size; ++row) {
        for (int column = 0; column < m_size; ++column) {
            const quint64 value = tileAt(row, column);
            if (value == 0
                || (column + 1 < m_size && value == tileAt(row, column + 1))
                || (row + 1 < m_size && value == tileAt(row + 1, column))) {
                return true;
            }
        }
    }
    return false;
}

bool MergeBoard::reachedTarget() const
{
    for (int row = 0; row < m_size; ++row) {
        for (int column = 0; column < m_size; ++column) {
            if (tileAt(row, column) >= 2048) {
                return true;
            }
        }
    }
    return false;
}
