#include "weatherwindow.h"

#include "weathercontroller.h"
#include "weatherdelegate.h"
#include "weatherlistmodel.h"

#include <QAction>
#include <QAbstractItemView>
#include <QCloseEvent>
#include <QContextMenuEvent>
#include <QDateTime>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QModelIndex>
#include <QSettings>
#include <QSortFilterProxyModel>
#include <QTimer>
#include <QVBoxLayout>

WeatherWindow::WeatherWindow(QWidget *parent)
    : QMainWindow(parent),
      m_model(new WeatherListModel(this)),
      m_proxy(new QSortFilterProxyModel(this)),
      m_controller(new WeatherController(m_model, QUrl("https://api.open-meteo.com/v1/forecast"),
                                         QUrl("https://geocoding-api.open-meteo.com/v1/search"), this))
{
    setWindowTitle(tr("天气 · 城市看板"));
    setMinimumSize(710, 540);
    setObjectName("weatherWindow");

    auto *content = new QWidget(this);
    content->setObjectName("weatherContent");
    setCentralWidget(content);
    auto *root = new QVBoxLayout(content);
    root->setContentsMargins(31, 23, 31, 20);
    root->setSpacing(14);

    auto *heading = new QHBoxLayout;
    auto *titleColumn = new QVBoxLayout;
    titleColumn->setSpacing(3);
    auto *eyebrow = new QLabel(tr("天气 · CITY WEATHER"), content);
    eyebrow->setObjectName("eyebrow");
    auto *title = new QLabel(tr("城市看板"), content);
    title->setObjectName("pageTitle");
    titleColumn->addWidget(eyebrow);
    titleColumn->addWidget(title);
    heading->addLayout(titleColumn, 1);

    auto *refresh = new QPushButton(tr("↻  刷新"), content);
    refresh->setObjectName("refreshButton");
    refresh->setAccessibleName(tr("刷新所有城市天气"));
    heading->addWidget(refresh, 0, Qt::AlignBottom);
    root->addLayout(heading);

    m_summary = new QLabel(content);
    m_summary->setObjectName("summary");
    root->addWidget(m_summary);

    // 搜索框筛选已收藏城市，添加城市输入框异步请求城市地理编码。
    auto *searchRow = new QHBoxLayout;
    searchRow->setSpacing(9);
    m_cityInput = new QLineEdit(content);
    m_cityInput->setObjectName("cityInput");
    m_cityInput->setPlaceholderText(tr("搜索城市并添加，例如：杭州"));
    m_cityInput->setClearButtonEnabled(true);
    auto *addButton = new QPushButton(tr("添加城市"), content);
    addButton->setObjectName("primaryButton");
    addButton->setAccessibleName(tr("搜索并添加城市"));
    searchRow->addWidget(m_cityInput, 1);
    searchRow->addWidget(addButton);
    root->addLayout(searchRow);

    auto *listTools = new QHBoxLayout;
    auto *listTitle = new QLabel(tr("已关注的城市"), content);
    listTitle->setObjectName("sectionTitle");
    listTools->addWidget(listTitle);
    listTools->addStretch();
    m_filterInput = new QLineEdit(content);
    m_filterInput->setObjectName("filterInput");
    m_filterInput->setPlaceholderText(tr("筛选列表"));
    m_filterInput->setClearButtonEnabled(true);
    listTools->addWidget(m_filterInput);
    m_removeButton = new QPushButton(tr("移除"), content);
    m_removeButton->setObjectName("removeButton");
    m_removeButton->setEnabled(false);
    listTools->addWidget(m_removeButton);
    root->addLayout(listTools);

    // Proxy 只过滤，所有显示数据始终从源 Model 的 Role 读取。
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterRole(WeatherListModel::SearchTextRole);
    m_proxy->setDynamicSortFilter(true);
    m_listView = new QListView(content);
    m_listView->setObjectName("weatherList");
    m_listView->setModel(m_proxy);
    m_listView->setItemDelegate(new WeatherDelegate(m_listView));
    m_listView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_listView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_listView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_listView->setMouseTracking(true);
    m_listView->setUniformItemSizes(true);
    m_listView->setSpacing(0);
    m_listView->setContextMenuPolicy(Qt::CustomContextMenu);
    root->addWidget(m_listView, 1);

    auto *footer = new QHBoxLayout;
    auto *source = new QLabel(tr("实况与预报 · Open-Meteo"), content);
    source->setObjectName("footerSource");
    m_status = new QLabel(content);
    m_status->setObjectName("footerStatus");
    m_status->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    footer->addWidget(source);
    footer->addWidget(m_status, 1);
    root->addLayout(footer);

    // 主窗口是子对象的 parent，Qt 对象树负责控件、委托和定时器的生命周期。
    connect(refresh, &QPushButton::clicked, m_controller, &WeatherController::refreshAll);
    connect(addButton, &QPushButton::clicked, this, &WeatherWindow::searchAndAddCity);
    connect(m_cityInput, &QLineEdit::returnPressed, this, &WeatherWindow::searchAndAddCity);
    connect(m_filterInput, &QLineEdit::textChanged, m_proxy, &QSortFilterProxyModel::setFilterFixedString);
    connect(m_removeButton, &QPushButton::clicked, this, &WeatherWindow::removeSelectedCity);
    connect(m_listView->selectionModel(), &QItemSelectionModel::currentChanged,
            this, [this] { m_removeButton->setEnabled(m_listView->currentIndex().isValid()); });
    connect(m_listView, &QListView::doubleClicked, this, [this](const QModelIndex &proxyIndex) {
        const QModelIndex sourceIndex = m_proxy->mapToSource(proxyIndex);
        const WeatherCity city = m_model->cityAt(sourceIndex.row());
        setStatus(tr("正在更新 %1…").arg(city.name));
        m_controller->refreshCityByKey(city.key());
    });
    connect(m_listView, &QListView::customContextMenuRequested, this, [this](const QPoint &position) {
        const QModelIndex index = m_listView->indexAt(position);
        if (!index.isValid()) {
            return;
        }
        m_listView->setCurrentIndex(index);
        const QModelIndex sourceIndex = m_proxy->mapToSource(index);
        const WeatherCity city = m_model->cityAt(sourceIndex.row());
        QMenu menu(this);
        QAction *refreshAction = menu.addAction(tr("刷新城市天气"));
        QAction *removeAction = menu.addAction(tr("从看板移除"));
        QAction *action = menu.exec(m_listView->viewport()->mapToGlobal(position));
        if (action == refreshAction) {
            m_controller->refreshCityByKey(city.key());
            setStatus(tr("正在更新 %1…").arg(city.name));
        } else if (action == removeAction) {
            removeCity(index);
        }
    });
    connect(m_controller, &WeatherController::statusChanged, this, &WeatherWindow::setStatus);
    connect(m_controller, &WeatherController::searchResultsReady,
            this, [this](const QList<WeatherCity> &cities) {
        QStringList choices;
        for (const WeatherCity &city : cities) {
            choices.append(city.displayName());
        }

        bool accepted = false;
        const QString selected = QInputDialog::getItem(
            this, tr("选择城市"), tr("找到多个相近地点"), choices, 0, false, &accepted);
        if (!accepted) {
            setStatus(tr("已取消添加"));
            return;
        }

        for (const WeatherCity &city : cities) {
            if (city.displayName() == selected) {
                m_controller->addCity(city);
                m_cityInput->clear();
                break;
            }
        }
    });
    connect(m_model, &QAbstractItemModel::rowsInserted, this, [this] { updateSummary(); });
    connect(m_model, &QAbstractItemModel::rowsRemoved, this, [this] { updateSummary(); });
    connect(m_model, &QAbstractItemModel::dataChanged, this, [this] { updateSummary(); });

    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(15 * 60 * 1000);
    connect(m_refreshTimer, &QTimer::timeout, m_controller, &WeatherController::refreshAll);

    QSettings settings;
    restoreGeometry(settings.value("window/geometry").toByteArray());
    m_controller->loadFromCache();
    addDefaultsIfNeeded();
    updateSummary();
    setStatus(tr("城市列表已就绪"));
    m_controller->refreshAll();
    m_refreshTimer->start();
}

