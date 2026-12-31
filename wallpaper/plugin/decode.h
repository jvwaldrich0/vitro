// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QImage>
#include <QString>
#include <atomic>

// Reading pictures no larger than they are shown. Safe on any thread; a null image is a file that cannot be read.
namespace Decode
{
enum Mode {
    Fill,
    Fit,
    Centre
};

/// Whether the name is that of a picture this can read.
bool isPicture(const QString &name);

/// Whether the name is that of a video. Without QtMultimedia nothing is one.
bool isVideo(const QString &name);

/// The picture as a whole screen of this many pixels, on black.
QImage screen(const QString &path, QSize pixels, Mode mode);

/// The middle of the picture at this size with round corners, through the thumbnail cache that all desktops share.
QImage thumbnail(const QString &path, qint64 changed, QSize pixels);

/// The same for a video, made by the thumbnailer KDE apps use. Waits for it, away from the main thread, until told to stop.
QImage videoThumbnail(const QString &path, qint64 changed, QSize pixels, const std::atomic<bool> &stop);
}
