#include "SongListModel.h"

SongListModel::SongListModel(QObject *parent)
    : QAbstractListModel(parent) {}

int SongListModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : m_songs.size();
}

QVariant SongListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_songs.size()) return QVariant();

    const MusicItem &song = m_songs[index.row()];
    switch (role) {
        case TitleRole: return song.title();
        case ArtistRole: return song.artist();
        case DurationRole: return song.durationSeconds();
        case GenreRole: return song.genre();
        default: return QVariant();
    }
}

QHash<int, QByteArray> SongListModel::roleNames() const {
    QHash<int, QByteArray> roles;
    roles[TitleRole] = "title";
    roles[ArtistRole] = "artist";
    roles[DurationRole] = "duration";
    roles[GenreRole] = "genre";
    return roles;
}

void SongListModel::setSongs(const QList<MusicItem> &songs) {
    beginResetModel();
    m_songs = songs;
    endResetModel();
}
