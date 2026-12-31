// SPDX-License-Identifier: GPL-3.0-or-later
// Battery and lock screen, played by this program on a bus of its own.
#include "session.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QTest>

using namespace Qt::StringLiterals;

class Power : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.UPower")
    Q_PROPERTY(bool OnBattery MEMBER on)
public:
    bool on = true;
};

class Locker : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.ScreenSaver")
public Q_SLOTS:
    bool GetActive() const
    {
        return true;
    }
Q_SIGNALS:
    void ActiveChanged(bool active);
};

class Test : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void follows()
    {
        if (qEnvironmentVariable("PRIVATE_BUS") != u"1") {
            QSKIP("only on a bus of its own: run it with ctest");
        }
        qputenv("DBUS_SYSTEM_BUS_ADDRESS", qgetenv("DBUS_SESSION_BUS_ADDRESS"));
        const Session nobody;
        QTest::qWait(100);
        QVERIFY(!nobody.onBattery() && !nobody.locked());

        QDBusConnection bus = QDBusConnection::sessionBus();
        Power power;
        Locker locker;
        QVERIFY(bus.registerObject(u"/org/freedesktop/UPower"_s, &power, QDBusConnection::ExportAllProperties));
        QVERIFY(bus.registerObject(u"/ScreenSaver"_s, &locker, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals));
        QVERIFY(bus.registerService(u"org.freedesktop.UPower"_s) && bus.registerService(u"org.freedesktop.ScreenSaver"_s));

        const Session session;
        QTRY_VERIFY(session.onBattery() && session.locked());

        Q_EMIT locker.ActiveChanged(false);
        QDBusMessage changed = QDBusMessage::createSignal(u"/org/freedesktop/UPower"_s, u"org.freedesktop.DBus.Properties"_s, u"PropertiesChanged"_s);
        changed << u"org.freedesktop.UPower"_s << QVariantMap{{u"OnBattery"_s, false}} << QStringList();
        QVERIFY(bus.send(changed));
        QTRY_VERIFY(!session.onBattery() && !session.locked());
    }
};

QTEST_GUILESS_MAIN(Test)
#include "tst_session.moc"
