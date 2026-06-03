#ifndef PLAYLIST_MODEL_H
#define PLAYLIST_MODEL_H

#include <QObject>
#include <QString>
#include <QDateTime>
#include <QColor>
#include "core/player/PlaylistManager.h"

class PlaylistData : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString playlistId READ playlistId CONSTANT)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(int type READ type WRITE setType NOTIFY typeChanged)
    Q_PROPERTY(int songCount READ songCount NOTIFY songCountChanged)
    
public:
    explicit PlaylistData(QObject *parent = nullptr);
    
    QString playlistId() const;
    QString name() const;
    void setName(const QString &name);
    int type() const;
    void setType(int t);
    int songCount() const;
    
    Playlist toCorePlaylist() const;

signals:
    void nameChanged();
    void typeChanged();
    void songCountChanged();

private:
    QString m_playlistId;
    QString m_name;
    int m_type = 0;
    QList<PlaylistItem> m_items;
};

#endif
