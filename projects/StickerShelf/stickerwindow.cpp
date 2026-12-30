#include "stickerwindow.h"
#include "stickerdelegate.h"
#include "stickermodel.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDirIterator>
#include <QFileDialog>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QImageReader>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QMovie>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QScreen>
#include <QScrollBar>
#include <QSpinBox>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QtConcurrentRun>

namespace {
QStringList imagePatterns()
{
    // 不同 Qt Kit 安装的图片插件可能不同，文件对话框与目录扫描共用同一份列表。
    const auto formats = QImageReader::supportedImageFormats();
    QStringList patterns;
    for (const QByteArray &format : {"png", "jpg", "jpeg", "gif", "bmp", "webp"}) {
        if (formats.contains(format)) {
            patterns.append("*." + QString::fromLatin1(format));
        }
    }
    return patterns;
}

QList<Sticker> scanImages(const QStringList &paths)
{
    QList<Sticker> found;
    const auto addFile = [&found](const QFileInfo &file) {
        if (file.isFile() && file.isReadable() && QImageReader(file.filePath()).canRead()) {
            found.append(Sticker{file.canonicalFilePath(), file.completeBaseName(), {}});
        }
    };
    for (const auto &path : paths) {
        const QFileInfo info(path);
        if (info.isDir()) {
            QDirIterator files(path, imagePatterns(), QDir::Files, QDirIterator::Subdirectories);
            while (files.hasNext()) {
                addFile(files.nextFileInfo());
            }
        } else {
            addFile(info);
        }
    }
    return found;
}

// 图标模式从左到右排列，窗口变宽时自动增加列数。
class StickerView : public QListView {
public:
    using QListView::QListView;
protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QListView::resizeEvent(event);
        // 预留滚动条位置，避免最后一列在出现滚动条后被挤到下一行。
        const int available = width() - 2 * frameWidth() - verticalScrollBar()->sizeHint().width() - 2;
        const int columns = qMax(1, available / 208);
        const QSize cell(available / columns, 248);
        if (gridSize() != cell) {
            setGridSize(cell);
        }
    }
};
}

