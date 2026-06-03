#include "BehaviorTracker.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

BehaviorTracker::BehaviorTracker(QObject *parent)
    : QObject(parent)
    , m_settings("MelodyMind", "MelodyMind-Behavior")
{
    QString savedSession = m_settings.value("behavior/current_session", "").toString();
    if (!savedSession.isEmpty()) {
        QStringList parts = savedSession.split("|");
        if (parts.size() >= 2) {
            m_sessionPlayCount = parts[0].toInt();
        }
    }
    m_settings.setValue("behavior/session_start", QDateTime::currentDateTime().toString(Qt::ISODate));
}

void BehaviorTracker::trackPlay(const QString &title, const QString &artist, const QString &filePath)
{
    QString key = "behavior/play_" + title + "_" + artist;
    QVariantMap entry = loadSongEntry(key);

    int count = entry.value("count", 0).toInt() + 1;
    entry["count"] = count;
    entry["lastTime"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    entry["title"] = title;
    entry["artist"] = artist;
    if (!filePath.isEmpty()) entry["filePath"] = filePath;

    saveSongEntry(key, entry);

    QVariantMap historyEntry;
    historyEntry["title"] = title;
    historyEntry["artist"] = artist;
    historyEntry["time"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    historyEntry["action"] = "play";
    appendHistory(historyEntry);

    incrementTimeSlot(QDateTime::currentDateTime().time().hour());

    m_sessionPlayCount++;
    m_settings.setValue("behavior/current_session",
        QString::number(m_sessionPlayCount));

    emit statsUpdated();

    int total = getTotalPlays();
    if (total > 0 && total % 10 == 0) {
        emit milestoneReached(total);
    }

    qDebug() << "[Behavior] Play tracked:" << title << "-" << artist << "count:" << count;
}

void BehaviorTracker::trackSkip(const QString &title, const QString &artist)
{
    QString key = "behavior/play_" + title + "_" + artist;
    QVariantMap entry = loadSongEntry(key);
    entry["skipCount"] = entry.value("skipCount", 0).toInt() + 1;
    entry["lastSkipTime"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    saveSongEntry(key, entry);

    QVariantMap historyEntry;
    historyEntry["title"] = title;
    historyEntry["artist"] = artist;
    historyEntry["time"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    historyEntry["action"] = "skip";
    appendHistory(historyEntry);

    qDebug() << "[Behavior] Skip tracked:" << title;
}

void BehaviorTracker::trackComplete(const QString &title, const QString &artist, int durationSec)
{
    QString key = "behavior/play_" + title + "_" + artist;
    QVariantMap entry = loadSongEntry(key);
    entry["completeCount"] = entry.value("completeCount", 0).toInt() + 1;
    entry["totalDuration"] = entry.value("totalDuration", 0).toInt() + durationSec;
    saveSongEntry(key, entry);

    qDebug() << "[Behavior] Complete tracked:" << title << "++" << durationSec << "s";
}

void BehaviorTracker::trackFavorite(const QString &title, const QString &artist, bool isFav)
{
    QString key = "behavior/play_" + title + "_" + artist;
    QVariantMap entry = loadSongEntry(key);
    entry["favorite"] = isFav;
    saveSongEntry(key, entry);

    qDebug() << "[Behavior] Favorite:" << title << "=" << isFav;
}

void BehaviorTracker::trackSearch(const QString &keyword)
{
    QStringList searchList;
    QString saved = m_settings.value("behavior/search_history", "").toString();
    if (!saved.isEmpty()) {
        searchList = saved.split("||");
    }
    searchList.prepend(keyword);
    if (searchList.size() > 50) searchList = searchList.mid(0, 50);
    m_settings.setValue("behavior/search_history", searchList.join("||"));

    qDebug() << "[Behavior] Search:" << keyword;
}

void BehaviorTracker::trackEmotion(const QString &emotion)
{
    QVariantMap emotions;
    QString saved = m_settings.value("behavior/emotions", "").toString();
    if (!saved.isEmpty()) {
        QStringList pairs = saved.split(",");
        for (const QString &pair : pairs) {
            QStringList kv = pair.split(":");
            if (kv.size() == 2) {
                emotions[kv[0]] = kv[1].toInt();
            }
        }
    }
    emotions[emotion] = emotions.value(emotion, 0).toInt() + 1;

    QStringList newPairs;
    for (auto it = emotions.begin(); it != emotions.end(); ++it) {
        newPairs.append(it.key() + ":" + QString::number(it.value().toInt()));
    }
    m_settings.setValue("behavior/emotions", newPairs.join(","));
}

QVariantMap BehaviorTracker::getStats()
{
    QVariantMap stats;
    QSettings tempSettings("MelodyMind", "MelodyMind-Behavior");

    tempSettings.beginGroup("behavior");
    QStringList keys = tempSettings.childKeys();
    tempSettings.endGroup();

    int totalPlays = 0;
    int totalSkips = 0;
    int totalFavorites = 0;
    int totalDuration = 0;
    QMap<QString, int> artistPlayCounts;
    QMap<QString, int> songPlayCounts;

    for (const QString &key : keys) {
        if (!key.startsWith("play_")) continue;
        QVariantMap entry = loadSongEntry(key);

        int count = entry.value("count", 0).toInt();
        totalPlays += count;
        totalSkips += entry.value("skipCount", 0).toInt();
        totalDuration += entry.value("totalDuration", 0).toInt();
        if (entry.value("favorite", false).toBool()) totalFavorites++;

        QString artist = entry.value("artist", "").toString();
        if (!artist.isEmpty()) {
            artistPlayCounts[artist] = artistPlayCounts.value(artist, 0) + count;
        }

        QString title = entry.value("title", "").toString();
        if (!title.isEmpty() && !artist.isEmpty()) {
            songPlayCounts[title + " | " + artist] = count;
        }
    }

    stats["totalPlays"] = totalPlays;
    stats["totalSkips"] = totalSkips;
    stats["totalFavorites"] = totalFavorites;
    stats["totalDuration"] = totalDuration;
    stats["totalHours"] = totalDuration / 3600.0;

    QVariantList topArtists;
    QList<QPair<QString, int>> sorted;
    for (auto it = artistPlayCounts.begin(); it != artistPlayCounts.end(); ++it) {
        sorted.append({it.key(), it.value()});
    }
    std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) {
        return a.second > b.second;
    });
    for (int i = 0; i < qMin(5, sorted.size()); i++) {
        QVariantMap m;
        m["name"] = sorted[i].first;
        m["plays"] = sorted[i].second;
        topArtists.append(m);
    }
    stats["topArtists"] = topArtists;

    QVariantList topSongs;
    QList<QPair<QString, int>> sortedSongs;
    for (auto it = songPlayCounts.begin(); it != songPlayCounts.end(); ++it) {
        sortedSongs.append({it.key(), it.value()});
    }
    std::sort(sortedSongs.begin(), sortedSongs.end(), [](const auto &a, const auto &b) {
        return a.second > b.second;
    });
    for (int i = 0; i < qMin(5, sortedSongs.size()); i++) {
        QVariantMap m;
        QStringList parts = sortedSongs[i].first.split(" | ");
        m["title"] = parts.value(0);
        m["artist"] = parts.value(1);
        m["plays"] = sortedSongs[i].second;
        topSongs.append(m);
    }
    stats["topSongs"] = topSongs;

    stats["activeSlot"] = getActiveTimeSlot();

    return stats;
}

QVariantList BehaviorTracker::getRecentHistory(int count) const
{
    QVariantList result;
    QString saved = m_settings.value("behavior/history", "").toString();
    if (saved.isEmpty()) return result;

    QByteArray json = QByteArray::fromBase64(saved.toUtf8());
    QJsonDocument doc = QJsonDocument::fromJson(json);
    QJsonArray arr = doc.array();

    int start = qMax(0, arr.size() - count);
    for (int i = start; i < arr.size(); i++) {
        result.append(arr[i].toObject().toVariantMap());
    }

    std::reverse(result.begin(), result.end());
    return result;
}

QStringList BehaviorTracker::getTopArtists(int count) const
{
    QStringList result;
    QSettings tempSettings("MelodyMind", "MelodyMind-Behavior");

    QMap<QString, int> artistPlayCounts;
    tempSettings.beginGroup("behavior");
    QStringList keys = tempSettings.childKeys();
    tempSettings.endGroup();

    for (const QString &key : keys) {
        if (!key.startsWith("play_")) continue;
        QVariantMap entry = loadSongEntry(key);
        int playCount = entry.value("count", 0).toInt();
        QString artist = entry.value("artist", "").toString();
        if (!artist.isEmpty()) {
            artistPlayCounts[artist] = artistPlayCounts.value(artist, 0) + playCount;
        }
    }

    QList<QPair<QString, int>> sorted;
    for (auto it = artistPlayCounts.begin(); it != artistPlayCounts.end(); ++it) {
        sorted.append({it.key(), it.value()});
    }
    std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) {
        return a.second > b.second;
    });

    for (int i = 0; i < qMin(count, sorted.size()); i++) {
        result.append(sorted[i].first);
    }
    return result;
}

