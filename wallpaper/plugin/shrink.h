// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QImage>
#include <QString>

/// A PNG or WebP file read straight to a smaller size, without the whole picture in memory, which Qt does only for JPEG.
/// Null when the file is broken or of a kind that needs all of it at once.
QImage shrunk(const QString &path, const QByteArray &format, QSize size);
