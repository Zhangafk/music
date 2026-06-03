#include "PersonalizationEngine.h"
#include <QDebug>
#include <QDateTime>
#include <QSettings>
#include <algorithm>
#include <cmath>

PersonalizationEngine::PersonalizationEngine(QObject *parent)
    : QObject(parent)
    , m_totalPlays(0)
{
    initializeUserModel();
    loadProfile();
}

PersonalizationEngine::~PersonalizationEngine()
{
    saveProfile();
}

void PersonalizationEngine::initializeUserModel()
{
    m_genrePreferences["流行"] = 0.5;
    m_genrePreferences["摇滚"] = 0.3;
    m_genrePreferences["古典"] = 0.2;
    m_genrePreferences["电子"] = 0.3;
    m_genrePreferences["民谣"] = 0.3;
    m_genrePreferences["爵士"] = 0.1;
    m_genrePreferences["说唱"] = 0.2;
    
    m_artistPreferences.clear();
    
    m_timeBasedPreferences[Morning] = {
        {"励志", 0.6}, {"轻音乐", 0.4}, {"流行", 0.5}
    };
    m_timeBasedPreferences[Afternoon] = {
        {"流行", 0.6}, {"摇滚", 0.4}, {"电子", 0.3}
    };
    m_timeBasedPreferences[Evening] = {
        {"爵士", 0.4}, {"蓝调", 0.3}, {"流行", 0.5}
    };
    m_timeBasedPreferences[Night] = {
        {"轻音乐", 0.6}, {"新世纪", 0.5}, {"古典", 0.3}
    };
    
    m_totalPlays = 0;
    m_lastUpdate = QDateTime::currentDateTime();
}

