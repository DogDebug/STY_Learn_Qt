#include "mainwindow.h"
#include "imagecodec.h"
#include "previewgrid.h"

#include <QDesktopServices>
#include <QDropEvent>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QTabWidget>
#include <QThread>
#include <QVBoxLayout>

namespace {
const QStringList patterns{"*.jpg", "*.jpeg", "*.png", "*.bmp"};

QLabel *label(const QString &text, const QString &style)
{
    auto *widget = new QLabel(text);
    widget->setObjectName(style);
    return widget;
}
}

MainWindow::MainWindow()
{
    setObjectName("root");
    setWindowTitle("PhotoBatch · 图片批处理");
    setMinimumSize(870, 645);
    resize(1020, 720);
    setAcceptDrops(true);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 22);
    root->setSpacing(15);
    auto *head = new QHBoxLayout;
    auto *title = new QVBoxLayout;
    title->setSpacing(1);
    title->addWidget(label("PHOTO BATCH    /    JPEG", "brand"));
    title->addWidget(label("图片批处理", "title"));
    head->addLayout(title);
    head->addStretch();
    m_import = new QWidget;
    auto *buttons = new QHBoxLayout(m_import);
    buttons->setContentsMargins(0, 0, 0, 0);
    m_clear = new QPushButton("清空列表");
    auto *folder = new QPushButton("添加文件夹");
    auto *files = new QPushButton("＋ 添加图片");
    buttons->addWidget(m_clear);
    buttons->addWidget(folder);
    buttons->addWidget(files);
    head->addWidget(m_import);
    root->addLayout(head);

    auto *body = new QHBoxLayout;
    body->setSpacing(18);
    auto *panel = new QWidget;
    panel->setObjectName("panel");
    panel->setFixedWidth(280);
    auto *left = new QVBoxLayout(panel);
    left->setContentsMargins(18, 18, 18, 18);
    left->setSpacing(12);
    m_options = new QWidget;
    auto *settings = new QVBoxLayout(m_options);
    settings->setContentsMargins(0, 0, 0, 0);
    settings->setSpacing(9);
    settings->addWidget(label("导出设置", "section"));
    settings->addSpacing(4);
    auto *sizes = new QHBoxLayout;
    m_edge = new QSpinBox;
    m_edge->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_edge->setRange(16, 30000);
    m_edge->setValue(1600);
    m_edge->setSuffix(" px");
    m_edge->setToolTip("等比缩小，不放大小图");
    m_quality = new QSpinBox;
    m_quality->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_quality->setRange(1, 100);
    m_quality->setValue(85);
    m_quality->setSuffix(" %");
    auto *edgeBox = new QVBoxLayout;
    auto *qualityBox = new QVBoxLayout;
    edgeBox->addWidget(new QLabel("最长边"));
    edgeBox->addWidget(m_edge);
    qualityBox->addWidget(new QLabel("JPEG 质量"));
    qualityBox->addWidget(m_quality);
    sizes->addLayout(edgeBox, 6);
    sizes->addLayout(qualityBox, 5);
    settings->addLayout(sizes);
    settings->addWidget(new QLabel("右下角水印"));
    m_watermark = new QLineEdit;
    m_watermark->setMaxLength(80);
    m_watermark->setPlaceholderText("留空则不添加水印");
    settings->addWidget(m_watermark);
    settings->addWidget(new QLabel("输出目录"));
    auto *dest = new QHBoxLayout;
    m_output = new QLineEdit;
    m_output->setPlaceholderText("默认放在原图旁的子目录");
    m_output->setReadOnly(true);
    auto *choose = new QPushButton("选择");
    dest->addWidget(m_output, 1);
    dest->addWidget(choose);
    settings->addLayout(dest);
    settings->addWidget(label("保留原图，跳过已存在的目标文件", "muted"));
    left->addWidget(m_options);
    left->addStretch();
    m_status = label("等待添加图片", "status");
    m_summary = label("", "muted");
    m_progress = new QProgressBar;
    m_progress->setTextVisible(false);
    left->addWidget(m_status);
    left->addWidget(m_progress);
    left->addWidget(m_summary);
    auto *actions = new QHBoxLayout;
    m_start = new QPushButton("开始处理");
    m_start->setObjectName("primary");
    m_cancel = new QPushButton("取消");
    actions->addWidget(m_start, 1);
    actions->addWidget(m_cancel);
    left->addLayout(actions);
    m_open = new QPushButton("打开输出目录");
    left->addWidget(m_open);
    body->addWidget(panel);

    m_tabs = new QTabWidget;
    m_grid = new PreviewGrid(this);
    m_tabs->addTab(m_grid, "九宫格预览");
    m_log = new QPlainTextEdit;
    m_errors = new QPlainTextEdit;
    m_log->setReadOnly(true);
    m_errors->setReadOnly(true);
    m_errors->setPlaceholderText("暂无失败记录");
    m_tabs->addTab(m_log, "处理日志");
    m_tabs->addTab(m_errors, "失败文件");
    auto *pager = new QWidget;
    pager->setObjectName("pager");
    auto *pages = new QHBoxLayout(pager);
    pages->setContentsMargins(0, 0, 4, 5);
    m_pageLabel = label("", "muted");
    m_prev = new QPushButton("‹");
    m_next = new QPushButton("›");
    m_prev->setObjectName("page");
    m_next->setObjectName("page");
    pages->addWidget(m_pageLabel);
    pages->addWidget(m_prev);
    pages->addWidget(m_next);
    m_tabs->setCornerWidget(pager);
    body->addWidget(m_tabs, 1);
    root->addLayout(body, 1);

    // 创建 Worker 与后台线程。改变 Worker 的线程亲和性，此后 runTask 在后台线程执行。
    qRegisterMetaType<BatchProgress>();
    m_worker = new BatchWorker(encodeJpeg);
    m_thread = new QThread(this);
    m_worker->moveToThread(m_thread);
    connect(m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(m_worker, &BatchWorker::progressChanged, this, &MainWindow::onProgress);
    connect(m_worker, &BatchWorker::finished, this, [this](bool canceled) {
        m_status->setText(tr("%1   %2 / %3").arg(canceled ? "已取消" : "处理结束")
                          .arg(m_progress->value()).arg(m_sources.size()));
        m_log->appendPlainText(m_status->text());
        setBusy(false);
    });
    connect(m_worker, &BatchWorker::scanned, this, [this](const QStringList &paths, bool canceled) {
        const int old = m_sources.size();
        if (!canceled) {
            QSet<QString> known(m_sources.begin(), m_sources.end());
            for (const auto &path : paths) {
                if (!known.contains(path)) m_sources.append(path);
            }
        }
        if (m_sources.size() > old) {
            if (m_output->text().isEmpty()) {
                m_output->setText(QDir(m_importRoot).filePath("PhotoBatch_Output"));
            }
            resetResults();
        } else {
            m_status->setText(canceled ? "已取消导入" : "没有新的可用图片");
        }
        setBusy(false);
    });
    m_thread->start();

    connect(m_output, &QLineEdit::textChanged, this, [this](const QString &path) {
        m_output->setToolTip(path);
        m_open->setEnabled(!path.isEmpty() && QDir(path).exists());
    });
    connect(choose, &QPushButton::clicked, this, [this] {
        const auto dir = QFileDialog::getExistingDirectory(this, "选择输出目录", m_output->text());
        if (!dir.isEmpty()) m_output->setText(dir);
    });
    connect(m_open, &QPushButton::clicked, this, [this] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(m_output->text()));
    });
    connect(files, &QPushButton::clicked, this, [this] {
        importPaths(QFileDialog::getOpenFileNames(this, "添加图片", {}, "图片 (" + patterns.join(' ') + ")"));
    });
    connect(folder, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getExistingDirectory(this, "选择图片文件夹");
        if (!path.isEmpty()) importPaths({path});
    });
    connect(m_start, &QPushButton::clicked, this, &MainWindow::startTask);
    connect(m_cancel, &QPushButton::clicked, this, [this] {
        // 仅原子写取消标志，不阻塞 UI。runTask 循环期间 Worker 的事件循环被占用。
        m_worker->requestCancel();
        m_cancel->setEnabled(false);
        m_status->setText("正在取消…");
    });
    connect(m_clear, &QPushButton::clicked, this, [this] {
        m_sources.clear();
        m_output->clear();
        resetResults();
        setBusy(false);
    });
    connect(m_prev, &QPushButton::clicked, this, [this] { --m_page; showPage(); });
    connect(m_next, &QPushButton::clicked, this, [this] { ++m_page; showPage(); });
    resetResults();
    setBusy(false);
}

