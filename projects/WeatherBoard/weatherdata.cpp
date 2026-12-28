#include "weatherdata.h"

#include <QStringList>

QString WeatherCity::key() const
{
    return QStringLiteral("%1,%2").arg(latitude, 0, 'f', 4).arg(longitude, 0, 'f', 4);
}

QString WeatherCity::displayName() const
{
    QStringList location{ name, region, country };
    for (qsizetype i = location.size() - 1; i > 0; --i) {
        if (location.at(i).isEmpty() || location.at(i) == location.at(i - 1)) {
            location.removeAt(i);
        }
    }
    return location.join(QStringLiteral(" · "));
}

QString weatherDescription(int code, bool isDay)
{
    if (code == 0) return isDay ? QObject::tr("晴朗") : QObject::tr("晴夜");
    if (code == 1) return QObject::tr("大部晴朗");
    if (code == 2) return QObject::tr("局部多云");
    if (code == 3) return QObject::tr("阴天");
    if (code == 45 || code == 48) return QObject::tr("有雾");
    if (code >= 51 && code <= 55) return QObject::tr("毛毛雨");
    if (code == 56 || code == 57) return QObject::tr("冻毛毛雨");
    if (code >= 61 && code <= 65) return QObject::tr("降雨");
    if (code == 66 || code == 67) return QObject::tr("冻雨");
    if (code >= 71 && code <= 77) return QObject::tr("降雪");
    if (code >= 80 && code <= 82) return QObject::tr("阵雨");
    if (code == 85 || code == 86) return QObject::tr("阵雪");
    if (code == 95 || code == 96 || code == 99) return QObject::tr("雷雨");
    return QObject::tr("天气情况待确认");
}
