// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "pictures.h"

/// Walks through a list of pictures, one per interval, in order or shuffled.
class Slideshow : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Pictures *pictures MEMBER m_pictures WRITE setPictures NOTIFY picturesChanged)
    Q_PROPERTY(int interval MEMBER m_interval WRITE setInterval NOTIFY intervalChanged) // seconds
    Q_PROPERTY(bool shuffle MEMBER m_shuffle WRITE setShuffle NOTIFY shuffleChanged)
    // the picture and when it came, in seconds since 1970
    Q_PROPERTY(QString current READ current NOTIFY currentChanged)
    Q_PROPERTY(double since READ since NOTIFY currentChanged)
public:
    explicit Slideshow(QObject *parent = nullptr);

    void setPictures(Pictures *pictures);
    void setInterval(int seconds);
    void setShuffle(bool shuffle);

    QString current() const
    {
        return m_current;
    }
    double since() const
    {
        return m_since;
    }

    /// Go on where another session stopped.
    Q_INVOKABLE void resume(const QString &current, double since);
    Q_INVOKABLE void next();
    /// The current picture could not be read: go to the next one, until all of them failed.
    Q_INVOKABLE void skip();
    Q_INVOKABLE void shown()
    {
        m_failed = 0;
    }

Q_SIGNALS:
    void picturesChanged();
    void intervalChanged();
    void shuffleChanged();
    void currentChanged();

private:
    void check();
    void advance();

    Pictures *m_pictures = nullptr;
    int m_interval = 600;
    bool m_shuffle = false;
    QString m_current;
    double m_since = 0;
    QStringList m_left; // of this round, when shuffled
    int m_failed = 0;
    QTimer m_timer;
};
