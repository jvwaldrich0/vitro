// SPDX-License-Identifier: GPL-3.0-or-later
#include "pictures.h"

#include "decode.h"
#include "renderer.h"

#include <QCollator>
#include <QDateTime>
#include <QDirIterator>
#include <QTimeZone>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Scanner::Scanner()
    : m_watcher(this)
    , m_again(this)
{
    m_again.setSingleShot(true);
    connect(&m_again, &QTimer::timeout, this, &Scanner::rescan);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &folder) {
        if (m_there && folder == QFileInfo(m_folder).path() && QFileInfo(m_folder).isDir()) {
            return; // about something else next to it
        }
        if (!m_again.isActive()) { // once a second while many files arrive
            m_again.start(1s);
        }
    });
}

void Scanner::scan(const QString &folder, int request)
{
    if (request != wanted) {
        return;
    }
    m_folder = folder;
    m_request = request;
    m_again.stop();
    if (const QStringList old = m_watcher.directories(); !old.isEmpty()) {
        m_watcher.removePaths(old);
    }
    if (!folder.isEmpty()) {
        rescan();
    }
}

void Scanner::rescan()
{
    // each watched folder costs the kernel some memory, and the number is limited for the whole user
    constexpr int watched = 1000;
    QStringList folders;
    QString there = m_folder;
    while (!QFileInfo(there).isDir() && there != "/"_L1) { // removed, or not mounted yet
        there = QFileInfo(there).path();
    }
    folders.append(there);
    m_there = there == m_folder;
    if (m_there && there != "/"_L1) {
        folders.append(QFileInfo(there).path()); // a folder does not tell that it was renamed itself, the one around it does
    }

    struct Entry {
        Picture picture;
        QCollatorSortKey key;
    };
    const QLocale locale = QLocale::system().collation();
    QCollator collator(locale == QLocale::c() ? QLocale(QLocale::English) : locale); // the C one cannot count
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::vector<Entry> entries;
    qint64 newest = 0;
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    if (m_there) {
        QDirIterator it(m_folder, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Readable, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            if (m_request != wanted) {
                return;
            }
            const QFileInfo info = it.nextFileInfo();
            if (info.isDir()) {
                if (!info.isSymLink() && folders.size() < watched) {
                    folders.append(info.filePath());
                }
            } else if ((Decode::isPicture(info.fileName()) || Decode::isVideo(info.fileName())) && info.size() > 0) {
                const qint64 changed = info.lastModified(QTimeZone::UTC).toSecsSinceEpoch();
                newest = changed <= now ? qMax(newest, changed) : newest;
                entries.push_back({{info.filePath(), changed}, collator.sortKey(info.filePath().sliced(m_folder.size()))});
            }
        }
    }
    std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
        const int order = a.key.compare(b.key);
        return order ? order < 0 : a.picture.path < b.picture.path;
    });
    QList<Picture> pictures;
    pictures.reserve(entries.size());
    for (Entry &entry : entries) {
        pictures.append(std::move(entry.picture));
    }

    const QStringList old = m_watcher.directories();
    const QSet<QString> before(old.begin(), old.end()), after(folders.begin(), folders.end());
    if (const QStringList gone = (before - after).values(); !gone.isEmpty()) {
        m_watcher.removePaths(gone);
    }
    if (const QStringList added = (after - before).values(); !added.isEmpty()) {
        m_watcher.addPaths(added);
    }
    if (now - newest < 3 && !m_again.isActive()) { // maybe still being written, which the folder does not tell
        m_again.start(3s);
    }
    Q_EMIT scanned(m_request, pictures);
}

Pictures::Pictures(QObject *parent)
    : QAbstractListModel(parent)
    , m_scanner(new Scanner)
{
    m_scanner->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_scanner, &QObject::deleteLater);
    connect(m_scanner, &Scanner::scanned, this, &Pictures::take);
    m_thread.setObjectName("wallpaper list"_L1);
}

Pictures::~Pictures()
{
    ++m_scanner->wanted;
    m_thread.quit();
    m_thread.wait();
    if (!m_thread.isFinished()) { // never started
        delete m_scanner;
    }
}

void Pictures::setFolder(const QString &folder)
{
    if (folder == m_folder) {
        return;
    }
    beginResetModel();
    m_folder = folder;
    m_pictures.clear();
    m_loading = !folder.isEmpty();
    endResetModel();
    if (!m_thread.isRunning()) {
        m_thread.start(QThread::LowPriority);
    }
    const int request = ++m_scanner->wanted;
    QMetaObject::invokeMethod(m_scanner, [scanner = m_scanner, folder, request] {
        scanner->scan(folder, request);
    });
    Q_EMIT folderChanged();
    Q_EMIT listed();
}

void Pictures::take(int request, const QList<Picture> &found)
{
    if (request != m_scanner->wanted) {
        return;
    }
    // only what differs, so that a view keeps its place
    QSet<QString> there;
    there.reserve(found.size());
    for (const Picture &picture : found) {
        there.insert(picture.path);
    }
    for (int last = m_pictures.size() - 1; last >= 0; --last) {
        if (there.contains(m_pictures[last].path)) {
            continue;
        }
        int first = last;
        while (first > 0 && !there.contains(m_pictures[first - 1].path)) {
            --first;
        }
        beginRemoveRows({}, first, last);
        m_pictures.remove(first, last - first + 1);
        endRemoveRows();
        last = first;
    }
    for (int at = 0; at < found.size(); ++at) {
        if (at < m_pictures.size() && m_pictures[at].path == found[at].path) {
            if (m_pictures[at].changed != found[at].changed) {
                m_pictures[at].changed = found[at].changed;
                Q_EMIT dataChanged(index(at), index(at), {ThumbnailRole});
            }
            continue;
        }
        int end = at + 1;
        while (end < found.size() && (at == m_pictures.size() || found[end].path != m_pictures[at].path)) {
            ++end;
        }
        beginInsertRows({}, at, end - 1);
        m_pictures.insert(at, end - at, {});
        std::copy(found.begin() + at, found.begin() + end, m_pictures.begin() + at);
        endInsertRows();
        at = end - 1;
    }
    m_loading = false;
    Q_EMIT listed();
}

int Pictures::indexOf(const QString &path) const
{
    for (int i = 0; i < m_pictures.size(); ++i) {
        if (m_pictures[i].path == path) {
            return i;
        }
    }
    return -1;
}

bool Pictures::videos() const
{
    return std::any_of(m_pictures.begin(), m_pictures.end(), [](const Picture &picture) {
        return Decode::isVideo(picture.path);
    });
}

int Pictures::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_pictures.size();
}

QVariant Pictures::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const Picture &picture = m_pictures[index.row()];
    switch (role) {
    case PathRole:
        return picture.path;
    case NameRole:
        return picture.path.sliced(picture.path.lastIndexOf(u'/') + 1);
    case ThumbnailRole:
        return Renderer::thumbnail(picture.path, picture.changed);
    case VideoRole:
        return Decode::isVideo(picture.path);
    }
    return {};
}

QHash<int, QByteArray> Pictures::roleNames() const
{
    return {{PathRole, "path"}, {NameRole, "name"}, {ThumbnailRole, "thumbnail"}, {VideoRole, "video"}};
}
