// ============================================================
// 自定义游戏控件 LinkWidget：利用 QPainter 绘制连连看棋盘。
//
// 要点：
// 1. 继承 QWidget，重写 paintEvent 实现自绘；
// 2. 使用二维数组保存棋盘数据，与绘制逻辑分离；
// 3. 所有 QPainter 绘制都放在 paintEvent 中；
// 4. 根据窗口尺寸动态计算棋盘及方块的位置。
// ============================================================

#pragma once

#include "linkboard.h"

#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>

#include <optional>

class LinkWidget : public QWidget {
    Q_OBJECT

public:
    explicit LinkWidget(QWidget *parent = nullptr);
    QSize sizeHint() const override;
    void newGame(int rows, int columns, int kinds);

signals:
    void progressChanged(int steps, int remainingPairs);
    void timeChanged(int seconds);
    void messageChanged(const QString &message);
    void roundWon(int steps, int seconds);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QRectF boardRect() const;
    QRectF tileRect(QPoint cell, const QRectF &board) const;
    void finishFeedback();
    void updateClock();

    LinkBoard m_board;
    QElapsedTimer m_elapsed;
    QTimer m_clockTimer;
    QTimer m_feedbackTimer;
    std::optional<QPoint> m_first;
    std::optional<QPoint> m_second;
    QList<QPoint> m_path;
    int m_steps = 0;
    int m_seconds = 0;
};
