#pragma once

#include "weatherdata.h"

#include <QAbstractListModel>

// View 通过 Role 按需读取卡片数据；天气数值不复制到 Delegate 或窗口中。
class WeatherListModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Role {
        CityNameRole = Qt::UserRole + 1,
        RegionRole,
        CountryRole,
        TemperatureRole,
        ApparentTemperatureRole,
        HumidityRole,
        WindSpeedRole,
        WindDirectionRole,
        WeatherCodeRole,
        IsDayRole,
        PrecipitationProbabilityRole,
        PrecipitationRole,
        HighRole,
        LowRole,
        UpdatedAtRole,
        HasObservationRole,
        StaleRole,
        SearchTextRole
    };

    explicit WeatherListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void addCity(const WeatherCity &city);
    bool updateCity(const WeatherCity &city);
    bool removeCity(const QString &key);
    int rowForKey(const QString &key) const;
    WeatherCity cityAt(int row) const;
    QList<WeatherCity> cities() const;

private:
    QList<WeatherCity> m_cities;
};
