// SPDX-License-Identifier: GPL-3.0-or-later
#include "collections.h"

#include <KConfigGroup>
#include <QDir>

using namespace Qt::StringLiterals;

Collections::Collections(QObject *parent)
    : QAbstractListModel(parent)
    , m_config(KSharedConfig::openConfig(u"waldrich-wallpaperrc"_s, KConfig::SimpleConfig))
{
    m_config->reparseConfiguration();
    load();
}

void Collections::load()
{
    beginResetModel();
    m_collections.clear();
    const QMap<QString, QString> entries = m_config->group(u"Collections"_s).entryMap();
    for (const auto &[folder, name] : entries.asKeyValueRange()) {
        m_collections.append({folder, name});
    }
    std::stable_sort(m_collections.begin(), m_collections.end(), [](const Collection &a, const Collection &b) {
        return a.name.localeAwareCompare(b.name) < 0;
    });
    endResetModel();
    Q_EMIT countChanged();
}

void Collections::save()
{
    m_config->syncNow();
    load();
}

int Collections::add(const QUrl &url)
{
    const QString folder = QDir::cleanPath(url.toLocalFile());
    if (!url.isLocalFile() || !QFileInfo(folder).isDir()) {
        return -1;
    }
    if (const int row = indexOf(folder); row >= 0) {
        return row;
    }
    const QString name = QFileInfo(folder).fileName();
    m_config->group(u"Collections"_s).writeEntry(folder, name.isEmpty() ? folder : name);
    save();
    return indexOf(folder);
}

void Collections::rename(int row, const QString &name)
{
    if (row >= 0 && row < m_collections.size() && !name.trimmed().isEmpty()) {
        m_config->group(u"Collections"_s).writeEntry(m_collections[row].folder, name.trimmed());
        save();
    }
}

void Collections::remove(int row)
{
    if (row >= 0 && row < m_collections.size()) {
        m_config->group(u"Collections"_s).deleteEntry(m_collections[row].folder);
        save();
    }
}

int Collections::indexOf(const QString &folder) const
{
    for (int i = 0; i < m_collections.size(); ++i) {
        if (m_collections[i].folder == folder) {
            return i;
        }
    }
    return -1;
}

QString Collections::folder(int row) const
{
    return row >= 0 && row < m_collections.size() ? m_collections[row].folder : QString();
}

QString Collections::name(int row) const
{
    return row >= 0 && row < m_collections.size() ? m_collections[row].name : QString();
}

int Collections::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_collections.size();
}

QVariant Collections::data(const QModelIndex &index, int role) const
{
    return role == FolderRole ? folder(index.row()) : role == NameRole ? name(index.row()) : QVariant();
}

QHash<int, QByteArray> Collections::roleNames() const
{
    return {{FolderRole, "folder"}, {NameRole, "name"}};
}
