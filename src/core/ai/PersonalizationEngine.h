#ifndef PERSONALIZATIONENGINE_H
#define PERSONALIZATIONENGINE_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QMap>
#include <QDateTime>

class PersonalizationEngine : public QObject {
    Q_OBJECT
    
public:
    enum TimePeriod {
        Morning = 0,     // 6:00-12:00
        Afternoon,       // 12:00-18:00
        Evening,         // 18:00-22:00
        Night            // 22:00-6:00
    };
    Q_ENUM(TimePeriod)
    
    explicit PersonalizationEngine(QObject *parent = nullptr);
    ~PersonalizationEngine();
    
    Q_INVOKABLE void recordPlayEvent(const QVariantMap &songData);
    Q_INVOKABLE void recordFavoriteEvent(const QVariantMap &songData, bool isFavorited);
    Q_INVOKABLE void recordSkipEvent(const QVariantMap &songData);
    Q_INVOKABLE void recordSearchEvent(const QString &query, const QVariantList &results);
    
    Q_INVOKABLE QVariantList getPersonalizedRecommendations(const QVariantList &allSongs, int limit = 20);
    Q_INVOKABLE double calculateSongPreferenceScore(const QVariantMap &song);
    Q_INVOKABLE QVariantMap getUserProfile();
    Q_INVOKABLE QStringList getPreferredGenres();
    Q_INVOKABLE QStringList getPreferredArtists();
    Q_INVOKABLE TimePeriod getCurrentTimePeriod();
    Q_INVOKABLE QString getTimePeriodName(TimePeriod period);
    
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE int getTotalPlayCount();
    Q_INVOKABLE int getUniqueSongsPlayed();
    
signals:
    void profileUpdated();
    void preferenceLearned(const QString &genre, double score);
    
private:
    void initializeUserModel();
    void updateGenrePreference(const QString &genre, double delta);
    void updateArtistPreference(const QString &artist, double delta);
    void updateTimePreference(TimePeriod period, const QString &genre);
    QString buildRecommendationReason(const QVariantMap &song, double score);
    void saveProfile();
    void loadProfile();
    
    QMap<QString, double> m_genrePreferences;
    QMap<QString, double> m_artistPreferences;
    QMap<TimePeriod, QMap<QString, double>> m_timeBasedPreferences;
    
    QList<QVariantMap> m_playHistory;
    QList<QVariantMap> m_favoriteSongs;
    QList<QVariantMap> m_skipEvents;
    
    int m_totalPlays;
    QDateTime m_lastUpdate;
};

#endif // PERSONALIZATIONENGINE_H
