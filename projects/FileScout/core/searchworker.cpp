#include "searchworker.h"

#include <QDirIterator>
#include <QElapsedTimer>
#include <QRegularExpression>
#include <utility>

QStringList SearchQuery::parseExtensions(const QString &text)
{
    QStringList result;
    for (QString part : text.toLower().split(QRegularExpression("[,，;；、\\s]+"), Qt::SkipEmptyParts)) {
        if (part.startsWith("*.")) part.remove(0, 2);
        else if (part.startsWith('.')) part.remove(0, 1);
        if (!part.isEmpty()) result.append(part);
    }
    result.removeDuplicates();
    return result;
}

bool SearchQuery::accepts(const QFileInfo &file) const
{
    const QString name = file.fileName();
    if (!name.contains(keyword, Qt::CaseInsensitive)) return false;
    if (!extensions.isEmpty()) {
        bool found = false;
        for (const auto &ext : extensions) {
            if (name.endsWith('.' + ext, Qt::CaseInsensitive)) {
                found = true;
                break;
            }
        }
        if (!found) return false;
    }
    return file.size() >= minimum && (!maximum || file.size() <= maximum);
}

SearchWorker::SearchWorker(Dispatch dispatch) : m_dispatch(std::move(dispatch)) {}

void SearchWorker::reset()
{
    // 只在排队调用 runTask 前重置，避免覆盖用户刚刚发出的取消请求。
    m_scanned.storeRelaxed(0);
    m_cancel.storeRelease(0);
    m_paused.storeRelease(0);
}

void SearchWorker::setPaused(bool paused)
{
    QMutexLocker lock(&m_mutex);
    m_paused.storeRelease(paused);
    if (!paused) m_resume.wakeAll();
}

void SearchWorker::requestCancel()
{
    m_cancel.storeRelease(1);
    setPaused(false);   // 暂停中的线程也必须能响应取消和窗口关闭。
}

bool SearchWorker::canContinue()
{
    if (m_paused.loadAcquire()) {
        QMutexLocker lock(&m_mutex);
        while (m_paused.loadAcquire() && !m_cancel.loadAcquire()) {
            m_resume.wait(&m_mutex);
        }
    }
    return !m_cancel.loadAcquire();
}

void SearchWorker::scanTree(const QString &root, const SearchQuery &query, QStringList *firstLevel)
{
    // 每个子任务有自己的目录栈和批次。只有统计量与暂停、取消状态需要同步。
    QStringList pending{root};
    FileBatch batch;
    QElapsedTimer clock;
    clock.start();
    auto flush = [&] {
        if (!batch.isEmpty()) {
            emit resultsReady(batch);
            batch.clear();
        }
        clock.restart();
    };

    while (!pending.isEmpty() && canContinue()) {
        QDirIterator it(pending.takeLast(), QDir::AllEntries | QDir::Hidden |
                        QDir::NoDotAndDotDot | QDir::NoSymLinks);
        while (canContinue() && it.hasNext()) {
            const auto file = it.nextFileInfo();
            if (file.isDir() && !file.isJunction()) {
                if (firstLevel) firstLevel->append(file.filePath());
                else pending.append(file.filePath());
            } else if (file.isFile()) {
                m_scanned.ref();
                if (query.accepts(file)) {
                    batch.append({file.fileName(), file.absolutePath(), file.size(), file.lastModified()});
                }
            }
            // 批量通知 View，稀疏命中时也定期刷出结果。
            if (batch.size() >= 128 || (!batch.isEmpty() && clock.elapsed() >= 80)) flush();
        }
    }
    flush();
}

void SearchWorker::runTask(const SearchQuery &query)
{
    const QFileInfo root(query.root);
    if (query.root.isEmpty() || !root.isDir() || !root.isReadable()) {
        emit finished(false, tr("目录不存在或无法读取"));
        return;
    }

    // 根目录本身的文件只处理一次。把互不重叠的一级子目录分配给线程池。
    if (query.parallel && m_dispatch) {
        QStringList dirs;
        scanTree(root.absoluteFilePath(), query, &dirs);
        if (canContinue() && !dirs.isEmpty()) {
            m_dispatch(dirs, [&](const QString &dir) {
                if (canContinue()) scanTree(dir, query);
            });
        }
    } else {
        scanTree(root.absoluteFilePath(), query);
    }
    // 所有子任务均已返回，此时最后一批结果已经投递到主线程。
    emit finished(m_cancel.loadAcquire(), {});
}
