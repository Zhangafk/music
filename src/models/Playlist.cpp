#include "Playlist.h"

PlaylistData::PlaylistData(QObject *parent) : QObject(parent) {}
QString PlaylistData::playlistId() const { return m_playlistId; }
QString PlaylistData::name() const { return m_name; }
void PlaylistData::setName(const QString &n) { if (m_name != n) { m_name = n; emit nameChanged(); } }
int PlaylistData::type() const { return m_type; }
void PlaylistData::setType(int t) { if (m_type != t) { m_type = t; emit typeChanged(); } }
int PlaylistData::songCount() const { return m_items.size(); }

Playlist PlaylistData::toCorePlaylist() const {
    Playlist p;
    p.playlistId = m_playlistId;
    p.name = m_name;
    p.type = static_cast<PlaylistType>(m_type);
    p.items = m_items;
    return p;
}