MainWindow::~MainWindow()
{
    // 先请求取消，再请求线程事件循环退出并等待线程真正结束。
    m_worker->requestCancel();
    m_thread->quit();
    m_thread->wait();
    // Worker 已由 QThread::finished -> deleteLater 回收。
}

void MainWindow::setBusy(bool busy)
{
    m_busy = busy;
    m_options->setEnabled(!busy);
    m_import->setEnabled(!busy);
    m_clear->setEnabled(!m_sources.isEmpty());
    m_start->setEnabled(!busy && !m_sources.isEmpty());
    m_cancel->setEnabled(busy);
    m_open->setEnabled(!m_output->text().isEmpty() && QDir(m_output->text()).exists());
}

void MainWindow::resetResults()
{
    m_log->clear();
    m_errors->clear();
    m_tabs->setTabText(2, "失败文件");
    m_status->setText(m_sources.isEmpty() ? "等待添加图片" : tr("待处理   %1 张").arg(m_sources.size()));
    m_summary->setText("成功 0     跳过 0     失败 0");
    m_progress->setRange(0, qMax(1, int(m_sources.size())));
    m_progress->setValue(0);
    m_page = 0;
    m_previews = m_sources;
    m_states = QStringList(m_sources.size(), "待处理");
    m_tabs->setCurrentIndex(0);
    showPage();
}

