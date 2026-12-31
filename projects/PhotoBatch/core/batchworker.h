#pragma once

#include <QAtomicInt>
#include <QIODevice>
#include <QObject>
#include <QStringList>
#include <functional>

struct BatchOptions {
    QString destination;
    int maxEdge = 1600;
    int quality = 85;
    QString watermark;
};

// 自定义任务进度结构：用于跨线程信号与槽传递。
// 这里只传路径、状态和计数，不把整张大图排进主线程事件队列。
struct BatchProgress {
    enum State { Saved, Skipped, Failed };
    int current = 0;
    int total = 0;
    int saved = 0;
    int failed = 0;
    State state = Saved;
    QString source;
    QString output;
    QString message;
};
Q_DECLARE_METATYPE(BatchProgress)

// 核心层 Worker：普通 QObject，可被 moveToThread 移入后台线程。
// 1. 不设置 GUI 父对象，避免线程亲和性冲突。
// 2. 只依赖 Qt::Core，不包含任何 QtWidgets 头文件。
// 3. 所有与界面相关的通知通过信号发出，由 ui 层连接并刷新控件。
class BatchWorker : public QObject {
    Q_OBJECT
public:
    // 编码函数在 Worker 线程执行。空字符串表示成功，非空时返回失败原因。
    using Encoder = std::function<QString(const QString &, QIODevice &, const BatchOptions &)>;
    explicit BatchWorker(Encoder encode);

    void requestCancel() { m_cancel.storeRelease(1); }
    void resetCancel() { m_cancel.storeRelease(0); }
    void scan(const QStringList &paths, const QStringList &patterns, const QString &destination);
    void runTask(const QStringList &paths, const BatchOptions &options);

signals:
    void scanned(const QStringList &paths, bool canceled);
    void progressChanged(const BatchProgress &progress);
    void finished(bool canceled);

private:
    Encoder m_encode;
    QAtomicInt m_cancel{0}, m_saved{0}, m_failed{0};
};
