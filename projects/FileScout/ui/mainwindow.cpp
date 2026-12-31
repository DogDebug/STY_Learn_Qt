#include "mainwindow.h"
#include "resultmodel.h"

#include <QCheckBox>
#include <QDesktopServices>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QTableView>
#include <QThread>
#include <QThreadPool>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrentRun>
#include <cmath>

namespace {
// 调度器本身在 Worker 线程执行。限制并行数，不为每个子目录都创建新线程。
void parallelScan(const QStringList &dirs, const SearchWorker::Scan &scan)
{
    QThreadPool pool;
    const int count = qMin(int(dirs.size()), qBound(1, QThread::idealThreadCount(), 6));
    pool.setMaxThreadCount(count);
    QAtomicInt next{0};
    QList<QFuture<void>> jobs;
    for (int i = 0; i < count; ++i) {
        jobs.append(QtConcurrent::run(&pool, [&] {
            // 每个目录只领取一次，先完成的线程继续领取下一项。
            for (;;) {
                const int index = next.fetchAndAddRelaxed(1);
                if (index >= dirs.size()) break;
                scan(dirs.at(index));
            }
        }));
    }
    // Lambda 捕获了局部变量，必须等待任务真正结束，避免悬空访问。
    for (auto &job : jobs) job.waitForFinished();
}

QLabel *label(const QString &text, const QString &style)
{
    auto *widget = new QLabel(text);
    widget->setObjectName(style);
    return widget;
}

QDoubleSpinBox *sizeFilter(const QString &placeholder)
{
    auto *box = new QDoubleSpinBox;
    box->setRange(0, 1e10);
    box->setDecimals(2);
    box->setSuffix(" KiB");
    box->setSpecialValueText(placeholder);
    box->setButtonSymbols(QAbstractSpinBox::NoButtons);
    box->setFixedWidth(108);
    return box;
}
}

