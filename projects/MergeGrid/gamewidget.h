// ============================================================
// 自定义游戏控件 GameWidget：利用 QPainter 绘制数字合并棋盘。
//
// 要点：
// 1. 继承 QWidget，重写 paintEvent 实现自绘；
// 2. 使用二维数组保存棋盘数据，与绘制逻辑分离；
// 3. 所有 QPainter 绘制都放在 paintEvent 中；
// 4. 根据窗口尺寸动态计算棋盘及方块的位置。
// ============================================================

#pragma once

#include "mergeboard.h"

#include <QTimer>
#include <QWidget>

class GameWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameWidget(QWidget *parent = nullptr);
    QSize sizeHint() const override;

    void newGame(int size);
    void togglePause();

signals:
    void scoreChanged(quint64 score);
    void roundStarted();
    void pauseChanged(bool paused);
    void targetReached();
    void roundEnded();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    enum class State { Playing, Paused, Ended };

    MergeBoard m_board;
    State m_state = State::Playing;
    QTimer m_highlightTimer;
    QPoint m_newTile{-1, -1};
    bool m_targetReported = false;
};
