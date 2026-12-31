#pragma once

#include <QElapsedTimer>
#include <QWidget>

class ResultModel;
class SearchWorker;
class QCheckBox;
class QLineEdit;
class QDoubleSpinBox;
class QPushButton;
class QTableView;
class QLabel;
class QTimer;

class MainWindow : public QWidget {
public:
    MainWindow();
    ~MainWindow() override;

private:
    void startTask();
    void togglePause();
    void setRunning(bool running);
    void updateStats();
    void onFinished(bool canceled, const QString &error);

    SearchWorker *m_worker;
    QThread *m_thread;
    ResultModel *m_model;
    QTimer *m_timer;
    QElapsedTimer m_clock;
    qint64 m_elapsed = 0;
    bool m_running = false, m_paused = false;

    QLineEdit *m_root, *m_keyword, *m_extensions;
    QDoubleSpinBox *m_minimum, *m_maximum;
    QCheckBox *m_parallel;
    QPushButton *m_pick, *m_start, *m_pause, *m_cancel;
    QLabel *m_state, *m_count, *m_hits, *m_speed, *m_time, *m_hint;
    QTableView *m_table;
};
