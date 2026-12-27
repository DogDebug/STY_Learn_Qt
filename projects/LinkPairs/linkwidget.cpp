#include "linkwidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <array>

namespace {
// 使用统一的 24 × 24 坐标绘制牌面，缩放时图案比例保持一致。
QPainterPath pattern(int kind)
{
    QPainterPath path;
    switch (kind) {
    case 1:
        path.addEllipse(QRectF(-10, -10, 20, 20));
        path.addEllipse(QRectF(-4, -4, 8, 8));
        break;
    case 2:
        path.addPolygon(QPolygonF{{0, -11}, {11, 0}, {0, 11}, {-11, 0}});
        break;
    case 3:
        path.addPolygon(QPolygonF{{0, -11}, {11, 9}, {-11, 9}});
        break;
    case 4:
        path.addRoundedRect(QRectF(-10, -3, 20, 6), 2, 2);
        path.addRoundedRect(QRectF(-3, -10, 6, 20), 2, 2);
        path.setFillRule(Qt::WindingFill);
        break;
    case 5: {
        // 两圆只取相减的部分，得到月牙。
        QPainterPath cutout;
        path.addEllipse(QRectF(-9, -11, 18, 22));
        cutout.addEllipse(QRectF(-3, -12, 15, 16));
        path = path.subtracted(cutout);
        break;
    }
    case 6:
        path.addPolygon(QPolygonF{{0, -12}, {3, -4}, {11, -4}, {5, 2},
                                  {7, 10}, {0, 6}, {-7, 10}, {-5, 2},
                                  {-11, -4}, {-3, -4}});
        break;
    case 7:
        for (int x : {-9, -2, 5}) {
            path.addRoundedRect(QRectF(x, -8, 4, 16), 2, 2);
        }
        break;
    case 8:
        path.addPolygon(QPolygonF{{-6, -9}, {6, -9}, {11, 0},
                                  {6, 9}, {-6, 9}, {-11, 0}});
        path.addEllipse(QRectF(-3, -3, 6, 6));
        break;
    case 9:
        for (int x : {-8, 2}) {
            for (int y : {-8, 2}) {
                path.addEllipse(QRectF(x, y, 6, 6));
            }
        }
        break;
    case 10:
        path.addRoundedRect(QRectF(-9, -9, 18, 18), 3, 3);
        path.addRect(QRectF(-4, -4, 8, 8));
        break;
    }
    return path;
}

const std::array<QColor, LinkBoard::PatternCount> Ink{
    QColor("#087567"), QColor("#a04223"), QColor("#554491"), QColor("#20638f"),
    QColor("#8b4166"), QColor("#835c0a"), QColor("#435b21"), QColor("#944552"),
    QColor("#3a5982"), QColor("#725232")
};

const std::array<QColor, LinkBoard::PatternCount> Paper{
    QColor("#c8f0e4"), QColor("#f8dfcd"), QColor("#e5def7"), QColor("#d7e9f8"),
    QColor("#f4dfeb"), QColor("#f5eac5"), QColor("#e0e8c6"), QColor("#f0d9d9"),
    QColor("#dae6f6"), QColor("#efe1cf")
};
}

LinkWidget::LinkWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(320, 245);

    m_clockTimer.setInterval(200);
    connect(&m_clockTimer, &QTimer::timeout, this, &LinkWidget::updateClock);
    m_feedbackTimer.setSingleShot(true);
    connect(&m_feedbackTimer, &QTimer::timeout, this, &LinkWidget::finishFeedback);
}

QSize LinkWidget::sizeHint() const
{
    return {656, 484};
}

void LinkWidget::newGame(int rows, int columns, int kinds)
{
    // 先停掉上一局尚未触发的延时操作，再替换棋盘。
    m_feedbackTimer.stop();
    m_clockTimer.stop();
    m_elapsed.invalidate();
    m_path.clear();
    m_first.reset();
    m_second.reset();
    m_steps = 0;
    m_seconds = 0;
    m_board.reset(rows, columns, kinds);
    update();
    emit progressChanged(m_steps, m_board.remainingPairs());
    emit timeChanged(m_seconds);
    emit messageChanged(tr("点击任意一张牌开始计时"));
}

QRectF LinkWidget::boardRect() const
{
    const int columns = m_board.columns();
    const int rows = m_board.rows();
    // 除了实际牌阵，两边各预留半格展示绕到牌阵外侧的连线。
    const qreal cell = qMin((width() - 2.0) / (columns + 1), (height() - 2.0) / (rows + 1));
    const QSizeF size(cell * (columns + 1), cell * (rows + 1));
    return QRectF(QPointF((width() - size.width()) / 2, (height() - size.height()) / 2), size);
}

QRectF LinkWidget::tileRect(QPoint cell, const QRectF &board) const
{
    const qreal tile = board.width() / (m_board.columns() + 1);
    return QRectF(board.topLeft() + QPointF((cell.x() - 0.5) * tile, (cell.y() - 0.5) * tile),
                  QSizeF(tile, tile));
}

void LinkWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    if (m_feedbackTimer.isActive() || m_board.remainingPairs() == 0) {
        return;
    }

    const QRectF board = boardRect();
    const QPointF cursor = event->position();
    if (!board.contains(cursor)) {
        return;
    }
    const qreal tile = board.width() / (m_board.columns() + 1);
    const QPoint cell(static_cast<int>((cursor.x() - board.left()) / tile + 0.5),
                      static_cast<int>((cursor.y() - board.top()) / tile + 0.5));
    const qreal inset = tile * 0.07;
    if (!m_board.tileAt(cell) || !tileRect(cell, board).adjusted(inset, inset, -inset, -inset).contains(cursor)) {
        return;
    }

    if (!m_elapsed.isValid()) {
        m_elapsed.start();
        m_clockTimer.start();
    }

    if (!m_first) {
        m_first = cell;
        update();
        emit messageChanged(tr("再选一张相同图案的牌"));
        return;
    }
    if (cell == *m_first) {
        m_first.reset();
        update();
        emit messageChanged(tr("已取消选择"));
        return;
    }

    m_second = cell;
    ++m_steps;
    m_path = m_board.pathBetween(*m_first, *m_second);
    // 用单次 QTimer 延迟清除反馈。反馈期间锁住点击，重开时可取消定时器。
    m_feedbackTimer.start(m_path.isEmpty() ? 350 : 260);
    update();
    emit progressChanged(m_steps, m_board.remainingPairs());
    if (m_path.isEmpty()) {
        const bool same = m_board.tileAt(*m_first) == m_board.tileAt(*m_second);
        emit messageChanged(same ? tr("连线被挡住了") : tr("两张牌的图案不同"));
    } else {
        emit messageChanged(tr("配对成功"));
    }
}

void LinkWidget::finishFeedback()
{
    const bool matched = !m_path.isEmpty() && m_board.removePair(*m_first, *m_second);
    m_first.reset();
    m_second.reset();
    m_path.clear();

    if (matched) {
        emit progressChanged(m_steps, m_board.remainingPairs());
        if (m_board.remainingPairs() == 0) {
            m_clockTimer.stop();
            updateClock();
            update();
            emit messageChanged(tr("已清空棋盘"));
            emit roundWon(m_steps, m_seconds);
            return;
        }
        if (m_board.reshuffleIfBlocked()) {
            emit messageChanged(tr("没有可连的牌，已重排剩余牌"));
        }
    }
    update();
}

void LinkWidget::updateClock()
{
    const int seconds = static_cast<int>(m_elapsed.elapsed() / 1000);
    if (seconds != m_seconds) {
        m_seconds = seconds;
        emit timeChanged(m_seconds);
    }
}

void LinkWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF board = boardRect();

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#142f2d"));
    painter.drawRoundedRect(board, 18, 18);
    const qreal cellSize = board.width() / (m_board.columns() + 1);
    const qreal inset = cellSize * 0.07;

    for (int row = 1; row <= m_board.rows(); ++row) {
        for (int column = 1; column <= m_board.columns(); ++column) {
            const QPoint cell(column, row);
            const QRectF tile = tileRect(cell, board).adjusted(inset, inset, -inset, -inset);
            const int kind = m_board.tileAt(cell);
            const bool selected = m_first == cell || m_second == cell;

            painter.setPen(Qt::NoPen);
            if (selected) {
                const QColor border = m_second && m_path.isEmpty() ? QColor("#ff9a85") : QColor("#83f5cd");
                painter.setPen(QPen(border, 3));
            }
            painter.setBrush(kind ? Paper[kind - 1] : QColor("#1c3b39"));
            painter.drawRoundedRect(tile, 7, 7);
            if (kind) {
                painter.save();
                painter.translate(tile.center());
                const qreal scale = cellSize * 0.48 / 24;
                painter.scale(scale, scale);
                painter.setPen(Qt::NoPen);
                painter.setBrush(Ink[kind - 1]);
                painter.drawPath(pattern(kind));
                painter.restore();
            }
        }
    }

    if (!m_path.isEmpty()) {
        // 外圈格子的中心正好落在外边缘，内收一点，让描边完整显示。
        const QRectF safeLineArea = board.adjusted(10, 10, -10, -10);
        QPolygonF points;
        for (const QPoint cell : m_path) {
            const QPointF center = tileRect(cell, board).center();
            points.append(QPointF(qBound(safeLineArea.left(), center.x(), safeLineArea.right()),
                                 qBound(safeLineArea.top(), center.y(), safeLineArea.bottom())));
        }
        painter.setPen(QPen(QColor("#255b50"), 7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPolyline(points);
        painter.setPen(QPen(QColor("#9affda"), 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPolyline(points);
    }
}
