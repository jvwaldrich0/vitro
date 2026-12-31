// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QQmlEngine>
#include <QQuickAsyncImageProvider>
#include <QThreadPool>
#include <QUrl>

/// Decodes for Image elements in the background. An Image that goes away or changes cancels its picture.
class Provider : public QQuickAsyncImageProvider
{
public:
    Provider();
    ~Provider() override;
    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &pixels) override;

private:
    QThreadPool m_screens, m_thumbnails;
};

class Renderer : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    using QObject::QObject;

    static QUrl thumbnail(const QString &path, qint64 changed);
    /// Source of an Image with the size of the screen in pixels; the modes are those of Decode.
    Q_INVOKABLE static QUrl screen(const QString &path, int mode);
    Q_INVOKABLE static bool isVideo(const QString &path);
    Q_INVOKABLE static QUrl file(const QString &path)
    {
        return QUrl::fromLocalFile(path);
    }
    /// A new picture is on screen: lets waldrich-look take the accent from it, when it was asked to.
    Q_INVOKABLE static void shown(const QString &path);
};
