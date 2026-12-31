// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDBusVariant>
#include <QObject>
#include <QQmlEngine>

/// When nobody looks, or the battery pays for it: told by UPower and the screen locker, never asked again.
class Session : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool onBattery READ onBattery NOTIFY onBatteryChanged)
    Q_PROPERTY(bool locked READ locked NOTIFY lockedChanged)
public:
    explicit Session(QObject *parent = nullptr);
    bool onBattery() const
    {
        return m_onBattery;
    }
    bool locked() const
    {
        return m_locked;
    }

Q_SIGNALS:
    void onBatteryChanged();
    void lockedChanged();

private Q_SLOTS:
    void powerChanged(const QString &interface, const QVariantMap &changed);
    void setLocked(bool locked);

private:
    bool m_onBattery = false;
    bool m_locked = false;
};
