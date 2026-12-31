// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QAbstractListModel>
#include <QFileSystemWatcher>
#include <QQmlEngine>
#include <QThread>
#include <QTimer>
#include <atomic>

struct Picture {
    QString path;
    qint64 changed = 0; // seconds
};

/// Lists a folder on a thread of its own, and again when something in it changes.
class Scanner : public QObject
{
    Q_OBJECT
public:
    Scanner();
    void scan(const QString &folder, int request);
    std::atomic<int> wanted = 0; // the last request: the others stop

Q_SIGNALS:
    void scanned(int request, const QList<Picture> &pictures);

private:
    void rescan();

    QString m_folder;
    int m_request = 0;
    bool m_there = false; // at the last look
    QFileSystemWatcher m_watcher;
    QTimer m_again;
};

/// The pictures and videos of one folder and the folders in it, by name. Links to folders are not followed.
class Pictures : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString folder READ folder WRITE setFolder NOTIFY folderChanged)
    Q_PROPERTY(int count READ count NOTIFY listed)
    Q_PROPERTY(bool videos READ videos NOTIFY listed) // whether there are any
    Q_PROPERTY(bool loading READ loading NOTIFY listed)
public:
    enum Role {
        PathRole = Qt::UserRole,
        NameRole,
        ThumbnailRole,
        VideoRole
    };

    explicit Pictures(QObject *parent = nullptr);
    ~Pictures() override;

    QString folder() const
    {
        return m_folder;
    }
    void setFolder(const QString &folder);
    int count() const
    {
        return m_pictures.size();
    }
    bool videos() const;
    bool loading() const
    {
        return m_loading;
    }
    const QList<Picture> &all() const
    {
        return m_pictures;
    }
    int indexOf(const QString &path) const;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void folderChanged();
    void listed();

private:
    void take(int request, const QList<Picture> &found);

    QString m_folder;
    QList<Picture> m_pictures;
    bool m_loading = false;
    QThread m_thread;
    Scanner *const m_scanner;
};
