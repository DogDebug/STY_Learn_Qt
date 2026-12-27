#include "linkwidget.h"

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QVBoxLayout>

namespace {
QLabel *addStatCard(QHBoxLayout *row, QWidget *parent, const QString &title)
{
    auto *card = new QFrame(parent);
    card->setObjectName("statCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(15, 7, 15, 8);
    layout->setSpacing(1);
    auto *label = new QLabel(title, card);
    label->setObjectName("statCaption");
    auto *value = new QLabel(card);
    value->setObjectName("statValue");
    layout->addWidget(label);
    layout->addWidget(value);
    row->addWidget(card);
    return value;
}

QString clockText(int seconds)
{
    return QStringLiteral("%1:%2").arg(seconds / 60, 2, 10, QChar('0'))
                                  .arg(seconds % 60, 2, 10, QChar('0'));
}
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv); // 应用对象，负责事件循环。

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
    window.setWindowTitle(QObject::tr("连连看"));
    auto *content = new QWidget(&window);
    content->setObjectName("gameContent");
    window.setCentralWidget(content);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(24, 20, 24, 12);
    layout->setSpacing(12);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel(QObject::tr("连连看"), content);
    title->setObjectName("gameTitle");
    header->addWidget(title, 1);
    QLabel *remainingValue = addStatCard(header, content, QObject::tr("剩余对数"));
    QLabel *stepsValue = addStatCard(header, content, QObject::tr("步数"));
    QLabel *timeValue = addStatCard(header, content, QObject::tr("用时"));
    layout->addLayout(header);

    auto *rule = new QLabel(QObject::tr("点选相同图案 · 连线最多两次转弯，可绕到牌阵外侧"), content);
    rule->setObjectName("rule");
    rule->setWordWrap(true);
    layout->addWidget(rule);

    auto *game = new LinkWidget(content);
    layout->addWidget(game, 1);

    auto *controls = new QHBoxLayout;
    auto *difficulty = new QComboBox(content);
    difficulty->setAccessibleName(QObject::tr("棋盘难度"));
    difficulty->addItem(QObject::tr("入门  4 × 6"));
    difficulty->addItem(QObject::tr("标准  6 × 8"));
    difficulty->addItem(QObject::tr("进阶  8 × 10"));
    difficulty->setCurrentIndex(1);
    auto *restart = new QPushButton(QObject::tr("重新开局"), content);
    restart->setObjectName("primary");
    controls->addWidget(difficulty);
    controls->addStretch();
    controls->addWidget(restart);
    layout->addLayout(controls);

    // 3. 控件发出自定义信号后，由主窗口更新统计和状态栏。
    struct Level { int rows; int columns; int kinds; };
    const auto startRound = [game, difficulty] {
        constexpr Level levels[]{{4, 6, 6}, {6, 8, 8}, {8, 10, LinkBoard::PatternCount}};
        const auto [rows, columns, kinds] = levels[difficulty->currentIndex()];
        game->newGame(rows, columns, kinds);
    };
    QObject::connect(restart, &QPushButton::clicked, game, startRound);
    QObject::connect(difficulty, &QComboBox::activated, game, startRound);
    QObject::connect(game, &LinkWidget::progressChanged, &window, [=](int steps, int remaining) {
        stepsValue->setText(QString::number(steps));
        remainingValue->setText(QString::number(remaining));
    });
    QObject::connect(game, &LinkWidget::timeChanged, &window, [=](int seconds) {
        timeValue->setText(clockText(seconds));
    });
    QObject::connect(game, &LinkWidget::messageChanged, window.statusBar(),
                     [status = window.statusBar()](const QString &message) {
        status->showMessage(message);
    });
    QObject::connect(game, &LinkWidget::roundWon, &window, [&window](int steps, int seconds) {
        QMessageBox::information(&window, QObject::tr("通关"),
                                 QObject::tr("已消除所有牌！\n步数 %1 · 用时 %2")
                                     .arg(steps).arg(clockText(seconds)));
    });

    window.resize(704, 682);
    startRound();
    window.show();
    return app.exec();
}
