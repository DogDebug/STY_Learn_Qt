#include "weathercontroller.h"

#include "weatherlistmodel.h"

#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QUrlQuery>

namespace {
QString cacheFilePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/weather-cache.json");
}

double number(const QJsonObject &object, const QString &key, double fallback = 0)
{
    const QJsonValue value = object.value(key);
    return value.isDouble() ? value.toDouble() : fallback;
}

QJsonObject cityToJson(const WeatherCity &city)
{
    return {
        {"name", city.name},
        {"region", city.region},
        {"country", city.country},
        {"latitude", city.latitude},
        {"longitude", city.longitude},
        {"temperature", city.temperature},
        {"apparentTemperature", city.apparentTemperature},
        {"windSpeed", city.windSpeed},
        {"windDirection", city.windDirection},
        {"humidity", city.humidity},
        {"weatherCode", city.weatherCode},
        {"precipitationProbability", city.precipitationProbability},
        {"precipitation", city.precipitation},
        {"high", city.high},
        {"low", city.low},
        {"isDay", city.isDay},
        {"timeZone", city.timeZone},
        {"observedAt", city.observedAt.toString(Qt::ISODate)},
        {"hasObservation", city.hasObservation}
    };
}

WeatherCity cityFromJson(const QJsonObject &json)
{
    WeatherCity city;
    city.name = json.value("name").toString();
    city.region = json.value("region").toString();
    city.country = json.value("country").toString();
    city.latitude = number(json, "latitude");
    city.longitude = number(json, "longitude");
    city.temperature = number(json, "temperature");
    city.apparentTemperature = number(json, "apparentTemperature");
    city.windSpeed = number(json, "windSpeed");
    city.windDirection = static_cast<int>(number(json, "windDirection"));
    city.humidity = static_cast<int>(number(json, "humidity"));
    city.weatherCode = static_cast<int>(number(json, "weatherCode", -1));
    city.precipitationProbability = static_cast<int>(number(json, "precipitationProbability", -1));
    city.precipitation = number(json, "precipitation");
    city.high = number(json, "high");
    city.low = number(json, "low");
    city.isDay = json.value("isDay").toBool(true);
    city.timeZone = json.value("timeZone").toString();
    city.observedAt = QDateTime::fromString(json.value("observedAt").toString(), Qt::ISODate);
    city.hasObservation = json.value("hasObservation").toBool();
    city.isStale = city.hasObservation;
    return city;
}
}

WeatherController::WeatherController(WeatherListModel *model, QUrl forecastEndpoint,
                                     QUrl geocodingEndpoint, QObject *parent,
                                     QString cacheFilePath)
    : QObject(parent),
      m_network(),
      m_model(model),
      m_forecastEndpoint(std::move(forecastEndpoint)),
      m_geocodingEndpoint(std::move(geocodingEndpoint)),
      m_cacheFilePath(cacheFilePath.isEmpty() ? ::cacheFilePath() : std::move(cacheFilePath))
{
    Q_ASSERT(m_model);
}

bool WeatherController::addCity(const WeatherCity &city)
{
    if (city.name.trimmed().isEmpty() || city.key().isEmpty()) {
        return false;
    }
    if (m_model->rowForKey(city.key()) >= 0) {
        emit statusChanged(tr("%1 已在城市列表中").arg(city.name));
        return false;
    }
    if (m_model->rowCount() >= 8) {
        emit statusChanged(tr("城市列表最多保存 8 座城市"));
        return false;
    }
    m_model->addCity(city);
    saveToCache();
    refreshCity(city);
    emit statusChanged(tr("已添加 %1，正在获取天气").arg(city.displayName()));
    return true;
}

bool WeatherController::removeCity(const QString &key)
{
    if (m_model->removeCity(key)) {
        saveToCache();
        emit statusChanged(tr("已移除城市"));
        return true;
    }
    return false;
}

