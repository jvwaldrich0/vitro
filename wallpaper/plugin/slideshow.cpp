// SPDX-License-Identifier: GPL-3.0-or-later
#include "slideshow.h"

#include <QDateTime>
#include <QRandomGenerator>

Slideshow::Slideshow(QObject *parent)
    : QObject(parent)
{
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::VeryCoarseTimer);
    connect(&m_timer, &QTimer::timeout, this, &Slideshow::check);
}

void Slideshow::setPictures(Pictures *pictures)
{
    if (m_pictures == pictures) {
        return;
    }
    if (m_pictures) {
        m_pictures->disconnect(this);
    }
    m_pictures = pictures;
    if (pictures) {
        connect(pictures, &Pictures::listed, this, &Slideshow::check);
        connect(pictures, &QObject::destroyed, this, [this] {
            m_pictures = nullptr;
        });
    }
    Q_EMIT picturesChanged();
    check();
}

void Slideshow::setInterval(int seconds)
{
    if (m_interval != seconds) {
        m_interval = seconds;
        Q_EMIT intervalChanged();
        check();
    }
}

void Slideshow::setShuffle(bool shuffle)
{
    if (m_shuffle != shuffle) {
        m_shuffle = shuffle;
        m_left.clear();
        Q_EMIT shuffleChanged();
    }
}

void Slideshow::resume(const QString &current, double since)
{
    m_current = current;
    m_since = since;
    Q_EMIT currentChanged();
    check();
}

void Slideshow::check()
{
    m_timer.stop();
    if (!m_pictures || !m_pictures->count()) {
        return; // loading, empty or gone for now: what is on screen stays
    }
    const double now = QDateTime::currentSecsSinceEpoch();
    if (m_pictures->indexOf(m_current) < 0) {
        m_failed = 0;
        next();
    } else if (now >= m_since + m_interval || now < m_since) {
        next();
    } else {
        // by the clock on the wall, which a timer does not follow through a suspend: look again now and then
        m_timer.start(std::chrono::seconds(qBound(1, int(m_since + m_interval - now), 600)));
    }
}

void Slideshow::next()
{
    m_since = QDateTime::currentSecsSinceEpoch();
    advance();
    if (m_pictures && m_pictures->count()) {
        m_timer.start(std::chrono::seconds(qBound(1, m_interval, 600)));
    }
}

void Slideshow::skip()
{
    if (m_pictures && ++m_failed < m_pictures->count()) {
        advance();
    }
}

void Slideshow::advance()
{
    if (!m_pictures || !m_pictures->count()) {
        return;
    }
    const QList<Picture> &all = m_pictures->all();
    QString next;
    if (m_shuffle) {
        while (next.isEmpty()) {
            if (m_left.isEmpty()) {
                for (const Picture &picture : all) {
                    if (picture.path != m_current || all.size() == 1) {
                        m_left.append(picture.path);
                    }
                }
                std::shuffle(m_left.begin(), m_left.end(), *QRandomGenerator::global());
            }
            next = m_left.takeLast();
            if (m_pictures->indexOf(next) < 0) { // removed since
                next.clear();
            }
        }
    } else {
        next = all[(m_pictures->indexOf(m_current) + 1) % all.size()].path;
    }
    m_current = next;
    Q_EMIT currentChanged();
}