MainWindow::MainWindow()
{
    setObjectName("root");
    setWindowTitle("FileScout · 文件搜索器");
    resize(1080, 730);
    setMinimumSize(910, 590);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 18, 24, 16);
    root->setSpacing(12);
    auto *head = new QHBoxLayout;
    auto *title = new QVBoxLayout;
    title->setSpacing(1);
    title->addWidget(label("FILE SCOUT    /    LOCAL", "brand"));
    title->addWidget(label("文件搜索器", "title"));
    head->addLayout(title);
    head->addStretch();
    m_state = label("等待搜索", "state");
    head->addWidget(m_state, 0, Qt::AlignVCenter);
    root->addLayout(head);

    auto *controls = new QWidget;
    controls->setObjectName("controls");
    auto *form = new QVBoxLayout(controls);
    form->setContentsMargins(16, 14, 16, 14);
    form->setSpacing(10);
    auto *path = new QHBoxLayout;
    path->addWidget(label("搜索目录", "muted"));
    m_root = new QLineEdit(QDir::toNativeSeparators(QDir::homePath()));
    m_root->setClearButtonEnabled(true);
    m_pick = new QPushButton("选择目录");
    m_parallel = new QCheckBox("并行扫描");
    m_parallel->setChecked(true);
    m_parallel->setToolTip("按一级子目录拆分，最多同时扫描 6 个目录");
    path->addWidget(m_root, 1);
    path->addWidget(m_pick);
    path->addSpacing(10);
    path->addWidget(m_parallel);
    form->addLayout(path);

    auto *filter = new QHBoxLayout;
    m_keyword = new QLineEdit;
    m_keyword->setPlaceholderText("文件名关键词，留空查找全部");
    m_keyword->setClearButtonEnabled(true);
    m_extensions = new QLineEdit;
    m_extensions->setPlaceholderText("扩展名，如 cpp,h");
    m_extensions->setMaximumWidth(190);
    m_minimum = sizeFilter("最小 KiB");
    m_maximum = sizeFilter("最大 KiB");
    m_minimum->setToolTip("最小大小，0 表示不限制");
    m_maximum->setToolTip("最大大小，0 表示不限制");
    m_start = new QPushButton("开始搜索");
    m_start->setObjectName("primary");
    m_pause = new QPushButton("暂停");
    m_cancel = new QPushButton("取消");
    filter->addWidget(m_keyword, 3);
    filter->addWidget(m_extensions, 2);
    filter->addWidget(m_minimum);
    filter->addWidget(new QLabel("–"));
    filter->addWidget(m_maximum);
    filter->addWidget(m_start);
    filter->addWidget(m_pause);
    filter->addWidget(m_cancel);
    form->addLayout(filter);
    root->addWidget(controls);

    auto *stats = new QWidget;
    stats->setObjectName("stats");
    auto *row = new QHBoxLayout(stats);
    row->setContentsMargins(18, 11, 18, 11);
    auto addMetric = [row](const QString &title, const QString &style) {
        auto *box = new QVBoxLayout;
        box->setSpacing(2);
        auto *number = label("0", style);
        box->addWidget(label(title, "muted"));
        box->addWidget(number);
        row->addLayout(box, 1);
        return number;
    };
    m_hits = addMetric("匹配文件", "hits");
    m_count = addMetric("已扫描文件", "metric");
    m_speed = addMetric("平均速度（文件 / 秒）", "metric");
    m_time = addMetric("用时（秒）", "metric");
    root->addWidget(stats);

    // 视图只绑定代理模型，双击时直接由代理索引读取目录列。
    m_model = new ResultModel(this);
    auto *proxy = new QSortFilterProxyModel(this);
    proxy->setSourceModel(m_model);
    proxy->setSortRole(ResultModel::SortRole);
    proxy->setSortCaseSensitivity(Qt::CaseInsensitive);
    m_table = new QTableView;
    m_table->setModel(proxy);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(true);
    m_table->setTextElideMode(Qt::ElideMiddle);
    m_table->setIconSize({36, 24});
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(38);
    auto *header = m_table->horizontalHeader();
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setSectionResizeMode(ResultModel::Folder, QHeaderView::Stretch);
    header->setSortIndicatorClearable(true);
    m_table->setColumnWidth(ResultModel::Name, 260);
    m_table->setColumnWidth(ResultModel::Bytes, 115);
    m_table->setColumnWidth(ResultModel::Modified, 185);
    m_table->setSortingEnabled(true);
    m_table->sortByColumn(-1, Qt::AscendingOrder);
    root->addWidget(m_table, 1);
    m_hint = label("双击文件可打开所在目录，点击表头可排序。", "muted");
    root->addWidget(m_hint);

    // 跨线程传递自定义类型前注册元类型。
    qRegisterMetaType<FileBatch>();
    m_worker = new SearchWorker(parallelScan);
    m_thread = new QThread(this);
    m_worker->moveToThread(m_thread);
    connect(m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    // Worker 后台进度信号 -> 主线程槽。所有模型修改都在主线程进行。
    connect(m_worker, &SearchWorker::resultsReady, this, [this](const FileBatch &batch) {
        m_model->append(batch);
    }, Qt::QueuedConnection);
    connect(m_worker, &SearchWorker::finished, this, &MainWindow::onFinished);
    m_thread->start();
    m_timer = new QTimer(this);
    m_timer->setInterval(100);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::updateStats);
    connect(m_pick, &QPushButton::clicked, this, [this] {
        const auto dir = QFileDialog::getExistingDirectory(this, "选择搜索目录", m_root->text());
        if (!dir.isEmpty()) m_root->setText(QDir::toNativeSeparators(dir));
    });
    connect(m_start, &QPushButton::clicked, this, &MainWindow::startTask);
    connect(m_keyword, &QLineEdit::returnPressed, this, &MainWindow::startTask);
    connect(m_root, &QLineEdit::returnPressed, this, &MainWindow::startTask);
    connect(m_extensions, &QLineEdit::returnPressed, this, &MainWindow::startTask);
    connect(m_pause, &QPushButton::clicked, this, &MainWindow::togglePause);
    connect(m_cancel, &QPushButton::clicked, this, [this] {
        m_worker->requestCancel();
        m_state->setText("正在取消…");
        m_pause->setEnabled(false);
        m_cancel->setEnabled(false);
    });
    connect(m_table, &QTableView::doubleClicked, this, [this](const QModelIndex &index) {
        const auto dir = index.siblingAtColumn(ResultModel::Folder).data().toString();
        if (!QDir(dir).exists() || !QDesktopServices::openUrl(QUrl::fromLocalFile(dir))) {
            m_hint->setText("无法打开所在目录，请检查目录是否存在。");
        }
    });
    setRunning(false);
    m_keyword->setFocus();
}

