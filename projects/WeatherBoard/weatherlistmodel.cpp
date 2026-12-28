#include "weatherlistmodel.h"

WeatherListModel::WeatherListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int WeatherListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_cities.size();
}

QVariant WeatherListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_cities.size()) {
        return {};
    }

    const WeatherCity &city = m_cities.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case CityNameRole:                   return city.name;
    case SearchTextRole:                 return city.displayName();
    case RegionRole:                     return city.region;
    case CountryRole:                    return city.country;
    case TemperatureRole:                return city.temperature;
    case ApparentTemperatureRole:        return city.apparentTemperature;
    case HumidityRole:                   return city.humidity;
    case WindSpeedRole:                  return city.windSpeed;
    case WindDirectionRole:              return city.windDirection;
    case WeatherCodeRole:                return city.weatherCode;
    case IsDayRole:                      return city.isDay;
    case PrecipitationProbabilityRole:   return city.precipitationProbability;
    case PrecipitationRole:              return city.precipitation;
    case HighRole:                       return city.high;
    case LowRole:                        return city.low;
    case UpdatedAtRole:                  return city.observedAt;
    case HasObservationRole:             return city.hasObservation;
    case StaleRole:                      return city.isStale;
    default:                             return {};
    }
}

QHash<int, QByteArray> WeatherListModel::roleNames() const
{
    auto roles = QAbstractListModel::roleNames();
    roles[CityNameRole] = "cityName";
    roles[RegionRole] = "region";
    roles[CountryRole] = "country";
    roles[TemperatureRole] = "temperature";
    roles[ApparentTemperatureRole] = "apparentTemperature";
    roles[HumidityRole] = "humidity";
    roles[WindSpeedRole] = "windSpeed";
    roles[WindDirectionRole] = "windDirection";
    roles[WeatherCodeRole] = "weatherCode";
    roles[IsDayRole] = "isDay";
    roles[PrecipitationProbabilityRole] = "precipitationProbability";
    roles[PrecipitationRole] = "precipitation";
    roles[HighRole] = "high";
    roles[LowRole] = "low";
    roles[UpdatedAtRole] = "updatedAt";
    roles[HasObservationRole] = "hasObservation";
    roles[StaleRole] = "stale";
    roles[SearchTextRole] = "searchText";
    return roles;
}

int WeatherListModel::rowForKey(const QString &key) const
{
    for (qsizetype row = 0; row < m_cities.size(); ++row) {
        if (m_cities.at(row).key() == key) {
            return static_cast<int>(row);
        }
    }
    return -1;
}

void WeatherListModel::addCity(const WeatherCity &city)
{
    const int existingRow = rowForKey(city.key());
    if (existingRow >= 0) {
        updateCity(city);
        return;
    }
    const int row = m_cities.size();
    beginInsertRows({}, row, row);
    m_cities.append(city);
    endInsertRows();
}

bool WeatherListModel::updateCity(const WeatherCity &city)
{
    const int row = rowForKey(city.key());
    if (row < 0) {
        return false;
    }
    m_cities[row] = city;
    emit dataChanged(index(row), index(row));
    return true;
}

bool WeatherListModel::removeCity(const QString &key)
{
    const int row = rowForKey(key);
    if (row < 0) {
        return false;
    }
    beginRemoveRows({}, row, row);
    m_cities.removeAt(row);
    endRemoveRows();
    return true;
}

WeatherCity WeatherListModel::cityAt(int row) const
{
    return row >= 0 && row < m_cities.size() ? m_cities.at(row) : WeatherCity{};
}

QList<WeatherCity> WeatherListModel::cities() const
{
    return m_cities;
}