QStringList BehaviorTracker::getTopGenres(int count) const
{
    // 基于搜索历史推断流派偏好
    QStringList searchHistory;
    QString saved = m_settings.value("behavior/search_history", "").toString();
    if (!saved.isEmpty()) {
        searchHistory = saved.split("||");
    }

    // 常见流派关键词映射
    QMap<QString, QStringList> genreKeywords;
    genreKeywords["流行"] = QStringList{"流行", "pop", "华语"};
    genreKeywords["摇滚"] = QStringList{"摇滚", "rock"};
    genreKeywords["民谣"] = QStringList{"民谣", "folk", "文艺"};
    genreKeywords["电子"] = QStringList{"电子", "EDM", "electronic"};
    genreKeywords["R&B"] = QStringList{"R&B", "节奏", "布鲁斯"};
    genreKeywords["古典"] = QStringList{"古典", "钢琴", "纯音乐"};
    genreKeywords["说唱"] = QStringList{"说唱", "嘻哈", "rap", "hip"};
    genreKeywords["国风"] = QStringList{"国风", "古风", "中国风"};
    genreKeywords["粤语"] = QStringList{"粤语", "港乐"};
    genreKeywords["日韩"] = QStringList{"日语", "韩语", "K-POP", "动漫"};

    QMap<QString, int> genreScores;
    for (const QString &search : searchHistory) {
        for (auto it = genreKeywords.begin(); it != genreKeywords.end(); ++it) {
            for (const QString &kw : it.value()) {
                if (search.contains(kw, Qt::CaseInsensitive)) {
                    genreScores[it.key()] = genreScores.value(it.key(), 0) + 1;
                }
            }
        }
    }

    QList<QPair<QString, int>> sorted;
    for (auto it = genreScores.begin(); it != genreScores.end(); ++it) {
        if (it.value() > 0) sorted.append({it.key(), it.value()});
    }
    std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) {
        return a.second > b.second;
    });

    QStringList result;
    for (int i = 0; i < qMin(count, sorted.size()); i++) {
        result.append(sorted[i].first);
    }
    return result;
}