StickerWindow::StickerWindow(const QDir &folder)
    : m_folder(folder), m_model(new StickerModel(folder.filePath("library.json"), this)),
      m_proxy(new StickerFilter(this)), m_view(new StickerView(this)),
      m_network(new QNetworkAccessManager(this))
{
    setWindowTitle("表情包收藏馆");
    setWindowIcon(QIcon(":/samples/1f63b.png"));
    setAcceptDrops(true);
    setMinimumSize(730, 475);
    resize(952, 698);
    restoreGeometry(m_settings.value("window/geometry").toByteArray());

    // window 是栈对象，子控件由对象树自动管理。
    auto *content = new QWidget(this);
    setCentralWidget(content);
    auto *root = new QVBoxLayout(content);
    root->setContentsMargins(22, 22, 22, 4);
    root->setSpacing(12);

    auto *header = new QHBoxLayout;
    header->setContentsMargins(6, 0, 6, 0);
    header->setSpacing(10);
    auto *title = new QLabel("表情包收藏馆", content);
    title->setObjectName("title");
    header->addWidget(title);
    m_count = new QLabel(content);
    m_count->setObjectName("count");
    header->addWidget(m_count);
    header->addStretch();

    m_random = new QPushButton("随机表情", content);
    m_random->setToolTip("从 Twemoji 在线获取一张随机表情");
    auto *files = new QPushButton("添加图片", content);
    files->setObjectName("primary");
    auto *directory = new QPushButton("添加目录", content);
    auto *manifest = new QPushButton("清单", content);
    auto *menu = new QMenu(manifest);
    menu->addAction("导入 JSON", this, [this] { chooseJson(false); });
    menu->addAction("导出 JSON", this, [this] { chooseJson(true); });
    manifest->setMenu(menu);
    header->addWidget(m_random);
    header->addWidget(manifest);
    header->addWidget(directory);
    header->addWidget(files);
    root->addLayout(header);

    auto *toolbar = new QHBoxLayout;
    toolbar->setContentsMargins(6, 0, 6, 0);
    toolbar->setSpacing(10);
    m_search = new QLineEdit(content);
    m_search->setPlaceholderText("搜索表情名称或标签");
    m_search->setClearButtonEnabled(true);
    m_rating = new QComboBox(content);
    m_rating->setAccessibleName("最低星级");
    m_rating->addItems({"全部评分", "1 星及以上", "2 星及以上", "3 星及以上", "4 星及以上", "仅 5 星"});
    auto *edit = new QPushButton("编辑", content);
    auto *remove = new QPushButton("移除", content);
    toolbar->addWidget(m_search, 1);
    toolbar->addWidget(m_rating);
    toolbar->addWidget(edit);
    toolbar->addWidget(remove);
    root->addLayout(toolbar);

    // 视图只绑定代理模型。改变过滤条件不会修改源模型中的收藏记录。
    m_proxy->setSourceModel(m_model);
    m_view->setModel(m_proxy);
    m_view->setItemDelegate(new StickerDelegate(m_view));
    m_view->setViewMode(QListView::IconMode);
    m_view->setMovement(QListView::Static);
    m_view->setResizeMode(QListView::Adjust);
    m_view->setUniformItemSizes(true);
    m_view->setMouseTracking(true);
    m_view->setAcceptDrops(false);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    root->addWidget(m_view, 1);
    m_empty = new QLabel(content);
    m_empty->setAlignment(Qt::AlignCenter);
    root->addWidget(m_empty, 1);

    auto *hint = new QLabel("拖入图片或文件夹  ·  双击预览  ·  点击星星评分，再点取消", this);
    hint->setContentsMargins(24, 0, 0, 0);
    statusBar()->addWidget(hint, 1);
    auto *credit = new QLabel("Twemoji  ·  CC BY 4.0", this);
    credit->setContentsMargins(0, 0, 24, 0);
    credit->setToolTip("Twitter, Inc. and other contributors · https://github.com/twitter/twemoji");
    statusBar()->addPermanentWidget(credit);
    statusBar()->setSizeGripEnabled(false);

    const auto filter = [this] {
        m_proxy->setCriteria(m_search->text(), m_rating->currentIndex());
        updateCounts();
    };
    connect(m_search, &QLineEdit::textChanged, this, filter);
    connect(m_rating, &QComboBox::currentIndexChanged, this, filter);
    connect(m_model, &StickerModel::errorOccurred, this, [this](const QString &reason) {
        QMessageBox::warning(this, "收藏馆", reason);
    });
    connect(m_model, &QAbstractItemModel::dataChanged, this, &StickerWindow::updateCounts);
    connect(m_view, &QListView::doubleClicked, this, &StickerWindow::preview);
    const auto updateButtons = [this, edit, remove] {
        const bool selected = m_view->selectionModel()->hasSelection();
        edit->setEnabled(selected);
        remove->setEnabled(selected);
    };
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged, this, updateButtons);
    updateButtons();
    connect(edit, &QPushButton::clicked, this, &StickerWindow::editSelected);
    connect(remove, &QPushButton::clicked, this, &StickerWindow::removeSelected);
    connect(m_random, &QPushButton::clicked, this, &StickerWindow::downloadSticker);
    connect(files, &QPushButton::clicked, this, [this] {
        importPaths(QFileDialog::getOpenFileNames(this, "添加图片", m_settings.value("lastDir").toString(),
                                                   "图片 (" + imagePatterns().join(' ') + ")"));
    });
    connect(directory, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getExistingDirectory(this, "添加目录", m_settings.value("lastDir").toString());
        if (!path.isEmpty()) {
            importPaths({path});
        }
    });
    m_model->openLibrary();
    updateCounts();
}

