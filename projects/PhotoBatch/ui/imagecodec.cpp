#include "imagecodec.h"

#include <QImageReader>
#include <QImageWriter>
#include <QPainter>

// QImage、QPainter 属于 Qt Gui。这里只操作工作线程自己的 QImage，不访问 QWidget。
static QImage readScaled(QImageReader &reader, int edge)
{
    reader.setAutoTransform(true);
    const QSize original = reader.size();
    if (original.isValid() && qMax(original.width(), original.height()) > edge) {
        reader.setScaledSize(original.scaled(edge, edge, Qt::KeepAspectRatio));
    }
    return reader.read();
}

QImage readPreview(const QString &path)
{
    QImageReader reader(path);
    return readScaled(reader, 480);
}

QString encodeJpeg(const QString &source, QIODevice &output, const BatchOptions &options)
{
    QImageReader reader(source);
    const QImage image = readScaled(reader, options.maxEdge);
    if (image.isNull()) {
        return reader.errorString();
    }

    // JPEG 没有透明通道，先铺白底，避免透明区域变黑。
    QImage canvas(image.size(), QImage::Format_RGB32);
    if (canvas.isNull()) return QStringLiteral("无法分配图像内存");
    canvas.fill(Qt::white);
    QPainter painter(&canvas);
    painter.drawImage(0, 0, image);
    if (!options.watermark.isEmpty()) {
        const int shortSide = qMin(canvas.width(), canvas.height());
        const int margin = shortSide / 24;
        QFont font;
        font.setPixelSize(qMax(1, shortSide / 18));
        font.setWeight(QFont::DemiBold);
        painter.setFont(font);
        const QRect area = canvas.rect().adjusted(margin, margin, -margin, -margin);
        const int width = painter.fontMetrics().horizontalAdvance(options.watermark);
        if (width > area.width()) {
            font.setPixelSize(qMax(1, font.pixelSize() * area.width() / width));
            painter.setFont(font);
        }
        const int offset = qMax(1, font.pixelSize() / 20);
        const int flags = Qt::AlignBottom | Qt::AlignRight | Qt::TextSingleLine;
        painter.setPen(QColor(0, 0, 0, 150));
        painter.drawText(area.translated(offset, offset), flags, options.watermark);
        painter.setPen(QColor(255, 255, 255, 230));
        painter.drawText(area, flags, options.watermark);
    }
    painter.end();
    QImageWriter writer(&output, "jpeg");
    writer.setQuality(options.quality);
    return writer.write(canvas) ? QString() : writer.errorString();
}