QStringList BehaviorTracker::getPlayedSongIds() const
{
    QStringList result;
    QVariantList history = getRecentHistory(100);
    for (const QVariant &item : history) {
        QVariantMap m = item.toMap();
        QString id = m["title"].toString() + "|" + m["artist"].toString();
        if (!result.contains(id)) result.append(id);
    }
    return result;
}

QString BehaviorTracker::getActiveTimeSlot() const
{
    QMap<QString, int> timeSlotsMap;
    QString saved = m_settings.value("behavior/timeSlots", "").toString();
    if (!saved.isEmpty()) {
        QStringList parts = saved.split(",");
        for (const QString &part : parts) {
            QStringList kv = part.split(":");
            if (kv.size() == 2) {
                timeSlotsMap[kv[0]] = kv[1].toInt();
            }
        }
    }

    if (timeSlotsMap.isEmpty()) return "\u672A\u77E5";

    QString maxSlot;
    int max = 0;
    for (auto it = timeSlotsMap.begin(); it != timeSlotsMap.end(); ++it) {
        if (it.value() > max) {
            max = it.value();
            maxSlot = it.key();
        }
    }

    QMap<QString, QString> slotNames;
    slotNames["morning"] = "\u4E0A\u5348";
    slotNames["afternoon"] = "\u4E0B\u5348";
    slotNames["evening"] = "\u665A\u95F4";
    slotNames["night"] = "\u6DF1\u591C";

    return slotNames.value(maxSlot, maxSlot);
}

