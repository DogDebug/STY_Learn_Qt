// 核心层独立自测程序：不包含任何 QtWidgets 头文件。
#include "batchworker.h"

#include <QCoreApplication>
#include <QDir>
#include <QTemporaryDir>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    BatchOptions options;
    options.destination = dir.filePath("PhotoBatch_Output");
    if (!QDir(dir.path()).mkpath("nested")) return 2;
    for (const auto &name : {"a.png", "nested/bad.png", "b.txt"}) {
        QFile f(dir.filePath(name));
        if (!f.open(QIODevice::WriteOnly) || f.write("source") != 6) return 2;
    }
    // 注入一个只用 Core 的编码器，验证失败清理和已有文件保护。
    BatchWorker worker([](const QString &path, QIODevice &out, const BatchOptions &) {
        out.write("encoded");
        return path.endsWith("bad.png") ? QString("bad") : QString();
    });
    QStringList files;
    QObject::connect(&worker, &BatchWorker::scanned, [&](const QStringList &list, bool) { files = list; });
    worker.scan({dir.path(), dir.filePath("a.png")}, {"*.png"}, options.destination);
    if (files.size() != 2) return 3;
    BatchProgress last;
    bool canceled = false;
    QObject::connect(&worker, &BatchWorker::progressChanged, [&](const BatchProgress &p) { last = p; });
    QObject::connect(&worker, &BatchWorker::finished, [&](bool value) { canceled = value; });
    worker.runTask(files, options);
    if (last.saved != 1 || last.failed != 1 || canceled) return 4;
    QFile result(QDir(options.destination).filePath("a_processed.jpg"));
    if (!result.open(QIODevice::ReadOnly) || result.readAll() != "encoded") return 5;
    if (QDir(options.destination).entryList(QDir::Files | QDir::Hidden).size() != 1) return 6;
    worker.runTask(files.mid(0, 1), options);
    if (last.state != BatchProgress::Skipped) return 7;
    worker.requestCancel();
    worker.runTask(files, options);
    if (!canceled) return 8;
    // 在编码过程中取消，不能留下半张图片或临时文件。
    BatchWorker interrupted([&](const QString &, QIODevice &out, const BatchOptions &) {
        out.write("partial");
        interrupted.requestCancel();
        return QString();
    });
    canceled = false;
    QObject::connect(&interrupted, &BatchWorker::finished, [&](bool value) { canceled = value; });
    interrupted.runTask(files.mid(1), options);
    if (!canceled || QDir(options.destination).entryList(QDir::Files | QDir::Hidden).size() != 1) return 9;
    return 0;
}
