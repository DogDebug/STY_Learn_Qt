#include "weatherwindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv); // 应用对象负责事件循环和全局字体。
    app.setOrganizationName("STY_Learn_Qt");
    app.setApplicationName("WeatherBoard");
    app.setApplicationDisplayName(QObject::tr("天气 · 城市看板"));
    app.setFont(QFont("Microsoft YaHei UI", 10));

    WeatherWindow window;
    window.setStyleSheet(QStringLiteral(R"(
        QMainWindow, QWidget#weatherContent {
            background: #f3f6f1;
            color: #203830;
        }
        QWidget#weatherContent { font-size: 14px; }
        QLabel#eyebrow {
            color: #75877a;
            font-size: 11px;
            font-weight: 600;
            letter-spacing: 1px;
        }
        QLabel#pageTitle { color: #263d32; font-size: 35px; font-weight: 700; }
        QLabel#summary, QLabel#footerSource { color: #78867a; }
        QLabel#summary { font-size: 13px; }
        QLabel#sectionTitle { color: #304b3c; font-size: 16px; font-weight: 600; }
        QLabel#footerStatus { color: #718278; font-size: 12px; }
        QPushButton, QLineEdit {
            background: #ffffff;
            color: #253c31;
            border: 1px solid #dce4db;
            border-radius: 9px;
            padding: 8px 12px;
            min-height: 23px;
        }
        QLineEdit#filterInput { min-width: 128px; }
        QLineEdit:focus, QPushButton:focus { border-color: #719b7d; }
        QPushButton:hover { background: #edf5ee; }
        QPushButton#primaryButton, QPushButton#refreshButton {
            background: #376b50;
            color: #ffffff;
            border: 1px solid #376b50;
            font-weight: 600;
        }
        QPushButton#primaryButton:hover, QPushButton#refreshButton:hover {
            background: #2c593f;
        }
        QPushButton#removeButton:disabled { color: #9da69e; }
        QListView#weatherList {
            background: transparent;
            border: none;
            outline: none;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 3px 0;
        }
        QScrollBar::handle:vertical {
            background: #cad5cb;
            border-radius: 4px;
            min-height: 24px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QMenu {
            background: #ffffff;
            border: 1px solid #dce4db;
            border-radius: 8px;
            padding: 5px;
        }
        QMenu::item { padding: 7px 22px 7px 13px; border-radius: 5px; }
        QMenu::item:selected { background: #edf5ee; color: #294c38; }
        QInputDialog, QMessageBox {
            background: #f3f6f1;
            color: #203830;
        }
    )"));

    window.show();
    return app.exec();
}
