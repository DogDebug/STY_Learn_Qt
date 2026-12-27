#include "gamewidget.h"

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QStatusBar>
#include <QVBoxLayout>

namespace {
QLabel *addScoreCard(QHBoxLayout *row, QWidget *parent, const QString &title)
{
    auto *card = new QFrame(parent);
    card->setObjectName("scoreCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 7, 14, 8);
    layout->setSpacing(1);
    auto *label = new QLabel(title, card);
    label->setObjectName("scoreCaption");
    auto *value = new QLabel("0", card);
    value->setObjectName("scoreValue");
    layout->addWidget(label);
    layout->addWidget(value);
    row->addWidget(card);
    return value;
}
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv); // 应用对象，负责事件循环。
    app.setOrganizationName("STY_Learn_Qt");
    app.setApplicationName("MergeGrid");
    QSettings settings;

    // 1. 从 .qrc 资源加载 QSS 样式表。
    QFile qss(":/style.qss");
    if (qss.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));
    } else {
        qWarning("Failed to load :/style.qss");
    }

    // 2. 创建窗口和垂直布局。
    // window 是栈对象，子控件由对象树自动管理。
    QMainWindow window;
    window.setWindowTitle(QObject::tr("2048 · 数字合并"));
    auto *content = new QWidget(&window);
    content->setObjectName("gameContent");
    window.setCentralWidget(content);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(24, 20, 24, 12);
    layout->setSpacing(12);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel("2048", content);
    title->setObjectName("gameTitle");
    header->addWidget(title, 1);
    QLabel *scoreValue = addScoreCard(header, content, QObject::tr("当前分数"));
    QLabel *bestValue = addScoreCard(header, content, QObject::tr("最高分"));
    layout->addLayout(header);

    auto *rule = new QLabel(QObject::tr("方向键 / WASD 移动 · 合并相同数字，拼到 2048"), content);
    rule->setObjectName("rule");
    rule->setWordWrap(true);
    layout->addWidget(rule);

    auto *game = new GameWidget(content);
    layout->addWidget(game, 1);

    auto *controls = new QHBoxLayout;
    auto *difficulty = new QComboBox(content);
    difficulty->setAccessibleName(QObject::tr("棋盘尺寸"));
    difficulty->addItem(QObject::tr("挑战  3 × 3"), 3);
    difficulty->addItem(QObject::tr("标准  4 × 4"), 4);
    difficulty->addItem(QObject::tr("宽松  5 × 5"), 5);
    difficulty->setCurrentIndex(1);
    auto *pause = new QPushButton(QObject::tr("暂停"), content);
    pause->setToolTip(QObject::tr("暂停或继续（P）"));
    auto *restart = new QPushButton(QObject::tr("重新开始"), content);
    restart->setObjectName("primary");
    controls->addWidget(difficulty);
    controls->addStretch();
    controls->addWidget(pause);
    controls->addWidget(restart);
    layout->addLayout(controls);

    // 3. 控件发出自定义信号后，由主窗口更新分数和状态栏。
    QStatusBar *status = window.statusBar();
    const auto startRound = [game, difficulty] {
        game->newGame(difficulty->currentData().toInt());
    };
    QObject::connect(restart, &QPushButton::clicked, game, startRound);
    QObject::connect(difficulty, &QComboBox::activated, game, startRound);
    QObject::connect(pause, &QPushButton::clicked, game, &GameWidget::togglePause);
    auto *pauseShortcut = new QShortcut(QKeySequence(Qt::Key_P), &window);
    pauseShortcut->setAutoRepeat(false);
    QObject::connect(pauseShortcut, &QShortcut::activated, game, &GameWidget::togglePause);

    QObject::connect(game, &GameWidget::scoreChanged, &window, [=, &settings](quint64 score) {
        const QString key = QStringLiteral("bestScore/%1").arg(difficulty->currentData().toInt());
        quint64 best = settings.value(key, 0).toULongLong();
        if (score > best) {
            best = score;
            settings.setValue(key, QVariant::fromValue(best));
        }
        scoreValue->setText(QString::number(score));
        bestValue->setText(QString::number(best));
    });
    QObject::connect(game, &GameWidget::roundStarted, &window, [=] {
        pause->setEnabled(true);
        pause->setText(QObject::tr("暂停"));
        status->showMessage(QObject::tr("新局开始"));
    });
    QObject::connect(game, &GameWidget::pauseChanged, &window, [=](bool paused) {
        pause->setText(paused ? QObject::tr("继续") : QObject::tr("暂停"));
        status->showMessage(paused ? QObject::tr("已暂停") : QObject::tr("继续游戏"));
    });
    QObject::connect(game, &GameWidget::targetReached, &window, [=] {
        status->showMessage(QObject::tr("已合成 2048，可以继续挑战更大的数字"));
    });
    QObject::connect(game, &GameWidget::roundEnded, &window, [=] {
        pause->setEnabled(false);
        status->showMessage(QObject::tr("没有可移动的方块"));
    });

    window.resize(526, 690);
    startRound();
    window.show();
    return app.exec();
}
