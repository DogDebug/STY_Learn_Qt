#include "gamewidget.h"

#include <QKeyEvent>
#include <QPainter>

namespace {
QColor tileColor(quint64 value)
{
    switch (value) {
    case 0:    return QColor("#423c33");
    case 2:    return QColor("#f4e5d1");
    case 4:    return QColor("#eed4ae");
    case 8:    return QColor("#ffb777");
    case 16:   return QColor("#f89461");
    case 32:   return QColor("#ee7557");
    case 64:   return QColor("#d9513f");
    case 128:  return QColor("#f5ce67");
    case 256:  return QColor("#eab64e");
    case 512:  return QColor("#cf9638");
    case 1024: return QColor("#95c1a0");
    case 2048: return QColor("#aff2ba");
    default:   return QColor("#f6f5c7");
    }
}
}

GameWidget::GameWidget(QWidget *parent) : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(280, 280);

    m_highlightTimer.setSingleShot(true);
    m_highlightTimer.setInterval(180);
    connect(&m_highlightTimer, &QTimer::timeout, this, [this] {
        m_newTile = {-1, -1};
        update();
    });
}

QSize GameWidget::sizeHint() const
{
    return {460, 460};
}

void GameWidget::newGame(int size)
{
    m_highlightTimer.stop();
    m_newTile = {-1, -1};
    m_board.reset(size);
    m_state = State::Playing;
    m_targetReported = false;
    update();
    setFocus(Qt::OtherFocusReason);
    emit scoreChanged(m_board.score());
    emit roundStarted();
}

void GameWidget::togglePause()
{
    if (m_state == State::Ended) {
        return;
    }
    m_state = m_state == State::Playing ? State::Paused : State::Playing;
    update();
    setFocus(Qt::OtherFocusReason);
    emit pauseChanged(m_state == State::Paused);
}

void GameWidget::keyPressEvent(QKeyEvent *event)
{
    using Direction = MergeBoard::Direction;
    Direction direction;
    switch (event->key()) {
    case Qt::Key_Left:  case Qt::Key_A: direction = Direction::Left; break;
    case Qt::Key_Right: case Qt::Key_D: direction = Direction::Right; break;
    case Qt::Key_Up:    case Qt::Key_W: direction = Direction::Up; break;
    case Qt::Key_Down:  case Qt::Key_S: direction = Direction::Down; break;
    default: QWidget::keyPressEvent(event); return;
    }

    event->accept();
    // 棋盘只响应键盘事件；方块有移动或合并时才生成新数字。
    if (m_state != State::Playing || !m_board.move(direction)) {
        return;
    }

    m_newTile = m_board.spawnTile();
    m_highlightTimer.start(); // 定时器只负责取消高亮，不会自动移动方块。
    update(); // 投递 QPaintEvent，由事件循环触发 paintEvent。
    emit scoreChanged(m_board.score());

    if (!m_targetReported && m_board.reachedTarget()) {
        m_targetReported = true;
        emit targetReached();
    }
    if (!m_board.canMove()) {
        m_state = State::Ended;
        emit roundEnded();
    }
}

// 所有 QPainter 绘制都放在 paintEvent 中。
void GameWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);

    // 取内切正方形，保证控件非正方形时棋盘仍为正方形。
    const qreal side = qMin(width(), height()) - 2;
    const QRectF boardRect((width() - side) / 2, (height() - side) / 2, side, side);
    painter.setBrush(QColor("#2c2924"));
    painter.drawRoundedRect(boardRect, 18, 18);

    const int size = m_board.size();
    const qreal gap = side / 48;
    const qreal tile = (side - gap * (size + 1)) / size;
    for (int row = 0; row < size; ++row) {
        for (int column = 0; column < size; ++column) {
            const QRectF cell(boardRect.left() + gap + column * (tile + gap),
                              boardRect.top() + gap + row * (tile + gap), tile, tile);
            const quint64 value = m_board.tileAt(row, column);
            painter.setBrush(tileColor(value));
            painter.setPen(Qt::NoPen);
            if (QPoint(column, row) == m_newTile) {
                painter.setPen(QPen(QColor("#fff8eb"), 2));
            }
            painter.drawRoundedRect(cell, 9, 9);

            if (value != 0) {
                const QString text = QString::number(value);
                QFont numberFont = font();
                numberFont.setBold(true);
                numberFont.setPixelSize(qRound(tile * qMin(0.45, 1.27 / text.size())));
                painter.setFont(numberFont);
                painter.setPen(value == 64 ? QColor("#fff9ef") : QColor("#30231c"));
                painter.drawText(cell, Qt::AlignCenter, text);
            }
        }
    }

    if (m_state == State::Playing) {
        return;
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(32, 28, 23, 223));
    painter.drawRoundedRect(boardRect, 18, 18);
    QFont overlayFont = font();
    overlayFont.setPixelSize(34);
    overlayFont.setBold(true);
    painter.setFont(overlayFont);
    painter.setPen(QColor("#fff3e0"));
    const bool paused = m_state == State::Paused;
    painter.drawText(boardRect.translated(0, -16), Qt::AlignCenter,
                     paused ? tr("已暂停") : tr("本局结束"));
    overlayFont.setPixelSize(15);
    overlayFont.setBold(false);
    painter.setFont(overlayFont);
    painter.drawText(boardRect.translated(0, 25), Qt::AlignCenter,
                     paused ? tr("按 P 或点击继续") : tr("点击重新开始，再玩一局"));
}
