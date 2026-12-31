#pragma once

#include "batchworker.h"
#include <QWidget>

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTabWidget;
class PreviewGrid;

class MainWindow : public QWidget {
public:
    MainWindow();
    ~MainWindow() override;

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    void importPaths(const QStringList &paths);
    void startTask();
    void onProgress(const BatchProgress &p);
    void showPage();
    void setBusy(bool busy);
    void resetResults();

    BatchWorker *m_worker;
    QThread *m_thread;
    bool m_busy = false;
    QString m_importRoot;
    QStringList m_sources, m_previews, m_states;
    int m_page = 0;

    PreviewGrid *m_grid;
    QTabWidget *m_tabs;
    QPlainTextEdit *m_log, *m_errors;
    QLabel *m_pageLabel, *m_status, *m_summary;
    QPushButton *m_start, *m_cancel, *m_prev, *m_next, *m_clear, *m_open;
    QWidget *m_options, *m_import;
    QSpinBox *m_edge, *m_quality;
    QLineEdit *m_watermark, *m_output;
    QProgressBar *m_progress;
};