void WeatherController::refreshAll()
{
    if (m_model->rowCount() == 0) {
        emit statusChanged(tr("先搜索并添加一座城市"));
        return;
    }
    for (const WeatherCity &city : m_model->cities()) {
        refreshCity(city);
    }
    emit statusChanged(tr("正在异步更新城市天气…"));
}

void WeatherController::refreshCityByKey(const QString &key)
{
    const int row = m_model->rowForKey(key);
    if (row >= 0) {
        refreshCity(m_model->cityAt(row));
    }
}

void WeatherController::refreshCity(const WeatherCity &city)
{
    if (m_pendingCityKeys.contains(city.key())) {
        return;
    }
    m_pendingCityKeys.insert(city.key());

    QUrl url = m_forecastEndpoint;
    QUrlQuery query;
    query.addQueryItem("latitude", QString::number(city.latitude, 'f', 6));
    query.addQueryItem("longitude", QString::number(city.longitude, 'f', 6));
    query.addQueryItem("current",
        "temperature_2m,relative_humidity_2m,apparent_temperature,is_day,"
        "precipitation,weather_code,wind_speed_10m,wind_direction_10m");
    query.addQueryItem("daily",
        "weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max");
    query.addQueryItem("forecast_days", "1");
    query.addQueryItem("timezone", "auto");
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(10000);
    QNetworkReply *reply = m_network.get(request);

    // 用完成信号收口成功、HTTP 失败和网络超时，并将 Reply 延迟回收。
    connect(reply, &QNetworkReply::finished, this, [this, reply, city] {
        finishForecast(reply, city);
    });
}

void WeatherController::finishForecast(QNetworkReply *reply, const WeatherCity &requested)
{
    const QByteArray response = reply->readAll();
    const auto networkError = reply->error();
    const QString error = reply->errorString();
    reply->deleteLater();
    m_pendingCityKeys.remove(requested.key());

    if (networkError != QNetworkReply::NoError) {
        const int row = m_model->rowForKey(requested.key());
        WeatherCity existing = m_model->cityAt(row);
        if (row >= 0 && existing.hasObservation) {
            existing.isStale = true;
            m_model->updateCity(existing);
            saveToCache();
        }
        emit statusChanged(tr("%1 暂时无法更新：%2").arg(requested.name, error));
        return;
    }
    applyForecast(requested, response);
}

bool WeatherController::parseForecast(const WeatherCity &requested, const QByteArray &json,
                                      WeatherCity *result, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        *error = parseError.errorString();
        return false;
    }

    const QJsonObject root = document.object();
    if (root.contains("error") && root.value("error").toBool()) {
        *error = root.value("reason").toString();
        return false;
    }
    const QJsonObject current = root.value("current").toObject();
    const QJsonObject daily = root.value("daily").toObject();
    const QJsonArray highs = daily.value("temperature_2m_max").toArray();
    const QJsonArray lows = daily.value("temperature_2m_min").toArray();
    if (!current.contains("temperature_2m") || highs.isEmpty() || lows.isEmpty()) {
        *error = QStringLiteral("响应缺少当前天气或今日预报");
        return false;
    }

    *result = requested;
    result->temperature = number(current, "temperature_2m");
    result->apparentTemperature = number(current, "apparent_temperature", result->temperature);
    result->humidity = static_cast<int>(number(current, "relative_humidity_2m"));
    result->windSpeed = number(current, "wind_speed_10m");
    result->windDirection = static_cast<int>(number(current, "wind_direction_10m"));
    result->weatherCode = static_cast<int>(number(current, "weather_code", -1));
    result->precipitation = number(current, "precipitation");
    result->isDay = number(current, "is_day", 1) == 1;
    result->high = highs.first().toDouble();
    result->low = lows.first().toDouble();

    const QJsonArray probability = daily.value("precipitation_probability_max").toArray();
    if (!probability.isEmpty() && probability.first().isDouble()) {
        result->precipitationProbability = static_cast<int>(probability.first().toDouble());
    }
    result->timeZone = root.value("timezone").toString();
    result->observedAt = QDateTime::currentDateTime();
    result->hasObservation = true;
    result->isStale = false;
    return true;
}

