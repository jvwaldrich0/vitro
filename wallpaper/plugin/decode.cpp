// SPDX-License-Identifier: GPL-3.0-or-later
#include "decode.h"

#include "shrink.h"

#include <KFileItem>
#include <KIO/PreviewJob>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QImageReader>
#include <QImageWriter>
#include <QLibraryInfo>
#include <QMutex>
#include <QPainter>
#include <QPointer>
#include <QSaveFile>
#include <QSemaphore>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace
{
/// A file that does not look like one: Qt maps TIFF files, and one cut short meanwhile would take the whole program down.
class Plain : public QIODevice
{
public:
    explicit Plain(const QString &path)
        : m_file(path)
    {
        if (m_file.open(QIODevice::ReadOnly)) {
            open(QIODevice::ReadOnly | QIODevice::Unbuffered);
        }
    }
    qint64 size() const override
    {
        return m_file.size();
    }
    bool seek(qint64 to) override
    {
        return QIODevice::seek(to) && m_file.seek(to);
    }

protected:
    qint64 readData(char *data, qint64 most) override
    {
        return m_file.read(data, most);
    }
    qint64 writeData(const char *, qint64) override
    {
        return -1;
    }

private:
    QFile m_file;
};

QRect middle(QSize inner, QSize outer)
{
    return QRect(QPoint((outer.width() - inner.width()) / 2, (outer.height() - inner.height()) / 2), inner);
}

/// Reads at most as many pixels as needed to cover or fit the box; the caller scales the rest of the way.
QImage read(QImageReader &reader, QSize box, Qt::AspectRatioMode aspect)
{
    reader.setAutoTransform(true);
    const QSize full = reader.size();
    if (reader.transformation() & QImageIOHandler::TransformationRotate90) {
        box.transpose(); // what follows is about the picture as it is stored
    }
    if (full.isValid()) {
        const QSize scaled = full.scaled(box, aspect).expandedTo(QSize(1, 1));
        if (scaled.width() < full.width() || reader.format().startsWith("svg")) {
            reader.setScaledSize(scaled);
            reader.setScaledClipRect(middle(scaled.boundedTo(box), scaled));
        } else if (aspect == Qt::KeepAspectRatioByExpanding) {
            // enlarged later: only what will be seen of it
            reader.setClipRect(middle(box.scaled(full, Qt::KeepAspectRatio).expandedTo(QSize(1, 1)), full));
        }
    }
    return reader.read();
}

QImage cover(const QImage &image, QSize pixels)
{
    const QSize scaled = image.size().scaled(pixels, Qt::KeepAspectRatioByExpanding);
    const QImage large = image.size() == scaled ? image : image.scaled(scaled, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    return large.size() == pixels ? large : large.copy(middle(pixels, scaled));
}

/// Cover, with the corners of a tile.
QImage tile(const QImage &image, QSize pixels)
{
    QImage round(pixels, QImage::Format_ARGB32_Premultiplied);
    round.fill(Qt::transparent);
    QPainter painter(&round);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(cover(image, pixels));
    painter.drawRoundedRect(round.rect(), pixels.width() / 40.0, pixels.width() / 40.0);
    return round;
}

/// A place in the thumbnail cache, with the names and rights of the freedesktop.org specification.
struct Saved {
    int size = 0; // the longer side
    QString file, uri, changed;

    static QString folder()
    {
        return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/thumbnails/"_L1;
    }

    Saved(const QString &path, qint64 changed, QSize pixels)
        : uri(QString::fromLatin1(QUrl::fromLocalFile(path).toEncoded()))
        , changed(QString::number(changed))
    {
        QLatin1StringView name;
        for (const auto &[limit, folder] :
             {std::pair(128, "normal/"_L1), std::pair(256, "large/"_L1), std::pair(512, "x-large/"_L1), std::pair(1024, "xx-large/"_L1)}) {
            size = limit;
            name = folder;
            if (limit >= qMax(pixels.width(), pixels.height())) {
                break;
            }
        }
        file = folder() + name + QString::fromLatin1(QCryptographicHash::hash(uri.toLatin1(), QCryptographicHash::Md5).toHex()) + ".png"_L1;
    }

    QImage read() const
    {
        const QImage image = QFileInfo::exists(file) ? QImage(file, "png") : QImage();
        return image.text(u"Thumb::MTime"_s) == changed && image.text(u"Thumb::URI"_s) == uri ? image : QImage();
    }

    void write(QImage image, QSize full) const
    {
        const QString folder = QFileInfo(file).path();
        if (!QDir().mkpath(folder)) {
            return;
        }
        QFile::setPermissions(folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        image.setText(u"Thumb::URI"_s, uri);
        image.setText(u"Thumb::MTime"_s, changed);
        image.setText(u"Thumb::Image::Width"_s, QString::number(full.width()));
        image.setText(u"Thumb::Image::Height"_s, QString::number(full.height()));
        image.setText(u"Software"_s, u"Vitro"_s);
        QSaveFile out(file);
        if (out.open(QIODevice::WriteOnly) && QImageWriter(&out, "png").write(image)) {
            out.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
            out.commit();
        }
    }
};
}

static QByteArray suffix(const QString &name)
{
    return name.sliced(name.lastIndexOf(u'.') + 1).toLower().toLatin1();
}

bool Decode::isVideo(const QString &name)
{
    static const QSet<QByteArray> known = [] {
        const bool installed = QFileInfo::exists(QLibraryInfo::path(QLibraryInfo::QmlImportsPath) + "/QtMultimedia/qmldir"_L1);
        return installed ? QSet<QByteArray>{"avi", "m4v", "mkv", "mov", "mp4", "ogv", "webm"} : QSet<QByteArray>();
    }();
    return known.contains(suffix(name));
}

bool Decode::isPicture(const QString &name)
{
    static const QSet<QByteArray> known = [] {
        const QList<QByteArray> formats = QImageReader::supportedImageFormats();
        QSet<QByteArray> found;
        for (const char *format : {"avif", "bmp", "gif", "heic", "heif", "jfif", "jpeg", "jpg", "jxl", "png", "svg", "svgz", "tif", "tiff", "webp"}) {
            if (formats.contains(format)) {
                found.insert(format);
            }
        }
        return found;
    }();
    return known.contains(suffix(name));
}

QImage Decode::screen(const QString &path, QSize pixels, Mode mode)
{
    Plain file(path);
    QImageReader reader(&file);
    QImage image;
    if (mode == Fill) {
        image = read(reader, pixels, Qt::KeepAspectRatioByExpanding);
    } else if (mode == Fit) {
        image = read(reader, pixels, Qt::KeepAspectRatio);
    } else {
        reader.setAutoTransform(true);
        const QSize box = reader.transformation() & QImageIOHandler::TransformationRotate90 ? pixels.transposed() : pixels;
        if (const QSize full = reader.size(); full.isValid()) {
            reader.setClipRect(middle(full.boundedTo(box), full));
        }
        image = reader.read();
    }
    if (image.isNull()) {
        return {};
    }
    if (mode == Fill) {
        image = cover(image, pixels);
    } else if (mode == Fit) {
        const QSize fitted = image.size().scaled(pixels, Qt::KeepAspectRatio).expandedTo(QSize(1, 1));
        if (image.size() != fitted) {
            image = image.scaled(fitted, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        }
    }
    if (image.size() == pixels && !image.hasAlphaChannel()) {
        return std::move(image).convertToFormat(QImage::Format_RGB32);
    }
    QImage whole(pixels, QImage::Format_RGB32);
    whole.fill(Qt::black);
    QPainter(&whole).drawImage(middle(image.size(), pixels).topLeft(), image);
    return whole;
}

QImage Decode::thumbnail(const QString &path, qint64 changed, QSize pixels)
{
    const Saved saved(path, changed, pixels);
    if (const QImage image = saved.read(); !image.isNull()) {
        return tile(image, pixels);
    }
    Plain file(path);
    QImageReader reader(&file);
    const QSize full = reader.size();
    const QSize box(saved.size, saved.size);
    const bool large = full.width() > box.width() || full.height() > box.height();
    QImage image;
    if (large && reader.transformation() == QImageIOHandler::TransformationNone) {
        image = shrunk(path, reader.format(), full.scaled(box, Qt::KeepAspectRatio).expandedTo(QSize(1, 1)));
    }
    if (image.isNull()) {
        // most other formats, but for JPEG, are read whole and then scaled: one at a time
        static QMutex whole;
        const QMutexLocker locker(reader.format() == "jpeg" ? nullptr : &whole);
        image = read(reader, box, Qt::KeepAspectRatio);
    }
    if (image.isNull()) {
        return {};
    }
    if (image.width() > box.width() || image.height() > box.height()) { // the format does not tell its size beforehand
        image = image.scaled(box, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    // a small picture is its own thumbnail
    if (large && !path.startsWith(Saved::folder())) {
        saved.write(image, full);
    }
    return tile(image, pixels);
}

QImage Decode::videoThumbnail(const QString &path, qint64 changed, QSize pixels, const std::atomic<bool> &stop)
{
    const Saved saved(path, changed, pixels);
    if (const QImage image = saved.read(); !image.isNull()) {
        return tile(image, pixels);
    }
    struct Shared { // with the job, which may outlive the wait
        QSemaphore done;
        QImage image;
        QPointer<KIO::PreviewJob> job;
    };
    const auto shared = std::make_shared<Shared>();
    QMetaObject::invokeMethod(qApp, [shared, path, size = saved.size] {
        const QStringList plugins{u"ffmpegthumbs"_s};
        shared->job = new KIO::PreviewJob({KFileItem(QUrl::fromLocalFile(path))}, QSize(size, size), &plugins); // it saves the thumbnail too
        shared->job->setIgnoreMaximumSize();
        QObject::connect(shared->job, &KIO::PreviewJob::generated, shared->job, [shared](const KFileItem &, const QImage &image) {
            shared->image = image;
        });
        QObject::connect(shared->job, &KJob::finished, shared->job, [shared] {
            shared->done.release();
        });
    });
    while (!shared->done.tryAcquire(1, 100)) {
        if (stop) {
            QMetaObject::invokeMethod(qApp, [shared] {
                if (shared->job) {
                    shared->job->kill();
                }
            });
            return {};
        }
    }
    return shared->image.isNull() ? QImage() : tile(shared->image, pixels);
}
