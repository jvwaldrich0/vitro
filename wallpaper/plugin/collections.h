// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <KSharedConfig>
#include <QAbstractListModel>
#include <QQmlEngine>
#include <QUrl>

/// The folders the user added, by name, the same for every screen. The folders themselves are never touched.
class Collections : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
public:
    enum Role {
        FolderRole = Qt::UserRole,
        NameRole
    };

    explicit Collections(QObject *parent = nullptr);

    Q_INVOKABLE int add(const QUrl &folder); // returns its row, -1 when it is not a local folder
    Q_INVOKABLE void rename(int row, const QString &name);
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE int indexOf(const QString &folder) const;
    Q_INVOKABLE QString folder(int row) const;
    Q_INVOKABLE QString name(int row) const;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void countChanged();

private:
    struct Collection {
        QString folder, name;
    };
    void load();
    void save();

    KSharedConfig::Ptr m_config;
    QList<Collection> m_collections;
};
