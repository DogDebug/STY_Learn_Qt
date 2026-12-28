#include "weatherdelegate.h"

#include "weatherdata.h"
#include "weatherlistmodel.h"

#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QStringList>
#include <QStyle>

namespace {
void drawWeatherIcon(QPainter *painter, const QPointF &center, int weatherCode, bool isDay)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    const QRectF sun(center.x() - 27, center.y() - 26, 39, 39);
    if (isDay && (weatherCode == 0 || weatherCode == 1 || weatherCode == 2)) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor("#e7a44a"));
        painter->drawEllipse(sun);
        for (int angle = 0; angle < 360; angle += 45) {
            painter->save();
            painter->translate(sun.center());
            painter->rotate(angle);
            painter->setPen(QPen(QColor("#e7a44a"), 3, Qt::SolidLine, Qt::RoundCap));
            painter->drawLine(QPointF(0, -23), QPointF(0, -30));
            painter->restore();
        }
    } else if (weatherCode == 0 && !isDay) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor("#d6e0f4"));
        painter->drawEllipse(sun.adjusted(8, 3, -7, -2));
        painter->setBrush(QColor("#e6edf6"));
        painter->drawEllipse(QRectF(center.x() - 12, center.y() + 10, 38, 25));
    } else {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor("#e7a44a"));
        painter->drawEllipse(sun);
        painter->setBrush(QColor("#b8c8d7"));
        painter->drawEllipse(QRectF(center.x() - 29, center.y() + 3, 43, 28));
        painter->drawEllipse(QRectF(center.x() - 7, center.y() - 8, 38, 38));
        painter->drawEllipse(QRectF(center.x() + 11, center.y() + 4, 27, 27));
        if ((weatherCode >= 51 && weatherCode <= 67)
            || (weatherCode >= 80 && weatherCode <= 82)
            || weatherCode == 95 || weatherCode == 96 || weatherCode == 99) {
            painter->setPen(QPen(QColor("#3f86bd"), 3, Qt::SolidLine, Qt::RoundCap));
            painter->drawLine(QPointF(center.x() - 13, center.y() + 34),
                              QPointF(center.x() - 17, center.y() + 42));
            painter->drawLine(QPointF(center.x() + 8, center.y() + 34),
                              QPointF(center.x() + 4, center.y() + 42));
        }
    }
    painter->restore();
}

QString windDescription(int degrees)
{
    static const QStringList directions{
        QObject::tr("北"), QObject::tr("东北"), QObject::tr("东"), QObject::tr("东南"),
        QObject::tr("南"), QObject::tr("西南"), QObject::tr("西"), QObject::tr("西北")
    };
    return directions.at(((degrees + 22) % 360) / 45);
}
}

WeatherDelegate::WeatherDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QSize WeatherDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &) const
{
    return QSize(option.rect.width(), 166);
}

void WeatherDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                            const QModelIndex &index) const
{
    const QRectF card = QRectF(option.rect).adjusted(1, 4, -1, -4);
    const QColor text("#203830");
    const QColor muted("#75837c");
    const QColor accent("#547a68");
    const bool hovered = option.state.testFlag(QStyle::State_MouseOver);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(QPen(hovered ? QColor("#aac8b2") : QColor("#e3e9e2"), 1));
    painter->setBrush(hovered ? QColor("#fbfdfb") : QColor("#ffffff"));
    painter->drawRoundedRect(card, 16, 16);

    const qreal left = card.left() + 21;
    const qreal top = card.top() + 18;
    const QString name = index.data(WeatherListModel::CityNameRole).toString();
    const QString region = index.data(WeatherListModel::RegionRole).toString();
    const QString country = index.data(WeatherListModel::CountryRole).toString();
    const QString subtitle = QStringList{region, country}.filter(QRegularExpression("\\S")).join(" · ");

    QFont font = painter->font();
    font.setPixelSize(21);
    font.setWeight(QFont::DemiBold);
    painter->setFont(font);
    painter->setPen(text);
    painter->drawText(QPointF(left, top + 23), name);

    font.setPixelSize(12);
    font.setWeight(QFont::Normal);
    painter->setFont(font);
    painter->setPen(muted);
    painter->drawText(QPointF(left, top + 45), subtitle);

    const bool hasObservation = index.data(WeatherListModel::HasObservationRole).toBool();
    const bool stale = index.data(WeatherListModel::StaleRole).toBool();
    const int code = index.data(WeatherListModel::WeatherCodeRole).toInt();
    const bool isDay = index.data(WeatherListModel::IsDayRole).toBool();
    drawWeatherIcon(painter, QPointF(left + 33, card.bottom() - 52), code, isDay);

    font.setPixelSize(41);
    font.setWeight(QFont::Light);
    painter->setFont(font);
    painter->setPen(hasObservation ? text : muted);
    const QString temperature = hasObservation
        ? QStringLiteral("%1°").arg(qRound(index.data(WeatherListModel::TemperatureRole).toDouble()))
        : QStringLiteral("—°");
    painter->drawText(QPointF(left + 85, card.top() + 99), temperature);

    font.setPixelSize(13);
    font.setWeight(QFont::Medium);
    painter->setFont(font);
    painter->setPen(accent);
    painter->drawText(QPointF(left + 86, card.top() + 119),
                      hasObservation ? weatherDescription(code, isDay) : tr("等待天气数据"));

    font.setPixelSize(11);
    font.setWeight(QFont::Normal);
    painter->setFont(font);
    painter->setPen(muted);
    const double apparent = index.data(WeatherListModel::ApparentTemperatureRole).toDouble();
    const QString cacheLabel = stale ? tr("离线缓存") : tr("体感 %1°").arg(qRound(apparent));
    painter->drawText(QPointF(left + 86, card.top() + 140),
                      hasObservation ? cacheLabel : tr("联网后自动获取实况"));

    const qreal detailLeft = card.left() + card.width() * 0.52;
    const qreal detailTop = card.top() + 18;
    const qreal colWidth = (card.width() * 0.48 - 29) / 3;
    const qreal secondRow = card.top() + 88;
    struct Detail { QString title; QString value; };
    const int humidity = index.data(WeatherListModel::HumidityRole).toInt();
    const int direction = index.data(WeatherListModel::WindDirectionRole).toInt();
    const int rainProbability = index.data(WeatherListModel::PrecipitationProbabilityRole).toInt();
    const QString humidityText = hasObservation ? QStringLiteral("%1%").arg(humidity) : QStringLiteral("—");
    const QString windText = hasObservation
        ? QStringLiteral("%1 %2 km/h").arg(windDescription(direction))
              .arg(index.data(WeatherListModel::WindSpeedRole).toDouble(), 0, 'f', 0)
        : QStringLiteral("—");
    const QString rainText = hasObservation && rainProbability >= 0
        ? QStringLiteral("%1%").arg(rainProbability) : QStringLiteral("—");
    const QString highLow = hasObservation
        ? QStringLiteral("%1° / %2°")
              .arg(qRound(index.data(WeatherListModel::HighRole).toDouble()))
              .arg(qRound(index.data(WeatherListModel::LowRole).toDouble()))
        : QStringLiteral("— / —");
    const Detail details[]{
        {tr("湿度"), humidityText},
        {tr("风速"), windText},
        {tr("降水概率"), rainText},
        {tr("今日高 / 低"), highLow},
        {tr("当前降水"), hasObservation
             ? QStringLiteral("%1 mm").arg(index.data(WeatherListModel::PrecipitationRole).toDouble(), 0, 'f', 1)
             : QStringLiteral("—")},
        {tr("数据更新时间"), hasObservation
             ? index.data(WeatherListModel::UpdatedAtRole).toDateTime().toString("HH:mm")
             : QStringLiteral("—")}
    };
    for (int detailIndex = 0; detailIndex < 6; ++detailIndex) {
        const int row = detailIndex / 3;
        const int column = detailIndex % 3;
        const qreal x = detailLeft + column * colWidth;
        const qreal y = row == 0 ? detailTop : secondRow;

        font.setPixelSize(11);
        font.setWeight(QFont::Normal);
        painter->setFont(font);
        painter->setPen(muted);
        painter->drawText(QPointF(x, y + 22), details[detailIndex].title);

        font.setPixelSize(14);
        font.setWeight(QFont::DemiBold);
        painter->setFont(font);
        painter->setPen(text);
        painter->drawText(QRectF(x, y + 29, colWidth - 6, 23), Qt::AlignLeft | Qt::AlignVCenter,
                          details[detailIndex].value);
    }

    const QString marker = stale ? tr("离线") : hasObservation ? tr("实况") : tr("待连接");
    painter->setPen(Qt::NoPen);
    painter->setBrush(stale ? QColor("#f1eadc") : hasObservation ? QColor("#e4f1e8") : QColor("#eef0ed"));
    const QRectF badge(card.right() - 75, card.top() + 15, 56, 25);
    painter->drawRoundedRect(badge, 12, 12);
    font.setPixelSize(11);
    font.setWeight(QFont::DemiBold);
    painter->setFont(font);
    painter->setPen(stale ? QColor("#866d47") : accent);
    painter->drawText(badge, Qt::AlignCenter, marker);
    painter->restore();
}