void WeatherWindow::addDefaultsIfNeeded()
{
    if (m_model->rowCount() != 0) {
        return;
    }

    // 首次打开先提供三座可编辑和移除的城市，网络数据随后异步填入。
    const WeatherCity defaults[]{
        {tr("北京"), tr("北京"), tr("中国"), 39.9042, 116.4074},
        {tr("上海"), tr("上海"), tr("中国"), 31.2304, 121.4737},
        {tr("广州"), tr("广东"), tr("中国"), 23.1291, 113.2644}
    };
    for (const WeatherCity &city : defaults) {
        m_model->addCity(city);
    }
    m_controller->saveToCache();
}

void WeatherWindow::searchAndAddCity()
{
    m_controller->searchCity(m_cityInput->text());
}

void WeatherWindow::removeSelectedCity()
{
    removeCity(m_listView->currentIndex());
}

void WeatherWindow::removeCity(const QModelIndex &index)
{
    if (!index.isValid()) {
        return;
    }
    const QModelIndex sourceIndex = m_proxy->mapToSource(index);
    const WeatherCity city = m_model->cityAt(sourceIndex.row());
    if (m_controller->removeCity(city.key())) {
        m_listView->setCurrentIndex({});
    }
}

void WeatherWindow::setStatus(const QString &message)
{
    m_status->setText(message);
}

void WeatherWindow::updateSummary()
{
    int available = 0;
    for (const WeatherCity &city : m_model->cities()) {
        if (city.hasObservation) {
            ++available;
        }
    }
    m_summary->setText(tr("%1 座城市  ·  %2 个实况  ·  天气每 15 分钟自动更新")
                           .arg(m_model->rowCount()).arg(available));
}

void WeatherWindow::closeEvent(QCloseEvent *event)
{
    QSettings settings;
    settings.setValue("window/geometry", saveGeometry());
    m_controller->saveToCache();
    QMainWindow::closeEvent(event);
}
