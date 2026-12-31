// SPDX-License-Identifier: GPL-3.0-or-later
#include "renderer.h"

#include "decode.h"

#include <QFile>
#include <QFileInfo>
#include <QRunnable>
#include <QStandardPaths>
#include <QTimer>
#include <atomic>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace
{
QUrl source(const QString &kind, qint64 number, const QString &path)
{
    const QByteArray name = path.toUtf8().toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
    return QUrl(u"image://lu.waldrich.wallpaper/%1/%2/%3"_s.arg(kind).arg(number).arg(QLatin1StringView(name)));
}

class Response : public QQuickImageResponse, public QRunnable
{
public:
    Response(QThreadPool &pool, const QString &id, QSize pixels, std::chrono::milliseconds delay)
        : m_pool(pool)
        , m_id(id)
        , m_pixels(pixels)
    {
        setAutoDelete(false);
        QTimer::singleShot(delay, this, [this] {
            if (m_cancelled) {
                Q_EMIT finished();
            } else {
                m_pool.start(this);
            }
        });
    }

    void run() override
    {
        const QStringList parts = m_id.split(u'/');
        if (!m_cancelled && parts.size() == 3 && !m_pixels.isEmpty()) {
            m_path = QString::fromUtf8(QByteArray::fromBase64(parts[2].toLatin1(), QByteArray::Base64UrlEncoding));
            if (parts[0] == "screen"_L1) {
                m_image = Decode::screen(m_path, m_pixels, Decode::Mode(parts[1].toInt()));
            } else if (Decode::isVideo(m_path)) {
                m_image = Decode::videoThumbnail(m_path, parts[1].toLongLong(), m_pixels, m_cancelled);
            } else {
                m_image = Decode::thumbnail(m_path, parts[1].toLongLong(), m_pixels);
            }
        }
        Q_EMIT finished();
    }

    void cancel() override
    {
        m_cancelled = true;
        if (m_pool.tryTake(this)) {
            Q_EMIT finished();
        }
    }

    QQuickTextureFactory *textureFactory() const override
    {
        return QQuickTextureFactory::textureFactoryForImage(m_image);
    }

    QString errorString() const override
    {
        return m_image.isNull() ? m_path + " cannot be read"_L1 : QString();
    }

private:
    QThreadPool &m_pool;
    const QString m_id;
    const QSize m_pixels;
    std::atomic<bool> m_cancelled = false;
    QString m_path;
    QImage m_image;
};
}

Provider::Provider()
{
    m_screens.setMaxThreadCount(2);
    m_thumbnails.setMaxThreadCount(3);
    m_thumbnails.setThreadPriority(QThread::LowPriority);
}

Provider::~Provider()
{
    m_screens.clear();
    m_thumbnails.clear();
}

QQuickImageResponse *Provider::requestImageResponse(const QString &id, const QSize &pixels)
{
    if (id.startsWith("thumbnail"_L1)) {
        return new Response(m_thumbnails, id, pixels, 50ms); // not for those that only fly by
    }
    return new Response(m_screens, id, pixels, 0ms);
}

QUrl Renderer::thumbnail(const QString &path, qint64 changed)
{
    return source(u"thumbnail"_s, changed, path);
}

QUrl Renderer::screen(const QString &path, int mode)
{
    return source(u"screen"_s, mode, path);
}

bool Renderer::isVideo(const QString &path)
{
    return Decode::isVideo(path);
}

void Renderer::shown(const QString &path)
{
    // the unit is linked only while the accent comes from the wallpaper
    const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (QFileInfo(config + "/systemd/user/waldrich-look-wallpaper.path"_L1).isSymLink()) {
        QFile file(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + "/waldrich-wallpaper"_L1);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(path.toUtf8() + '\n');
        }
    }
}
