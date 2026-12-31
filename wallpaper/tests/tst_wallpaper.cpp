// SPDX-License-Identifier: GPL-3.0-or-later
// The background work of the wallpaper, on pictures made here in temporary folders.
#include "collections.h"
#include "decode.h"
#include "renderer.h"
#include "shrink.h"
#include "slideshow.h"

#include <QAbstractItemModelTester>
#include <QBuffer>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QImageReader>
#include <QLibraryInfo>
#include <QPainter>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class Test : public QObject
{
    Q_OBJECT

    // new for each test, together with everything it writes
    std::unique_ptr<QTemporaryDir> m_home, m_folder;

    QString path(const QString &name) const
    {
        return m_folder->filePath(name);
    }

    /// Left half red, right half blue, with a white square in the very middle.
    QString draw(const QString &name, QSize size = {64, 40}) const
    {
        QImage image(size, QImage::Format_RGB32);
        image.fill(Qt::red);
        QPainter painter(&image);
        painter.fillRect(size.width() / 2, 0, size.width(), size.height(), Qt::blue);
        painter.fillRect(size.width() / 2 - 5, size.height() / 2 - 5, 10, 10, Qt::white);
        painter.end();
        QDir().mkpath(QFileInfo(path(name)).path());
        if (!image.save(path(name))) {
            qFatal("cannot write %s", qPrintable(path(name)));
        }
        return path(name);
    }

    QString scribble(const QString &name, const QByteArray &text = "\x89PNG\r\n\x1a\n this is not a picture") const
    {
        QFile file(path(name));
        if (!file.open(QIODevice::WriteOnly)) {
            qFatal("cannot write %s", qPrintable(name));
        }
        file.write(text);
        return path(name);
    }

    static QStringList names(const Pictures &pictures)
    {
        QStringList found;
        for (int i = 0; i < pictures.count(); ++i) {
            found.append(pictures.index(i).data(Pictures::NameRole).toString());
        }
        return found;
    }

    static bool similar(QRgb a, QRgb b)
    {
        return qAbs(qRed(a) - qRed(b)) < 40 && qAbs(qGreen(a) - qGreen(b)) < 40 && qAbs(qBlue(a) - qBlue(b)) < 40;
    }

private Q_SLOTS:
    void init()
    {
        m_home = std::make_unique<QTemporaryDir>();
        m_folder = std::make_unique<QTemporaryDir>();
        if (!m_home->isValid() || !m_folder->isValid()) {
            qFatal("no temporary folders");
        }
        for (const char *name : {"HOME", "XDG_CACHE_HOME", "XDG_CONFIG_HOME", "XDG_RUNTIME_DIR"}) {
            qputenv(name, QFile::encodeName(m_home->path()));
        }
    }

    void listsPicturesByName()
    {
        draw(u"10.png"_s);
        draw(u"2.jpg"_s);
        draw(u"b/A.png"_s);
        draw(u".hidden.png"_s);
        draw(u".git/x.png"_s);
        draw(u"é #%1?.png"_s);
        QVERIFY(QFile::link(path(u"b"_s), path(u"loop"_s)));
        scribble(u"notes.txt"_s);
        scribble(u"empty.png"_s, {});

        Pictures pictures;
        const QAbstractItemModelTester tester(&pictures);
        pictures.setFolder(m_folder->path());
        QVERIFY(pictures.loading());
        QTRY_VERIFY(!pictures.loading());
        QStringList found = names(pictures);
        QVERIFY(found.indexOf(u"2.jpg"_s) < found.indexOf(u"10.png"_s));
        found.sort();
        QCOMPARE(found, QStringList({u"10.png"_s, u"2.jpg"_s, u"A.png"_s, u"é #%1?.png"_s}));

        pictures.setFolder({});
        QCOMPARE(pictures.count(), 0);
        QVERIFY(!pictures.loading());
    }

    void listsVideosWhenTheyCanPlay()
    {
        draw(u"a.png"_s);
        scribble(u"b.mp4"_s);
        Pictures pictures;
        pictures.setFolder(m_folder->path());
        QTRY_VERIFY(!pictures.loading());
        const bool possible = QFileInfo::exists(QLibraryInfo::path(QLibraryInfo::QmlImportsPath) + "/QtMultimedia"_L1);
        QCOMPARE(pictures.count(), possible ? 2 : 1);
        QCOMPARE(pictures.videos(), possible);
        QCOMPARE(pictures.index(0).data(Pictures::VideoRole).toBool(), false);
    }

    void noticesChanges()
    {
        for (int i = 0; i < 10; ++i) {
            draw(u"%1.png"_s.arg(i));
        }
        Pictures pictures;
        const QAbstractItemModelTester tester(&pictures);
        pictures.setFolder(m_folder->path());
        QTRY_COMPARE(pictures.count(), 10);
        const QSignalSpy reset(&pictures, &QAbstractItemModel::modelReset);

        for (const auto &name : {u"0.png"_s, u"4.png"_s, u"5.png"_s}) {
            QVERIFY(QFile::remove(path(name)));
        }
        draw(u"3b.png"_s);
        draw(u"new/11.png"_s);
        QTRY_VERIFY_WITH_TIMEOUT(names(pictures).contains(u"11.png"_s), 10000);
        QTRY_VERIFY_WITH_TIMEOUT(!names(pictures).contains(u"5.png"_s), 10000);
        QCOMPARE(pictures.count(), 9);
        draw(u"new/12.png"_s); // in a folder that was not there at first
        QTRY_COMPARE_WITH_TIMEOUT(pictures.count(), 10, 10000);
        QCOMPARE(reset.count(), 0);

        // the whole folder goes away, and comes back; not while it is still looked at because the files are new
        QTest::qWait(5000);
        const QString away = m_folder->path() + "-away"_L1;
        QVERIFY(QDir().rename(m_folder->path(), away));
        QTRY_COMPARE_WITH_TIMEOUT(pictures.count(), 0, 10000);
        QVERIFY(QDir().rename(away, m_folder->path()));
        QTRY_COMPARE_WITH_TIMEOUT(pictures.count(), 10, 10000);
    }

    void onlyTheLastFolderCounts()
    {
        const QString first = draw(u"a/0.png"_s);
        for (int i = 1; i < 300; ++i) {
            QVERIFY(QFile::copy(first, path(u"a/%1.png"_s.arg(i))));
        }
        draw(u"b/only.png"_s);
        Pictures pictures;
        for (int i = 0; i < 20; ++i) {
            pictures.setFolder(path(u"a"_s));
            pictures.setFolder(path(u"b"_s));
        }
        QTRY_VERIFY(!pictures.loading());
        QCOMPARE(names(pictures), QStringList(u"only.png"_s));
        pictures.setFolder(path(u"a"_s)); // and the list goes away while reading
    }

    void coversTheScreen_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QSize>("size");
        for (const char *format : {"png", "jpg", "bmp", "tif"}) {
            const QString name = u"a."_s + QLatin1StringView(format);
            QTest::addRow("%s, larger and wider", format) << name << QSize(1600, 400);
            QTest::addRow("%s, larger and taller", format) << name << QSize(400, 1600);
            QTest::addRow("%s, smaller", format) << name << QSize(60, 20);
            QTest::addRow("%s, the same", format) << name << QSize(320, 200);
        }
    }

    void coversTheScreen()
    {
        QFETCH(QString, name);
        QFETCH(QSize, size);
        const QSize screen(320, 200);
        const QString file = draw(name, size);

        const QImage filled = Decode::screen(file, screen, Decode::Fill);
        QCOMPARE(filled.size(), screen);
        QVERIFY(similar(filled.pixel(2, 2), qRgb(255, 0, 0)));
        QVERIFY(similar(filled.pixel(317, 197), qRgb(0, 0, 255)));
        QVERIFY(similar(filled.pixel(160, 100), qRgb(255, 255, 255)));

        const QImage fitted = Decode::screen(file, screen, Decode::Fit);
        QCOMPARE(fitted.size(), screen);
        const int wider = size.width() * screen.height() - size.height() * screen.width();
        QCOMPARE(similar(fitted.pixel(80, 2), qRgb(0, 0, 0)), wider != 0);
        QCOMPARE(similar(fitted.pixel(2, 100), qRgb(0, 0, 0)), wider < 0);
        QVERIFY(similar(fitted.pixel(wider < 0 ? 145 : 100, 100), qRgb(255, 0, 0)));

        const QImage centred = Decode::screen(file, screen, Decode::Centre);
        QCOMPARE(centred.size(), screen);
        QVERIFY(similar(centred.pixel(160, 100), qRgb(255, 255, 255)));
        QCOMPARE(similar(centred.pixel(2, 100), qRgb(0, 0, 0)), size.width() < screen.width());
    }

    void turnsPicturesOfCameras()
    {
        // red on the left in the file, on top when turned a quarter clockwise (6)
        QImage image(400, 200, QImage::Format_RGB32);
        image.fill(Qt::blue);
        QPainter(&image).fillRect(0, 0, 200, 200, Qt::red);
        QByteArray jpeg;
        QBuffer buffer(&jpeg);
        QVERIFY(buffer.open(QIODevice::WriteOnly) && image.save(&buffer, "jpg"));
        jpeg.insert(2, QByteArray::fromHex("ffe100224578696600004d4d002a00000008000101120003000000010006000000000000"));
        const QString file = scribble(u"turned.jpg"_s, jpeg);
        QCOMPARE(QImageReader(file).transformation(), QImageIOHandler::TransformationRotate90);

        for (const auto mode : {Decode::Fill, Decode::Fit}) {
            const QImage screen = Decode::screen(file, {50, 100}, mode);
            QVERIFY(similar(screen.pixel(25, 5), qRgb(255, 0, 0)));
            QVERIFY(similar(screen.pixel(25, 95), qRgb(0, 0, 255)));
        }
        QVERIFY(similar(Decode::thumbnail(file, 1, {50, 100}).pixel(25, 5), qRgb(255, 0, 0)));
    }

    void keepsThumbnailsWhereAllLookForThem()
    {
        const QString file = draw(u"a b é#.png"_s, {2000, 1000});
        const QImage thumbnail = Decode::thumbnail(file, 1234, {200, 125});
        QCOMPARE(thumbnail.size(), QSize(200, 125));
        QVERIFY(similar(thumbnail.pixel(10, 62), qRgb(255, 0, 0)));

        const QByteArray uri = "file://" + QUrl::toPercentEncoding(file, "/");
        const QString name = QString::fromLatin1(QCryptographicHash::hash(uri, QCryptographicHash::Md5).toHex());
        const QString saved = m_home->filePath(u"thumbnails/large/%1.png"_s.arg(name));
        const QImage kept(saved);
        QCOMPARE(kept.size(), QSize(256, 128));
        QCOMPARE(kept.text(u"Thumb::URI"_s).toLatin1(), uri);
        QCOMPARE(kept.text(u"Thumb::MTime"_s), u"1234"_s);
        QCOMPARE(QFile::permissions(saved) & 0x0077, QFile::Permissions());

        // it is used from there, until the picture changes
        QImage other(256, 128, QImage::Format_RGB32);
        other.fill(Qt::green);
        other.setText(u"Thumb::URI"_s, QString::fromLatin1(uri));
        other.setText(u"Thumb::MTime"_s, u"1234"_s);
        QVERIFY(other.save(saved));
        QCOMPARE(Decode::thumbnail(file, 1234, {200, 125}).pixel(5, 5), qRgb(0, 255, 0));
        QVERIFY(similar(Decode::thumbnail(file, 1235, {200, 125}).pixel(5, 5), qRgb(255, 0, 0)));

        // small ones are not worth a file
        Decode::thumbnail(draw(u"small.png"_s), 1, {600, 400});
        QCOMPARE(QDir(m_home->filePath(u"thumbnails"_s)).entryList(QDir::Dirs | QDir::NoDotAndDotDot), QStringList(u"large"_s));
    }

    void shrinksWithoutChangingThePicture_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QImage::Format>("format");
        QTest::newRow("png") << u"a.png"_s << QImage::Format_RGB32;
        QTest::newRow("png, transparent") << u"a.png"_s << QImage::Format_ARGB32;
        QTest::newRow("png, palette") << u"a.png"_s << QImage::Format_Indexed8;
        QTest::newRow("png, 16 bits") << u"a.png"_s << QImage::Format_RGBA64;
        QTest::newRow("png, grey") << u"a.png"_s << QImage::Format_Grayscale8;
        QTest::newRow("webp") << u"a.webp"_s << QImage::Format_RGB32;
        QTest::newRow("webp, transparent") << u"a.webp"_s << QImage::Format_ARGB32;
    }

    void shrinksWithoutChangingThePicture()
    {
        QFETCH(QString, name);
        QFETCH(QImage::Format, format);
        if (!Decode::isPicture(name)) {
            QSKIP("Qt cannot read this format here");
        }
        QImage image = QImage(draw(u"whole.png"_s, {1111, 703})).convertToFormat(QImage::Format_ARGB32);
        if (image.fill(Qt::transparent); format == QImage::Format_ARGB32) {
            QPainter(&image).fillRect(0, 0, 555, 703, Qt::red);
        } else {
            image = QImage(path(u"whole.png"_s)).convertToFormat(format);
        }
        QVERIFY(image.save(path(name)));
        const QSize size(97, 61);
        const QImage small = shrunk(path(name), QFileInfo(name).suffix().toLatin1(), size);
        QCOMPARE(small.size(), size);
        const QImage expected = image.convertToFormat(QImage::Format_ARGB32_Premultiplied).scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        for (const QPoint at : {QPoint(2, 2), QPoint(40, 58), QPoint(44, 30), QPoint(60, 5), QPoint(95, 59)}) {
            QVERIFY(similar(small.pixel(at), expected.pixel(at)));
            QVERIFY(qAbs(qAlpha(small.pixel(at)) - qAlpha(expected.pixel(at))) < 40);
        }

        // cut short
        QFile file(path(name));
        QVERIFY(file.resize(file.size() / 2));
        QVERIFY(shrunk(path(name), QFileInfo(name).suffix().toLatin1(), size).isNull());
    }

    void refusesBrokenFiles()
    {
        const QString file = scribble(u"broken.png"_s);
        for (const auto mode : {Decode::Fill, Decode::Fit, Decode::Centre}) {
            QVERIFY(Decode::screen(file, {100, 100}, mode).isNull());
            QVERIFY(Decode::screen(path(u"missing.png"_s), {100, 100}, mode).isNull());
        }
        QVERIFY(Decode::thumbnail(file, 1, {100, 100}).isNull());
        QVERIFY(!QFile::exists(m_home->filePath(u"thumbnails"_s)));
    }

    void cancelsWhatIsNoLongerWanted()
    {
        const QString file = draw(u"large.png"_s, {3000, 2000});
        Provider provider;
        std::vector<std::unique_ptr<QQuickImageResponse>> responses;
        int finished = 0;
        for (int i = 0; i < 200; ++i) {
            const QString id = Renderer::thumbnail(file, i).path().sliced(1);
            responses.emplace_back(provider.requestImageResponse(id, {200, 125}));
            connect(
                responses.back().get(),
                &QQuickImageResponse::finished,
                this,
                [&finished] {
                    ++finished;
                },
                Qt::QueuedConnection);
        }
        for (const auto &response : responses) {
            response->cancel();
        }
        QTRY_COMPARE_WITH_TIMEOUT(finished, 200, 1500); // decoding all of them takes far longer
    }

    void slidesInOrder()
    {
        for (int i = 0; i < 4; ++i) {
            draw(u"%1.png"_s.arg(i));
        }
        const auto ago = [](int seconds) {
            return double(QDateTime::currentSecsSinceEpoch() - seconds);
        };
        Pictures pictures;
        Slideshow slideshow;
        slideshow.setPictures(&pictures);
        slideshow.resume(path(u"2.png"_s), ago(60));
        pictures.setFolder(m_folder->path());
        QTRY_COMPARE(pictures.count(), 4);
        QCOMPARE(slideshow.current(), path(u"2.png"_s)); // not due yet
        slideshow.next();
        QCOMPARE(slideshow.current(), path(u"3.png"_s));
        slideshow.next();
        QCOMPARE(slideshow.current(), path(u"0.png"_s));

        slideshow.resume(path(u"1.png"_s), ago(601)); // due since the last session
        QCOMPARE(slideshow.current(), path(u"2.png"_s));
        slideshow.setInterval(1);
        QTRY_COMPARE_WITH_TIMEOUT(slideshow.current(), path(u"3.png"_s), 4000);
        slideshow.setInterval(600);

        const QString gone = slideshow.current();
        QVERIFY(QFile::remove(gone));
        QTRY_COMPARE_WITH_TIMEOUT(pictures.count(), 3, 10000);
        const QString now = slideshow.current();
        QVERIFY(now != gone);
        pictures.setFolder({});
        slideshow.next();
        QCOMPARE(slideshow.current(), now); // what is on screen stays
    }

    void shufflesWithoutRepeating()
    {
        for (int i = 0; i < 12; ++i) {
            draw(u"%1.png"_s.arg(i));
        }
        Pictures pictures;
        Slideshow slideshow;
        slideshow.setShuffle(true);
        slideshow.setPictures(&pictures);
        pictures.setFolder(m_folder->path());
        QTRY_VERIFY(!slideshow.current().isEmpty());
        QSet<QString> seen{slideshow.current()};
        for (int i = 0; i < 11; ++i) {
            slideshow.next();
            seen.insert(slideshow.current());
        }
        QCOMPARE(seen.size(), 12);
        for (int i = 0; i < 50; ++i) {
            const QString last = slideshow.current();
            slideshow.next();
            QVERIFY(slideshow.current() != last);
        }
    }

    void passesOverBrokenFiles()
    {
        for (int i = 1; i < 4; ++i) {
            scribble(u"%1.png"_s.arg(i));
        }
        Pictures pictures;
        Slideshow slideshow;
        int tried = 0;
        // as the wallpaper does it
        connect(&slideshow, &Slideshow::currentChanged, this, [&] {
            ++tried;
            if (Decode::screen(slideshow.current(), {10, 10}, Decode::Fill).isNull()) {
                QMetaObject::invokeMethod(&slideshow, &Slideshow::skip, Qt::QueuedConnection);
            } else {
                slideshow.shown();
            }
        });
        slideshow.setPictures(&pictures);
        pictures.setFolder(m_folder->path());
        QTest::qWait(500);
        QCOMPARE(tried, 3); // and then it rests
        draw(u"4.png"_s);
        QTRY_COMPARE_WITH_TIMEOUT(pictures.count(), 4, 10000);
        for (int i = 0; i < 2; ++i) {
            slideshow.next();
            QTRY_COMPARE(slideshow.current(), path(u"4.png"_s));
        }
    }

    void keepsCollections()
    {
        draw(u"b/1.png"_s);
        draw(u"a [x]=y/1.png"_s);
        {
            Collections collections;
            const QAbstractItemModelTester tester(&collections);
            QCOMPARE(collections.add(QUrl(u"https://example.org/"_s)), -1);
            QCOMPARE(collections.add(QUrl::fromLocalFile(path(u"b/1.png"_s))), -1);
            QCOMPARE(collections.add(QUrl::fromLocalFile(path(u"b"_s))), 0);
            QCOMPARE(collections.add(QUrl::fromLocalFile(path(u"a [x]=y/"_s))), 0);
            QCOMPARE(collections.add(QUrl::fromLocalFile(path(u"b"_s))), 1);
            QCOMPARE(collections.rowCount(), 2);
            collections.rename(0, u" zebras "_s);
            collections.rename(0, u"  "_s);
        }
        Collections collections;
        QCOMPARE(collections.name(0), u"b"_s);
        QCOMPARE(collections.name(1), u"zebras"_s);
        QCOMPARE(collections.folder(1), path(u"a [x]=y"_s));
        collections.remove(1);
        collections.remove(0);
        collections.remove(0);
        QCOMPARE(collections.rowCount(), 0);
        QVERIFY(QFile::exists(path(u"b/1.png"_s))); // only the list changes
    }

    void tellsTheLookOnlyWhenAsked()
    {
        const QString note = m_home->filePath(u"waldrich-wallpaper"_s);
        Renderer::shown(u"/a.png"_s);
        QVERIFY(!QFile::exists(note));
        const QString units = m_home->filePath(u"systemd/user"_s);
        QVERIFY(QDir().mkpath(units));
        QVERIFY(QFile::link(u"/nowhere"_s, units + "/waldrich-look-wallpaper.path"_L1));
        Renderer::shown(u"/a.png"_s);
        QVERIFY(QFile::exists(note));
    }
};

QTEST_GUILESS_MAIN(Test)
#include "tst_wallpaper.moc"
