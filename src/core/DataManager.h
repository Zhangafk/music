#ifndef DATAMANAGER_H
#define DATAMANAGER_H

#include <QObject>
#include <QList>
#include "../models/MusicItem.h"
#include "../models/UserPreferences.h"

class DataManager : public QObject
{
    Q_OBJECT

public:
    explicit DataManager(QObject *parent = nullptr);

    bool initialize();
    bool isInitialized() const;

    QList<MusicItem> musicLibrary() const;
    void setMusicLibrary(const QList<MusicItem> &songs);

    UserPreferences userPreferences() const;
    void setUserPreferences(const UserPreferences &prefs);

    void addSong(const MusicItem &song);
    void removeSong(const QString &id);
    void updateSong(const MusicItem &song);
    MusicItem* findSongById(const QString &id);
    void clearMusicLibrary();

    void updateUserPreference(const QString &genre, double weight);
    void incrementRatingCount();

    bool saveMusicLibrary();
    bool loadMusicLibrary();
    bool saveUserPreferences();
    bool loadUserPreferences();
    bool saveAll();
    bool loadAll();

signals:
    void musicLibraryChanged();
    void userPreferencesChanged();
    void errorOccurred(const QString &message);

private:
    QList<MusicItem> m_musicLibrary;
    UserPreferences m_userPreferences;
    bool m_initialized = false;
    QString m_musicLibraryPath;
    QString m_userPrefsPath;
};

#endif // DATAMANAGER_H