void StickerWindow::updateCounts()
{
    const int total = m_model->rowCount();
    const int visible = m_proxy->rowCount();
    m_count->setText(visible == total ? tr("%1 张").arg(total) : tr("%1 / %2 张").arg(visible).arg(total));
    m_empty->setText(total == 0 ? tr("拖入图片或文件夹，开始收藏") : tr("没有符合筛选条件的表情"));
    m_empty->setVisible(visible == 0);
    m_view->setVisible(visible > 0);
}

void StickerWindow::showImported(int count)
{
    if (count < 0) {
        return;
    }
    if (count > 0) {
        m_search->clear();
        m_rating->setCurrentIndex(0);
        updateCounts();
        m_view->scrollToBottom();
    }
    statusBar()->showMessage(count ? tr("新增 %1 张表情").arg(count) : tr("没有新图片，已跳过重复或无效文件"), 4000);
}

void StickerWindow::importPaths(const QStringList &paths)
{
    if (paths.isEmpty()) {
        return;
    }
    const QFileInfo first(paths.first());
    m_settings.setValue("lastDir", first.isDir() ? first.absoluteFilePath() : first.absolutePath());
    statusBar()->showMessage("正在扫描图片…");
    auto *watcher = new QFutureWatcher<QList<Sticker>>(this);
    connect(watcher, &QFutureWatcher<QList<Sticker>>::finished, this, [this, watcher] {
        // 工作线程只读取文件，回到 GUI 线程再修改 Model。
        const auto images = watcher->result();
        watcher->deleteLater();
        showImported(m_model->append(images));
    });
    watcher->setFuture(QtConcurrent::run(scanImages, paths));
}

void StickerWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void StickerWindow::dropEvent(QDropEvent *event)
{
    QStringList paths;
    for (const auto &url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            paths.append(url.toLocalFile());
        }
    }
    if (!paths.isEmpty()) {
        event->acceptProposedAction();
        importPaths(paths);
    }
}

void StickerWindow::chooseJson(bool exporting)
{
    const QString path = exporting
        ? QFileDialog::getSaveFileName(this, "导出收藏清单", "stickers.json", "JSON (*.json)")
        : QFileDialog::getOpenFileName(this, "导入收藏清单", {}, "JSON (*.json)");
    if (path.isEmpty()) {
        return;
    }
    if (!exporting) {
        showImported(m_model->importJson(path));
    } else if (m_model->exportJson(path)) {
        statusBar()->showMessage("已导出清单，图片由原路径引用", 4000);
    }
}

