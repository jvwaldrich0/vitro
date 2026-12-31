// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

using namespace Qt::StringLiterals;

namespace
{
template<typename T, typename Then>
void ask(QObject *parent, const QDBusConnection &bus, const QDBusMessage &question, Then then)
{
    auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(question), parent);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, parent, [watcher, then] {
        if (const QDBusPendingReply<T> reply = *watcher; !reply.isError()) {
            then(reply.value());
        }
        watcher->deleteLater();
    });
}
}

Session::Session(QObject *parent)
    : QObject(parent)
{
    const QString power = u"org.freedesktop.UPower"_s, powerPath = u"/org/freedesktop/UPower"_s, properties = u"org.freedesktop.DBus.Properties"_s;
    QDBusConnection system = QDBusConnection::systemBus();
    system.connect(power, powerPath, properties, u"PropertiesChanged"_s, this, SLOT(powerChanged(QString, QVariantMap)));
    QDBusMessage question = QDBusMessage::createMethodCall(power, powerPath, properties, u"Get"_s);
    question << power << u"OnBattery"_s;
    ask<QDBusVariant>(this, system, question, [this, power](const QDBusVariant &value) {
        powerChanged(power, {{u"OnBattery"_s, value.variant()}});
    });

    const QString locker = u"org.freedesktop.ScreenSaver"_s, lockerPath = u"/ScreenSaver"_s;
    QDBusConnection session = QDBusConnection::sessionBus();
    session.connect(locker, lockerPath, locker, u"ActiveChanged"_s, this, SLOT(setLocked(bool)));
    ask<bool>(this, session, QDBusMessage::createMethodCall(locker, lockerPath, locker, u"GetActive"_s), [this](bool active) {
        setLocked(active);
    });
}

void Session::powerChanged(const QString &, const QVariantMap &changed)
{
    if (const auto value = changed.constFind(u"OnBattery"_s); value != changed.cend() && value->toBool() != m_onBattery) {
        m_onBattery = value->toBool();
        Q_EMIT onBatteryChanged();
    }
}

void Session::setLocked(bool locked)
{
    if (locked != m_locked) {
        m_locked = locked;
        Q_EMIT lockedChanged();
    }
}
