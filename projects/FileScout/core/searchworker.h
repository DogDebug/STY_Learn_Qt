#pragma once

#include <QAtomicInteger>
#include <QDateTime>
#include <QFileInfo>
#include <QMutex>
#include <QObject>
#include <QWaitCondition>
#include <functional>

struct SearchQuery {
    QString root;
    QString keyword;
    QStringList extensions;
    qint64 minimum = 0;
    qint64 maximum = 0;   // 0 表示不设上限
    bool parallel = true;

    static QStringList parseExtensions(const QString &text);
    bool accepts(const QFileInfo &file) const;
};

struct FileEntry {
    QString name;
    QString folder;
    qint64 bytes;
    QDateTime modified;
};
using FileBatch = QList<FileEntry>;
// 编译期声明：让 QVariant、信号与槽队列连接认识这个类型。
Q_DECLARE_METATYPE(FileBatch)

// 核心层 Worker：普通 QObject，可被 moveToThread 移入后台线程。
// 不设置 GUI 父对象，所有与界面相关的通知通过信号发出。
class SearchWorker : public QObject {
    Q_OBJECT
public:
    // 调度函数须等待所有子任务完成再返回。未传入调度器时逐个目录扫描。
    using Scan = std::function<void(const QString &)>;
    using Dispatch = std::function<void(const QStringList &, const Scan &)>;
    explicit SearchWorker(Dispatch dispatch = {});

    void reset();
    void setPaused(bool paused);
    void requestCancel();
    void runTask(const SearchQuery &query);
    qint64 scanned() const { return m_scanned.loadRelaxed(); }

signals:
    void resultsReady(const FileBatch &batch);
    void finished(bool canceled, const QString &error);

private:
    bool canContinue();
    void scanTree(const QString &root, const SearchQuery &query, QStringList *firstLevel = nullptr);

    Dispatch m_dispatch;
    QAtomicInteger<qint64> m_scanned{0};
    QAtomicInt m_cancel{0}, m_paused{0};
    QMutex m_mutex;
    QWaitCondition m_resume;
};