void StickerWindow::editSelected()
{
    // View 绑定的是 Proxy，选中的索引是代理索引。
    const auto index = m_proxy->mapToSource(m_view->currentIndex());
    if (!index.isValid()) {
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle("编辑表情");
    dialog.setMinimumWidth(380);
    auto *form = new QFormLayout(&dialog);
    auto *name = new QLineEdit(index.data().toString(), &dialog);
    auto *tags = new QLineEdit(index.data(StickerModel::TagsRole).toStringList().join("，"), &dialog);
    tags->setPlaceholderText("用逗号或空格分隔");
    auto *rating = new QSpinBox(&dialog);
    rating->setRange(0, 5);
    rating->setSuffix(" 星");
    rating->setValue(index.data(StickerModel::RatingRole).toInt());
    form->addRow("名称", name);
    form->addRow("标签", tags);
    form->addRow("评分", rating);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    auto *save = buttons->button(QDialogButtonBox::Save);
    save->setText("保存");
    buttons->button(QDialogButtonBox::Cancel)->setText("取消");
    connect(name, &QLineEdit::textChanged, save, [save](const QString &text) {
        save->setEnabled(!text.trimmed().isEmpty());
    });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    form->addRow(buttons);
    if (dialog.exec() == QDialog::Accepted) {
        m_model->edit(index.row(), name->text(), StickerModel::parseTags(tags->text()), rating->value());
    }
}

void StickerWindow::removeSelected()
{
    // 删除 Model 数据前必须 mapToSource 得到源模型行号。
    const auto index = m_proxy->mapToSource(m_view->currentIndex());
    if (!index.isValid()) {
        return;
    }
    QMessageBox confirm(QMessageBox::Question, "移除收藏",
                        tr("从收藏馆移除“%1”？原图会保留。").arg(index.data().toString()),
                        QMessageBox::Yes | QMessageBox::Cancel, this);
    confirm.setTextFormat(Qt::PlainText);
    confirm.button(QMessageBox::Yes)->setText("移除");
    confirm.button(QMessageBox::Cancel)->setText("取消");
    confirm.setDefaultButton(QMessageBox::Cancel);
    if (confirm.exec() == QMessageBox::Yes && m_model->removeRow(index.row())) {
        updateCounts();
    }
}

void StickerWindow::preview(const QModelIndex &index)
{
    const QString path = index.data(StickerModel::PathRole).toString();
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull()) {
        QMessageBox::warning(this, "无法预览", "请检查原图路径或图片格式。\n" + path);
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle(index.data().toString());
    auto *layout = new QVBoxLayout(&dialog);
    auto *picture = new QLabel(&dialog);
    picture->setAlignment(Qt::AlignCenter);
    const QSize bounds = screen()->availableGeometry().size() * 0.7;
    const QSize target = image.size().scaled(bounds.boundedTo(QSize(960, 720)), Qt::KeepAspectRatio);
    if (reader.supportsAnimation()) {
        auto *movie = new QMovie(path, {}, &dialog);
        movie->setScaledSize(target);
        picture->setMovie(movie);
        movie->start();
    } else {
        picture->setPixmap(QPixmap::fromImage(image).scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    layout->addWidget(picture);
    auto *info = new QLabel(&dialog);
    info->setTextFormat(Qt::PlainText);
    info->setText(tr("收藏于 %1    ·    %2 × %3").arg(
        index.data(StickerModel::AddedRole).toDateTime().toLocalTime().toString("yyyy-MM-dd HH:mm"))
        .arg(image.width()).arg(image.height()));
    layout->addWidget(info);
    dialog.exec();
}

void StickerWindow::downloadSticker()
{
    // 在 Twemoji 的笑脸区间中随机选一张尚未收藏的图片。
    QStringList choices;
    for (int code = 0x1f600; code <= 0x1f637; ++code) {
        const QString name = QString::number(code, 16) + ".png";
        if (!m_model->contains(":/samples/" + name) && !m_model->contains(m_folder.filePath(name))) {
            choices.append(name);
        }
    }
    if (choices.isEmpty()) {
        statusBar()->showMessage("这组随机表情已全部收藏", 3500);
        return;
    }
    const QString name = choices.at(QRandomGenerator::global()->bounded(int(choices.size())));
    const QUrl url("https://raw.githubusercontent.com/twitter/twemoji/v14.0.2/assets/72x72/" + name);
    QNetworkRequest request(url);
    request.setTransferTimeout(10000);
    // 发起请求：立即返回 QNetworkReply*，此时数据尚未到达。
    QNetworkReply *reply = m_network->get(request);
    m_random->setEnabled(false);
    m_random->setText("获取中…");
    connect(reply, &QNetworkReply::finished, this, [this, reply, name] {
        m_random->setEnabled(true);
        m_random->setText("随机表情");
        // 读取数据后 deleteLater 回收 Reply。
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            statusBar()->showMessage("在线获取失败，" + reply->errorString(), 6000);
            return;
        }
        const QByteArray bytes = reply->readAll();
        if (QImage::fromData(bytes, "PNG").isNull()) {
            statusBar()->showMessage("服务器返回的图片无效", 5000);
            return;
        }
        const QString path = m_folder.filePath(name);
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
            statusBar()->showMessage("图片保存失败，" + file.errorString(), 5000);
            return;
        }
        showImported(m_model->append({Sticker{path, "表情 " + name.section('.', 0, 0), {"随机", "笑脸"}}}));
    });
}

void StickerWindow::closeEvent(QCloseEvent *event)
{
    // QSettings 保存与读取用户偏好/窗口状态。
    m_settings.setValue("window/geometry", saveGeometry());
    QMainWindow::closeEvent(event);
}
