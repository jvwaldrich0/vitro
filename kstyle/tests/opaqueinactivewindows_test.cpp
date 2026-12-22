/*
 * Unit tests for OpaqueInactiveWindows
 *
 * Translucent areas keep their configured opacity while their window is
 * active and become fully opaque while it is inactive, only when enabled.
 */

#include <QStandardPaths>
#include <QTest>
#include <QWidget>

#include "vitroopacity.h"

class OpaqueInactiveWindowsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();

    void testDefaultIsOff();
    void testDisabledKeepsOpacity();
    void testInactiveWindowIsOpaque();
    void testActiveWindowKeepsOpacity();
    void testNoWidgetKeepsOpacity();
};

void OpaqueInactiveWindowsTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
}

void OpaqueInactiveWindowsTest::init()
{
    Vitro::StyleConfigData::self()->setDefaults();
}

void OpaqueInactiveWindowsTest::testDefaultIsOff()
{
    QCOMPARE(Vitro::StyleConfigData::opaqueInactiveWindows(), false);
}

void OpaqueInactiveWindowsTest::testDisabledKeepsOpacity()
{
    QWidget window; // never shown, so never active
    QCOMPARE(Vitro::effectiveOpacity(75, &window), 75);
}

void OpaqueInactiveWindowsTest::testInactiveWindowIsOpaque()
{
    Vitro::StyleConfigData::setOpaqueInactiveWindows(true);
    QWidget window;
    QWidget child(&window);
    QCOMPARE(Vitro::effectiveOpacity(75, &window), 100);
    QCOMPARE(Vitro::effectiveOpacity(0, &child), 100);
}

void OpaqueInactiveWindowsTest::testActiveWindowKeepsOpacity()
{
    Vitro::StyleConfigData::setOpaqueInactiveWindows(true);
    QWidget window;
    QWidget child(&window);
    window.show();
    window.activateWindow();
    if (!QTest::qWaitForWindowActive(&window))
        QSKIP("window activation is not supported by this platform");
    QCOMPARE(Vitro::effectiveOpacity(75, &window), 75);
    QCOMPARE(Vitro::effectiveOpacity(75, &child), 75);
}

void OpaqueInactiveWindowsTest::testNoWidgetKeepsOpacity()
{
    Vitro::StyleConfigData::setOpaqueInactiveWindows(true);
    QCOMPARE(Vitro::effectiveOpacity(75, nullptr), 75);
}

QTEST_MAIN(OpaqueInactiveWindowsTest)
#include "opaqueinactivewindows_test.moc"
