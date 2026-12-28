#pragma once

#include "weatherdata.h"

#include <QObject>
#include <QNetworkAccessManager>
#include <QSet>
#include <QUrl>

class QNetworkReply;
class WeatherListModel;

// 控制器通过异步 Reply 更新 Model，任何界面交互都不会等待网络请求。
class WeatherController : public QObject {
    Q_OBJECT

public:
    explicit WeatherController(WeatherListModel *model,
                               QUrl forecastEndpoint = QUrl("https://api.open-meteo.com/v1/forecast"),
                               QUrl geocodingEndpoint = QUrl("https://geocoding-api.open-meteo.com/v1/search"),
                               QObject *parent = nullptr,
                               QString cacheFilePath = {});

    bool addCity(const WeatherCity &city);
    bool removeCity(const QString &key);
    void refreshCityByKey(const QString &key);
    void refreshAll();
    void searchCity(const QString &name);
    void loadFromCache();
    void saveToCache();

signals:
    void statusChanged(const QString &message);
    void searchResultsReady(const QList<WeatherCity> &cities);

private:
    void refreshCity(const WeatherCity &city);
    void finishForecast(QNetworkReply *reply, const WeatherCity &requested);
    void applyForecast(const WeatherCity &requested, const QByteArray &json);
    static bool parseForecast(const WeatherCity &requested, const QByteArray &json,
                              WeatherCity *result, QString *error);

    WeatherListModel *m_model = nullptr;
    QNetworkAccessManager m_network;
    QSet<QString> m_pendingCityKeys;
    QUrl m_forecastEndpoint;
    QUrl m_geocodingEndpoint;
    QString m_cacheFilePath;
};