void PersonalizationEngine::recordPlayEvent(const QVariantMap &songData)
{
    qDebug() << "[Personalization] 记录播放事件:" << songData["title"].toString();
    
    QVariantMap event = songData;
    event["timestamp"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    event["eventType"] = "play";
    
    m_playHistory.append(event);
    m_totalPlays++;
    
    QString genre = songData["genre"].toString();
    if (!genre.isEmpty()) {
        updateGenrePreference(genre, 0.1);
    }
    
    QString artist = songData["artist"].toString();
    if (!artist.isEmpty()) {
        updateArtistPreference(artist, 0.15);
    }
    
    TimePeriod period = getCurrentTimePeriod();
    if (!genre.isEmpty()) {
        updateTimePreference(period, genre);
    }
    
    // Enhanced auto-cleanup: Smart memory management
    if (m_playHistory.size() > 800) {
        int removeCount = m_playHistory.size() - 500;  // Keep max 500 entries
        for (int i = 0; i < removeCount; ++i) {
            m_playHistory.removeFirst();
        }
        qDebug() << "[Personalization] Auto-cleaned" << removeCount << "old play history entries";
    }
    
    emit profileUpdated();
    
    if (m_totalPlays % 10 == 0) {
        saveProfile();
    }
}

void PersonalizationEngine::recordFavoriteEvent(const QVariantMap &songData, bool isFavorited)
{
    qDebug() << "[Personalization] Record favorite:" << songData["title"].toString()
             << "favorited:" << (isFavorited ? "yes" : "no");
    
    if (isFavorited) {
        m_favoriteSongs.append(songData);
        
        QString genre = songData["genre"].toString();
        if (!genre.isEmpty()) {
            updateGenrePreference(genre, 0.25);
        }
        
        QString artist = songData["artist"].toString();
        if (!artist.isEmpty()) {
            updateArtistPreference(artist, 0.3);
        }
    } else {
        for (int i = 0; i < m_favoriteSongs.size(); ++i) {
            if (m_favoriteSongs[i]["title"] == songData["title"]) {
                m_favoriteSongs.removeAt(i);
                
                QString genre = songData["genre"].toString();
                if (!genre.isEmpty()) {
                    updateGenrePreference(genre, -0.1);
                    break;
                }
            }
        }
    }
    
    emit profileUpdated();
}

void PersonalizationEngine::recordSkipEvent(const QVariantMap &songData)
{
    qDebug() << "[Personalization] 记录跳过事件:" << songData["title"].toString();
    
    QVariantMap event = songData;
    event["timestamp"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    event["eventType"] = "skip";
    
    m_skipEvents.append(event);
    
    QString genre = songData["genre"].toString();
    if (!genre.isEmpty()) {
        updateGenrePreference(genre, -0.08);
    }
    
    QString artist = songData["artist"].toString();
    if (!artist.isEmpty()) {
        updateArtistPreference(artist, -0.05);
    }
    
    if (m_skipEvents.size() > 500) {
        m_skipEvents.removeFirst();
    }
    
    emit preferenceLearned(genre, -0.08);
}

void PersonalizationEngine::recordSearchEvent(const QString &query, const QVariantList &results)
{
    Q_UNUSED(results);
    qDebug() << "[Personalization] 记录搜索事件:" << query;
}

void PersonalizationEngine::updateGenrePreference(const QString &genre, double delta)
{
    double currentScore = m_genrePreferences.value(genre, 0.0);
    double newScore = qBound(0.0, currentScore + delta, 1.0);
    m_genrePreferences[genre] = newScore;
    
    qDebug() << "[Personalization] 更新风格偏好:" << genre 
             << QString("%1 → %2").arg(currentScore, 0, 'f', 2).arg(newScore, 0, 'f', 2);
    
    emit preferenceLearned(genre, newScore);
}

void PersonalizationEngine::updateArtistPreference(const QString &artist, double delta)
{
    double currentScore = m_artistPreferences.value(artist, 0.0);
    double newScore = qBound(0.0, currentScore + delta, 1.0);
    m_artistPreferences[artist] = newScore;
}

void PersonalizationEngine::updateTimePreference(TimePeriod period, const QString &genre)
{
    double currentScore = m_timeBasedPreferences[period].value(genre, 0.0);
    double newScore = qBound(0.0, currentScore + 0.05, 1.0);
    m_timeBasedPreferences[period][genre] = newScore;
}

double PersonalizationEngine::calculateSongPreferenceScore(const QVariantMap &song)
{
    double totalScore = 50.0;
    
    QString genre = song["genre"].toString();
    if (!genre.isEmpty() && m_genrePreferences.contains(genre)) {
        totalScore += m_genrePreferences[genre] * 30.0;
    }
    
    QString artist = song["artist"].toString();
    if (!artist.isEmpty() && m_artistPreferences.contains(artist)) {
        totalScore += m_artistPreferences[artist] * 20.0;
    }
    
    TimePeriod currentPeriod = getCurrentTimePeriod();
    if (!genre.isEmpty() && m_timeBasedPreferences[currentPeriod].contains(genre)) {
        totalScore += m_timeBasedPreferences[currentPeriod][genre] * 15.0;
    }
    
    bool isFavorite = false;
    for (const QVariantMap &fav : m_favoriteSongs) {
        if (fav["title"] == song["title"]) {
            isFavorite = true;
            break;
        }
    }
    if (isFavorite) {
        totalScore += 25.0;
    }
    
    return qBound(0.0, totalScore, 100.0);
}

QVariantList PersonalizationEngine::getPersonalizedRecommendations(const QVariantList &allSongs, int limit)
{
    qDebug() << "[Personalization] 生成个性化推荐，总歌曲数:" << allSongs.size()
             << "限制:" << limit;
    
    QList<QPair<double, QVariantMap>> scoredSongs;
    
    for (const QVariant &songVar : allSongs) {
        QVariantMap song = songVar.toMap();
        double score = calculateSongPreferenceScore(song);
        scoredSongs.append(qMakePair(score, song));
    }
    
    std::sort(scoredSongs.begin(), scoredSongs.end(),
              [](const QPair<double, QVariantMap> &a, const QPair<double, QVariantMap> &b) {
                  return a.first > b.first;
              });
    
    QVariantList recommendations;
    int maxSongs = qMin(limit, scoredSongs.size());
    
    for (int i = 0; i < maxSongs; ++i) {
        QVariantMap song = scoredSongs[i].second;
        song["personalScore"] = scoredSongs[i].first;
        song["recommendationReason"] = buildRecommendationReason(song, scoredSongs[i].first);
        recommendations.append(song);
    }
    
    qDebug() << "[Personalization] 生成了" << recommendations.size() << "条推荐";
    return recommendations;
}

QString PersonalizationEngine::buildRecommendationReason(const QVariantMap &song, double score)
{
    QStringList reasons;
    
    QString genre = song["genre"].toString();
    if (!genre.isEmpty() && m_genrePreferences.value(genre, 0) > 0.6) {
        reasons.append(QString("你喜欢%1风格的音乐").arg(genre));
    }
    
    QString artist = song["artist"].toString();
    if (!artist.isEmpty() && m_artistPreferences.value(artist, 0) > 0.5) {
        reasons.append(QString("你常听%1的歌").arg(artist));
    }
    
    if (score >= 80.0) {
        reasons.append("高度匹配你的喜好");
    } else if (score >= 60.0) {
        reasons.append("符合你的听歌习惯");
    }
    
    if (reasons.isEmpty()) {
        return "基于你的播放历史推荐";
    }
    
    return reasons.join("，");
}

QVariantMap PersonalizationEngine::getUserProfile()
{
    QVariantMap profile;
    profile["totalPlayCount"] = m_totalPlays;
    profile["uniqueGenres"] = m_genrePreferences.size();
    profile["uniqueArtists"] = m_artistPreferences.size();
    profile["favoriteCount"] = m_favoriteSongs.size();
    profile["lastUpdate"] = m_lastUpdate.toString("yyyy-MM-dd hh:mm:ss");
    
    QStringList topGenres;
    QList<QPair<double, QString>> genreList;
    QMapIterator<QString, double> it(m_genrePreferences);
    while (it.hasNext()) {
        it.next();
        genreList.append(qMakePair(it.value(), it.key()));
    }
    std::sort(genreList.begin(), genreList.end());
    std::reverse(genreList.begin(), genreList.end());
    
    int count = qMin(5, genreList.size());
    for (int i = 0; i < count; ++i) {
        topGenres.append(genreList[i].second);
    }
    profile["topGenres"] = topGenres;
    
    return profile;
}

QStringList PersonalizationEngine::getPreferredGenres()
{
    QList<QPair<double, QString>> genreList;
    QMapIterator<QString, double> it(m_genrePreferences);
    while (it.hasNext()) {
        it.next();
        genreList.append(qMakePair(it.value(), it.key()));
    }
    
    std::sort(genreList.begin(), genreList.end());
    std::reverse(genreList.begin(), genreList.end());
    
    QStringList preferred;
    for (int i = 0; i < qMin(10, genreList.size()); ++i) {
        if (genreList[i].first > 0.2) {
            preferred.append(genreList[i].second);
        }
    }
    
    return preferred;
}

QStringList PersonalizationEngine::getPreferredArtists()
{
    QList<QPair<double, QString>> artistList;
    QMapIterator<QString, double> it(m_artistPreferences);
    while (it.hasNext()) {
        it.next();
        artistList.append(qMakePair(it.value(), it.key()));
    }
    
    std::sort(artistList.begin(), artistList.end());
    std::reverse(artistList.begin(), artistList.end());
    
    QStringList preferred;
    for (int i = 0; i < qMin(10, artistList.size()); ++i) {
        if (artistList[i].first > 0.3) {
            preferred.append(artistList[i].second);
        }
    }
    
    return preferred;
}

PersonalizationEngine::TimePeriod PersonalizationEngine::getCurrentTimePeriod()
{
    QTime currentTime = QTime::currentTime();
    int hour = currentTime.hour();
    
    if (hour >= 6 && hour < 12) return Morning;
    else if (hour >= 12 && hour < 18) return Afternoon;
    else if (hour >= 18 && hour < 22) return Evening;
    else return Night;
}

QString PersonalizationEngine::getTimePeriodName(TimePeriod period)
{
    switch (period) {
        case Morning: return "早晨";
        case Afternoon: return "下午";
        case Evening: return "晚上";
        case Night: return "深夜";
        default: return "未知";
    }
}

void PersonalizationEngine::clearHistory()
{
    m_playHistory.clear();
    m_favoriteSongs.clear();
    m_skipEvents.clear();
    m_totalPlays = 0;
    initializeUserModel();
    saveProfile();
    
    qDebug() << "[Personalization] 用户历史已清空";
    emit profileUpdated();
}

int PersonalizationEngine::getTotalPlayCount()
{
    return m_totalPlays;
}

int PersonalizationEngine::getUniqueSongsPlayed()
{
    QSet<QString> uniqueSongs;
    for (const QVariantMap &event : m_playHistory) {
        uniqueSongs.insert(event["title"].toString());
    }
    return uniqueSongs.size();
}

void PersonalizationEngine::saveProfile()
{
    QSettings settings("MelodyMind", "UserProfile");
    
    settings.setValue("totalPlays", m_totalPlays);
    settings.setValue("lastUpdate", m_lastUpdate);
    
    settings.beginWriteArray("genrePreferences");
    int index = 0;
    QMapIterator<QString, double> genreIt(m_genrePreferences);
    while (genreIt.hasNext()) {
        genreIt.next();
        settings.setArrayIndex(index++);
        settings.setValue("genre", genreIt.key());
        settings.setValue("score", genreIt.value());
    }
    settings.endArray();
    
    settings.beginWriteArray("artistPreferences");
    index = 0;
    QMapIterator<QString, double> artistIt(m_artistPreferences);
    while (artistIt.hasNext()) {
        artistIt.next();
        settings.setArrayIndex(index++);
        settings.setValue("artist", artistIt.key());
        settings.setValue("score", artistIt.value());
    }
    settings.endArray();
    
    qDebug() << "[Personalization] 用户配置已保存";
}

void PersonalizationEngine::loadProfile()
{
    QSettings settings("MelodyMind", "UserProfile");
    
    m_totalPlays = settings.value("totalPlays", 0).toInt();
    m_lastUpdate = settings.value("lastUpdate", QDateTime::currentDateTime()).toDateTime();
    
    int genreSize = settings.beginReadArray("genrePreferences");
    for (int i = 0; i < genreSize; ++i) {
        settings.setArrayIndex(i);
        QString genre = settings.value("genre").toString();
        double score = settings.value("score").toDouble();
        m_genrePreferences[genre] = score;
    }
    settings.endArray();
    
    int artistSize = settings.beginReadArray("artistPreferences");
    for (int i = 0; i < artistSize; ++i) {
        settings.setArrayIndex(i);
        QString artist = settings.value("artist").toString();
        double score = settings.value("score").toDouble();
        m_artistPreferences[artist] = score;
    }
    settings.endArray();
    
    qDebug() << "[Personalization] 用户配置已加载，总播放次数:" << m_totalPlays;
}