void WeatherController::applyForecast(const WeatherCity &requested, const QByteArray &json)
{
    WeatherCity updated;
    QString error;
    if (!parseForecast(requested, json, &updated, &error)) {
        emit statusChanged(tr("%1 天气数据无法解析：%2").arg(requested.name, error));
        return;
    }

    if (m_model->updateCity(updated)) {
        saveToCache();
        emit statusChanged(tr("%1 已更新 · %2").arg(updated.name, updated.observedAt.toString("HH:mm")));
    }
}

void WeatherController::searchCity(const QString &name)
{
    const QString searchText = name.trimmed();
    if (searchText.isEmpty()) {
        emit statusChanged(tr("输入城市名后再搜索"));
        return;
    }

    QUrl url = m_geocodingEndpoint;
    QUrlQuery query;
    query.addQueryItem("name", searchText);
    query.addQueryItem("count", "8");
    query.addQueryItem("language", "zh");
    query.addQueryItem("format", "json");
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(10000);
    QNetworkReply *reply = m_network.get(request);
    emit statusChanged(tr("正在搜索“%1”…").arg(searchText));

    connect(reply, &QNetworkReply::finished, this, [this, reply, searchText] {
        const QByteArray response = reply->readAll();
        const auto networkError = reply->error();
        const QString error = reply->errorString();
        reply->deleteLater();
        if (networkError != QNetworkReply::NoError) {
            emit statusChanged(tr("城市搜索失败：%1").arg(error));
            return;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(response, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            emit statusChanged(tr("城市搜索返回的 JSON 无法解析"));
            return;
        }

        QList<WeatherCity> matches;
        const QJsonArray results = document.object().value("results").toArray();
        for (const QJsonValue &value : results) {
            if (!value.isObject()) {
                continue;
            }
            const QJsonObject location = value.toObject();
            WeatherCity city;
            city.name = location.value("name").toString();
            city.region = location.value("admin1").toString();
            city.country = location.value("country").toString();
            city.latitude = number(location, "latitude");
            city.longitude = number(location, "longitude");
            if (!city.name.isEmpty()) {
                matches.append(city);
            }
        }
        if (matches.isEmpty()) {
            emit statusChanged(tr("没有找到“%1”，可以试试英文名").arg(searchText));
            return;
        }
        emit searchResultsReady(matches);
    });
}

void WeatherController::loadFromCache()
{
    QFile file(m_cacheFilePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        emit statusChanged(tr("本地天气缓存损坏，联网成功后将重新生成"));
        return;
    }

    for (const QJsonValue &value : document.object().value("cities").toArray()) {
        if (!value.isObject()) {
            continue;
        }
        const WeatherCity city = cityFromJson(value.toObject());
        if (!city.name.isEmpty()) {
            m_model->addCity(city);
        }
    }
}

void WeatherController::saveToCache()
{
    QDir directory(QFileInfo(m_cacheFilePath).absolutePath());
    if (!directory.mkpath(".")) {
        emit statusChanged(tr("无法创建天气缓存目录，当前内容仍可正常显示"));
        return;
    }

    QJsonArray cities;
    for (const WeatherCity &city : m_model->cities()) {
        cities.append(cityToJson(city));
    }
    QJsonObject root;
    root.insert("version", 1);
    root.insert("cities", cities);
    const QByteArray json = QJsonDocument(root).toJson(QJsonDocument::Indented);
    QFile file(m_cacheFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        emit statusChanged(tr("无法写入天气缓存：%1").arg(file.errorString()));
        return;
    }
    if (file.write(json) != json.size()) {
        emit statusChanged(tr("天气数据未能完整写入缓存"));
    }
}