void MainWindow::showPage()
{
    const int count = qMax(1, int(m_sources.size() + 8) / 9);
    m_pageLabel->setText(tr("%1 张    %2 / %3").arg(m_sources.size()).arg(m_page + 1).arg(count));
    m_prev->setEnabled(m_page > 0);
    m_next->setEnabled(m_page + 1 < count);
    m_grid->display(m_previews.mid(9 * m_page, 9), m_states.mid(9 * m_page, 9));
}

void MainWindow::importPaths(const QStringList &paths)
{
    if (m_busy || paths.isEmpty()) return;
    const QFileInfo first(paths.first());
    m_importRoot = first.isDir() ? first.absoluteFilePath() : first.absolutePath();
    setBusy(true);
    m_status->setText("正在扫描…");
    m_worker->resetCancel();
    QMetaObject::invokeMethod(m_worker, [worker = m_worker, paths, dir = m_output->text()] {
        worker->scan(paths, patterns, dir);
    }, Qt::QueuedConnection);
}

void MainWindow::startTask()
{
    if (m_busy || m_sources.isEmpty()) return;
    resetResults();
    setBusy(true);
    m_status->setText("正在处理…");
    const BatchOptions options{m_output->text(), m_edge->value(), m_quality->value(), m_watermark->text()};
    // 在排队调用 runTask 之前重置取消标志。按值捕获参数，后台不读取控件。
    m_worker->resetCancel();
    QMetaObject::invokeMethod(m_worker, [worker = m_worker, paths = m_sources, options] {
        worker->runTask(paths, options);
    }, Qt::QueuedConnection);
}

void MainWindow::onProgress(const BatchProgress &p)
{
    m_progress->setValue(p.current);
    m_status->setText(tr("处理中   %1 / %2").arg(p.current).arg(p.total));
    m_summary->setText(tr("成功 %1     跳过 %2     失败 %3").arg(p.saved)
                       .arg(p.current - p.saved - p.failed).arg(p.failed));
    const int index = p.current - 1;
    const bool failed = p.state == BatchProgress::Failed;
    const QString status = failed ? "失败" : p.state == BatchProgress::Saved ? "已保存" : "跳过";
    const QString log = tr("[%1] %2  →  %3").arg(status, p.source, failed ? p.message : p.output);
    m_log->appendPlainText(log);
    if (failed) {
        m_errors->appendPlainText(log);
        m_tabs->setTabText(2, tr("失败文件 (%1)").arg(p.failed));
    }
    m_states[index] = status;
    if (p.state == BatchProgress::Saved) m_previews[index] = p.output;
    if (index / 9 == m_page) m_grid->updateTile(index % 9, m_previews.at(index), status);
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (!m_busy && event->mimeData()->hasUrls()) event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    QStringList paths;
    for (const auto &url : event->mimeData()->urls()) {
        if (url.isLocalFile()) paths.append(url.toLocalFile());
    }
    if (!paths.isEmpty() && !m_busy) {
        event->acceptProposedAction();
        importPaths(paths);
    }
}
