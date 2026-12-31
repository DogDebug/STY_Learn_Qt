#include "batchworker.h"

#include <QDirIterator>
#include <QSet>
#include <QTemporaryFile>
#include <utility>

BatchWorker::BatchWorker(Encoder encode) : m_encode(std::move(encode)) {}

void BatchWorker::scan(const QStringList &paths, const QStringList &patterns, const QString &destination)
{
    QStringList files;
    QSet<QString> visited;
    QStringList pending = paths;
    // 逐层枚举，不跟随目录链接，避免循环和把上次的输出再次导入。
    while (!pending.isEmpty() && !m_cancel.loadAcquire()) {
        const QFileInfo info(pending.takeLast());
        const QString path = info.canonicalFilePath();
        if (path.isEmpty() || visited.contains(path)) {
            continue;
        }
        visited.insert(path);
        if (info.isDir()) {
            QDirIterator entries(path, patterns, QDir::Files | QDir::AllDirs |
                                 QDir::NoDotAndDotDot | QDir::NoSymLinks);
            while (entries.hasNext() && !m_cancel.loadAcquire()) {
                const auto entry = entries.nextFileInfo();
                if (entry.isDir() && (entry.fileName() == "PhotoBatch_Output"
                    || (!destination.isEmpty() && entry == QFileInfo(destination)) || entry.isJunction())) {
                    continue;
                }
                pending.append(entry.filePath());
            }
        } else if (info.isFile() && QDir::match(patterns, info.fileName())) {
            files.append(path);
        }
    }
    files.sort(Qt::CaseInsensitive);
    emit scanned(files, m_cancel.loadAcquire() != 0);
}

void BatchWorker::runTask(const QStringList &paths, const BatchOptions &options)
{
    // 注意：这里不清空 m_cancel。取消标志由调用方在开始任务前重置，
    // 避免“刚点开始、尚未进入 runTask 就点取消”时取消被吞掉。
    m_saved.storeRelaxed(0);
    m_failed.storeRelaxed(0);
    const QDir destination(options.destination);
    const bool ready = !options.destination.isEmpty() && destination.mkpath(".");

    BatchProgress p;
    p.total = paths.size();
    for (const QString &source : paths) {
        // 合作式取消：每步开始前检查原子标志，最多等当前一个步骤。
        if (m_cancel.loadAcquire()) {
            break;
        }
        p.source = source;
        p.output = destination.filePath(QFileInfo(source).completeBaseName() + "_processed.jpg");
        if (!ready) {
            p.state = BatchProgress::Failed;
            p.message = tr("无法创建输出目录");
        } else if (QFileInfo::exists(p.output)) {
            p.state = BatchProgress::Skipped;
            p.message = tr("目标已存在");
        } else {
            // 在同一目录先写临时文件。rename 不覆盖已有目标，失败或取消时自动清理。
            QTemporaryFile temp(destination.filePath(".photobatch-XXXXXX"));
            p.message = temp.open() ? m_encode(source, temp, options) : temp.errorString();
            if (m_cancel.loadAcquire()) {
                break;
            }
            if (p.message.isEmpty() && (!temp.flush() || !temp.rename(p.output))) {
                p.message = temp.errorString();
            }
            if (p.message.isEmpty()) {
                temp.setAutoRemove(false);
                p.state = BatchProgress::Saved;
                p.message = tr("已保存");
                m_saved.ref();
            } else {
                p.state = BatchProgress::Failed;
            }
        }
        if (p.state == BatchProgress::Failed) {
            m_failed.ref();
        }
        ++p.current;
        p.saved = m_saved.loadRelaxed();
        p.failed = m_failed.loadRelaxed();
        emit progressChanged(p);
    }
    // 由后台根据实际完成量报告结果，避免最后一张刚保存就被误判为取消。
    emit finished(p.current < p.total);
}
