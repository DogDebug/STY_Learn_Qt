#pragma once

#include <QDateTime>
#include <QString>

// 一张城市天气卡片的数据快照。网络解析和界面绘制都使用同一份数据。
struct WeatherCity {
    QString name;
    QString region;
    QString country;
    double latitude = 0;
    double longitude = 0;

    double temperature = 0;
    double apparentTemperature = 0;
    double windSpeed = 0;
    int windDirection = 0;
    int humidity = 0;
    int weatherCode = -1;
    int precipitationProbability = -1;
    double precipitation = 0;
    double high = 0;
    double low = 0;
    bool isDay = true;

    QString timeZone;
    QDateTime observedAt;
    bool hasObservation = false;
    bool isStale = false;

    QString key() const;
    QString displayName() const;
};

QString weatherDescription(int code, bool isDay);
