#ifndef PLAYLISTMODEL_H
#define PLAYLISTMODEL_H

#include <QAbstractListModel>
#include "core/player/PlaylistManager.h"

class PlaylistModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles { NameRole = Qt::UserRole + 1, SongCountRole, TypeRole };
    
    explicit PlaylistModel(QObject *parent = nullptr);
    
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    
    void setPlaylists(const QList<Playlist*> &playlists);

private:
    QList<Playlist*> m_playlists;
};

#endif
