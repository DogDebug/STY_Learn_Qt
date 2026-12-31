#include "searchworker.h"

#include <QCoreApplication>
#include <QDir>
#include <QTemporaryDir>
#include <QThread>
#include <future>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    if (!dir.isValid() || !QDir(dir.path()).mkpath("a/b")) return 1;
    for (const auto &path : {"notes.txt", "a/Notes.CPP", "a/b/notes.cpp", "a/b/other.cpp"}) {
        QFile f(dir.filePath(path));
        if (!f.open(QIODevice::WriteOnly) || f.write("1234") != 4) return 2;
    }

    SearchWorker worker;
    SearchQuery q{dir.path(), "NOTES", SearchQuery::parseExtensions("*.cpp，.H"), 4, 4};
    int hits = 0;
    bool canceled = false;
    QObject::connect(&worker, &SearchWorker::resultsReady, [&](const FileBatch &rows) { hits += rows.size(); });
    QObject::connect(&worker, &SearchWorker::finished, [&](bool value, const QString &) { canceled = value; });
    worker.runTask(q);
    if (worker.scanned() != 4 || hits != 2 || canceled) return 3;
    worker.reset();
    q.maximum = 3;
    q.minimum = 0;
    worker.runTask(q);
    if (worker.scanned() != 4 || hits != 2) return 4;
    worker.reset();
    worker.setPaused(true);
    auto future = std::async(std::launch::async, [&] { worker.runTask(q); });
    QThread::msleep(30);
    const auto progress = worker.scanned();
    worker.requestCancel();
    future.get();
    if (progress != 0 || !canceled) return 5;
    worker.reset();
    q.maximum = 0;
    worker.runTask(q);
    return hits == 4 && !canceled ? 0 : 6;
}
