#ifndef BEHAVIORTRACKER_H
#define BEHAVIORTRACKER_H

#include <QObject>
#include <QDateTime>
#include <QSettings>
#include <QVariantMap>
#include <QStringList>

class BehaviorTracker : public QObject {
    Q_OBJECT

public:
    explicit BehaviorTracker(QObject *parent = nullptr);

    Q_INVOKABLE void trackPlay(const QString &title, const QString &artist, const QString &filePath = "");
    Q_INVOKABLE void trackSkip(const QString &title, const QString &artist);
    Q_INVOKABLE void trackComplete(const QString &title, const QString &artist, int durationSec);
    Q_INVOKABLE void trackFavorite(const QString &title, const QString &artist, bool isFav);
    Q_INVOKABLE void trackSearch(const QString &keyword);
    Q_INVOKABLE void trackEmotion(const QString &emotion);

    Q_INVOKABLE QVariantMap getStats();
    Q_INVOKABLE QVariantList getRecentHistory(int count = 50) const;
    Q_INVOKABLE QStringList getTopArtists(int count = 5) const;
    Q_INVOKABLE QStringList getTopGenres(int count = 5) const;
    Q_INVOKABLE QStringList getPlayedSongIds() const;
    Q_INVOKABLE QString getActiveTimeSlot() const;
    Q_INVOKABLE int getTotalPlays();
    Q_INVOKABLE QVariantMap getSessionInfo() const;

signals:
    void statsUpdated();
    void milestoneReached(int totalPlays);

private:
    void saveSongEntry(const QString &key, const QVariantMap &data);
    QVariantMap loadSongEntry(const QString &key) const;
    void appendHistory(const QVariantMap &entry);
    void incrementTimeSlot(int hour);

    QSettings m_settings;
    QVariantMap m_sessionInfo;
    int m_sessionPlayCount = 0;
};

#endif // BEHAVIORTRACKER_H