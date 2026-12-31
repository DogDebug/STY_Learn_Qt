#pragma once

#include "batchworker.h"
#include <QImage>

QString encodeJpeg(const QString &source, QIODevice &output, const BatchOptions &options);
QImage readPreview(const QString &path);