MainWindow::~MainWindow()
{
    // 析构：窗口关闭时安全停止后台线程。即使正处于暂停状态也会先唤醒再退出。
    m_worker->requestCancel();
    m_thread->quit();
    m_thread->wait();
}

void MainWindow::setRunning(bool running)
{
    m_running = running;
    m_root->setEnabled(!running);
    m_keyword->setEnabled(!running);
    m_extensions->setEnabled(!running);
    m_pick->setEnabled(!running);
    m_parallel->setEnabled(!running);
    m_minimum->setEnabled(!running);
    m_maximum->setEnabled(!running);
    m_start->setEnabled(!running);
    m_pause->setEnabled(running);
    m_pause->setText("暂停");
    m_cancel->setEnabled(running);
}

void MainWindow::startTask()
{
    if (m_running) return;
    SearchQuery query;
    query.root = QDir::fromNativeSeparators(m_root->text().trimmed());
    query.keyword = m_keyword->text().trimmed();
    query.extensions = SearchQuery::parseExtensions(m_extensions->text());
    query.minimum = qint64(std::ceil(m_minimum->value() * 1024.0));
    query.maximum = qint64(std::floor(m_maximum->value() * 1024.0));
    query.parallel = m_parallel->isChecked();
    if (query.maximum && query.minimum > query.maximum) {
        m_hint->setText("最小值不能超过最大值，请调整文件大小范围。");
        return;
    }
    m_model->clear();
    m_worker->reset();
    m_paused = false;
    setRunning(true);
    m_state->setText("搜索中");
    m_hint->setText("双击文件打开所在目录   ·   点击表头排序   ·   跳过目录链接");
    m_clock.start();
    m_elapsed = 0;
    updateStats();
    m_timer->start();
    // invokeMethod 根据 context（m_worker）的线程亲和性，将调用投递到后台线程。
    QMetaObject::invokeMethod(m_worker, [worker = m_worker, query] {
        worker->runTask(query);
    }, Qt::QueuedConnection);
}

void MainWindow::togglePause()
{
    m_paused = !m_paused;
    if (m_paused) m_elapsed += m_clock.elapsed();
    else m_clock.restart();
    m_worker->setPaused(m_paused);
    m_pause->setText(m_paused ? "继续" : "暂停");
    m_state->setText(m_paused ? "已暂停" : "搜索中");
    updateStats();
}

void MainWindow::updateStats()
{
    const qint64 ms = m_elapsed + (m_paused ? 0 : m_clock.elapsed());
    const qint64 count = m_worker->scanned();
    const QLocale locale(QLocale::Chinese);
    m_hits->setText(locale.toString(m_model->rowCount()));
    m_count->setText(locale.toString(count));
    m_speed->setText(locale.toString(count * 1000 / qMax<qint64>(ms, 1)));
    m_time->setText(QString::number(ms / 1000.0, 'f', 3));
}

void MainWindow::onFinished(bool canceled, const QString &error)
{
    m_timer->stop();
    updateStats();
    setRunning(false);
    m_state->setText(!error.isEmpty() ? "无法搜索" : canceled ? "已取消" : "搜索完成");
    if (!error.isEmpty()) m_hint->setText(error);
    else if (canceled) m_hint->setText("搜索已取消，保留已匹配的文件。");
    else if (!m_model->rowCount()) m_hint->setText("没有匹配的文件，请调整搜索条件。");
}
