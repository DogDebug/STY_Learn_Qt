#pragma once

#include <QLabel>
#include <QMainWindow>
#include <QModelIndex>
#include <QPushButton>

class QLineEdit;
class QListView;
class QSortFilterProxyModel;
class QTimer;
class WeatherController;
class WeatherListModel;

// 窗口负责控件布局、用户交互和对象间信号槽连接。
class WeatherWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit WeatherWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void addDefaultsIfNeeded();
    void searchAndAddCity();
    void refreshSelectedCity();
    void removeSelectedCity();
    void removeCity(const QModelIndex &index);
    void setStatus(const QString &message);
    void updateSummary();

    WeatherListModel *m_model = nullptr;
    QSortFilterProxyModel *m_proxy = nullptr;
    WeatherController *m_controller = nullptr;
    QListView *m_listView = nullptr;
    QLineEdit *m_cityInput = nullptr;
    QLineEdit *m_filterInput = nullptr;
    QPushButton *m_removeButton = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_summary = nullptr;
    QTimer *m_refreshTimer = nullptr;
};
