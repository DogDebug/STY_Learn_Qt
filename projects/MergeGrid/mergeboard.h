#pragma once

#include <QPoint>
#include <QtTypes>

#include <array>

// 只保存棋盘数据和合并规则，键盘事件、绘制和分数显示交给界面。
class MergeBoard {
public:
    enum class Direction { Left, Right, Up, Down };

    void reset(int size);
    bool move(Direction direction);
    QPoint spawnTile();
    bool canMove() const;
    bool reachedTarget() const;

    int size() const { return m_size; }
    quint64 score() const { return m_score; }
    quint64 tileAt(int row, int column) const { return m_tiles[row][column]; }

private:
    static constexpr int MaxSize = 5;
    using Line = std::array<quint64, MaxSize>;

    QPoint positionInLine(Direction direction, int line, int offset) const;

    std::array<Line, MaxSize> m_tiles{};
    int m_size = 4;
    quint64 m_score = 0;
};
