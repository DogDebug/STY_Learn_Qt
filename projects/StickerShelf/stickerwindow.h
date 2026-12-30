#pragma once

#include <QDir>
#include <QMainWindow>
#include <QSettings>

class QComboBox;
class QLabel;
class QLineEdit;
class QListView;
class QNetworkAccessManager;
class QPushButton;
class StickerFilter;
class StickerModel;

class StickerWindow : public QMainWindow {
public:
    explicit StickerWindow(const QDir &folder);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    void importPaths(const QStringList &paths);
    void chooseJson(bool exporting);
    void downloadSticker();
    void preview(const QModelIndex &index);
    void editSelected();
    void removeSelected();
    void showImported(int count);
    void updateCounts();

    QDir m_folder;
    QSettings m_settings;
    StickerModel *m_model;
    StickerFilter *m_proxy;
    QListView *m_view;
    QLineEdit *m_search;
    QComboBox *m_rating;
    QLabel *m_count;
    QLabel *m_empty;
    QPushButton *m_random;
    QNetworkAccessManager *m_network;
};
