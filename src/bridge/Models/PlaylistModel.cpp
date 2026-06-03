#include "PlaylistModel.h"

PlaylistModel::PlaylistModel(QObject *parent)
    : QAbstractListModel(parent) {}

int PlaylistModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : m_playlists.size();
}

QVariant PlaylistModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_playlists.size()) return QVariant();
    
    const Playlist *p = m_playlists[index.row()];
    switch (role) {
        case NameRole: return p->name;
        case SongCountRole: return p->items.size();
        case TypeRole: return static_cast<int>(p->type);
        default: return QVariant();
    }
}

QHash<int, QByteArray> PlaylistModel::roleNames() const {
    QHash<int, QByteArray> roles;
    roles[NameRole] = "name";
    roles[SongCountRole] = "songCount";
    roles[TypeRole] = "type";
    return roles;
}

void PlaylistModel::setPlaylists(const QList<Playlist*> &playlists) {
    beginResetModel();
    m_playlists = playlists;
    endResetModel();
}
