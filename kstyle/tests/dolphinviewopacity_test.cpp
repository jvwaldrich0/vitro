/*
 * Unit tests for DolphinViewOpacity configuration
 *
 * Tests the new DolphinViewOpacity setting that controls
 * transparency of Dolphin's main file view area.
 */

#include <QTest>
#include <QTemporaryDir>
#include <QStandardPaths>

#include "vitrostyleconfigdata.h"

class DolphinViewOpacityTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tempDir;

private Q_SLOTS:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();

    // Configuration tests
    void testDefaultValue();
    void testSetAndGetValue();
    void testBoundaryValues();
    void testPersistence();
    void testIndependentFromSidebarOpacity();
};

void DolphinViewOpacityTest::initTestCase()
{
    // Use temporary directory for config files
    QVERIFY(m_tempDir.isValid());
    QStandardPaths::setTestModeEnabled(true);
}

void DolphinViewOpacityTest::cleanupTestCase()
{
    QStandardPaths::setTestModeEnabled(false);
}

void DolphinViewOpacityTest::init()
{
    // Reset to defaults before each test
    Vitro::StyleConfigData::self()->setDefaults();
}

void DolphinViewOpacityTest::cleanup()
{
    // Nothing to clean up
}

void DolphinViewOpacityTest::testDefaultValue()
{
    // The default value should be 100 (fully opaque)
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 100);
}

void DolphinViewOpacityTest::testSetAndGetValue()
{
    // Test setting various valid values
    Vitro::StyleConfigData::setDolphinViewOpacity(50);
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 50);

    Vitro::StyleConfigData::setDolphinViewOpacity(0);
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 0);

    Vitro::StyleConfigData::setDolphinViewOpacity(75);
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 75);

    Vitro::StyleConfigData::setDolphinViewOpacity(100);
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 100);
}

void DolphinViewOpacityTest::testBoundaryValues()
{
    // Test minimum value (0 = fully transparent)
    Vitro::StyleConfigData::setDolphinViewOpacity(0);
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 0);

    // Test maximum value (100 = fully opaque)
    Vitro::StyleConfigData::setDolphinViewOpacity(100);
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 100);

    // Test value at 1 (near minimum)
    Vitro::StyleConfigData::setDolphinViewOpacity(1);
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 1);

    // Test value at 99 (near maximum)
    Vitro::StyleConfigData::setDolphinViewOpacity(99);
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 99);
}

void DolphinViewOpacityTest::testPersistence()
{
    // Set a non-default value
    Vitro::StyleConfigData::setDolphinViewOpacity(42);
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 42);

    // Save configuration
    Vitro::StyleConfigData::self()->save();

    // Reset to defaults
    Vitro::StyleConfigData::self()->setDefaults();
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 100);

    // Reload configuration
    Vitro::StyleConfigData::self()->load();
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 42);
}

void DolphinViewOpacityTest::testIndependentFromSidebarOpacity()
{
    // Set different values for view and sidebar opacity
    Vitro::StyleConfigData::setDolphinViewOpacity(30);
    Vitro::StyleConfigData::setDolphinSidebarOpacity(70);

    // Verify they are independent
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 30);
    QCOMPARE(Vitro::StyleConfigData::dolphinSidebarOpacity(), 70);

    // Change one, verify the other is unaffected
    Vitro::StyleConfigData::setDolphinViewOpacity(50);
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 50);
    QCOMPARE(Vitro::StyleConfigData::dolphinSidebarOpacity(), 70);

    Vitro::StyleConfigData::setDolphinSidebarOpacity(25);
    QCOMPARE(Vitro::StyleConfigData::dolphinViewOpacity(), 50);
    QCOMPARE(Vitro::StyleConfigData::dolphinSidebarOpacity(), 25);
}

QTEST_MAIN(DolphinViewOpacityTest)
#include "dolphinviewopacity_test.moc"