int BehaviorTracker::getTotalPlays()
{
    return getStats().value("totalPlays", 0).toInt();
}

QVariantMap BehaviorTracker::getSessionInfo() const
{
    QVariantMap info;
    info["sessionPlays"] = m_sessionPlayCount;
    info["sessionStart"] = m_settings.value("behavior/session_start", "").toString();
    info["totalPlays"] = m_settings.value("behavior/play_count", 0).toInt();
    return info;
}

void BehaviorTracker::saveSongEntry(const QString &key, const QVariantMap &data)
{
    QJsonDocument doc(QJsonObject::fromVariantMap(data));
    m_settings.setValue(key, QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
}

QVariantMap BehaviorTracker::loadSongEntry(const QString &key) const
{
    QString saved = m_settings.value(key, "").toString();
    if (saved.isEmpty()) return QVariantMap();

    QJsonDocument doc = QJsonDocument::fromJson(saved.toUtf8());
    return doc.object().toVariantMap();
}

void BehaviorTracker::appendHistory(const QVariantMap &entry)
{
    QString saved = m_settings.value("behavior/history", "").toString();
    QJsonArray arr;

    if (!saved.isEmpty()) {
        QJsonDocument doc = QJsonDocument::fromJson(QByteArray::fromBase64(saved.toUtf8()));
        arr = doc.array();
    }

    arr.append(QJsonObject::fromVariantMap(entry));

    if (arr.size() > 200) {
        QJsonArray trimmed;
        for (int i = arr.size() - 200; i < arr.size(); i++) {
            trimmed.append(arr[i]);
        }
        arr = trimmed;
    }

    QJsonDocument doc(arr);
    m_settings.setValue("behavior/history", QString::fromUtf8(doc.toJson().toBase64()));
}

void BehaviorTracker::incrementTimeSlot(int hour)
{
    QString slotName;
    if (hour >= 5 && hour < 12) slotName = "morning";
    else if (hour >= 12 && hour < 17) slotName = "afternoon";
    else if (hour >= 17 && hour < 22) slotName = "evening";
    else slotName = "night";

    QMap<QString, int> timeSlotsMap;
    QString saved = m_settings.value("behavior/timeSlots", "").toString();
    if (!saved.isEmpty()) {
        QStringList parts = saved.split(",");
        for (const QString &part : parts) {
            QStringList kv = part.split(":");
            if (kv.size() == 2) {
                timeSlotsMap[kv[0]] = kv[1].toInt();
            }
        }
    }

    timeSlotsMap[slotName] = timeSlotsMap.value(slotName, 0) + 1;

    QStringList newPairs;
    for (auto it = timeSlotsMap.begin(); it != timeSlotsMap.end(); ++it) {
        newPairs.append(it.key() + ":" + QString::number(it.value()));
    }
    m_settings.setValue("behavior/timeSlots", newPairs.join(","));
}