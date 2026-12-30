#include "stickerwindow.h"

#include <QApplication>
#include <QFile>
#include <QLockFile>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDir>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // QSettings 和 QStandardPaths::AppDataLocation 都依赖它们定位存储位置。
    // 必须在获取数据目录和创建 QSettings 之前设置。
    app.setOrganizationName("STY_Learn_Qt");
    app.setApplicationName("StickerShelf");
    app.setApplicationDisplayName("表情包收藏馆");

    // 使用 QStandardPaths 而不是硬编码盘符，保证跨平台可移植。
    const QDir folder(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    QLockFile lock(folder.filePath("library.lock"));
    lock.setStaleLockTime(0);
    if (!folder.mkpath(".") || !lock.tryLock()) {
        QMessageBox::warning(nullptr, "无法打开收藏馆", "请检查数据目录权限，或切回已打开的收藏馆。");
        return 1;
    }

    // 按 UTF-8 转 QString 后设置到应用。
    QFile qss(":/style.qss");
    if (qss.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));
    }

    StickerWindow window(folder);
    window.show();
    return app.exec();
}
