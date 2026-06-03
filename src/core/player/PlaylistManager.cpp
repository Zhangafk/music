#include "PlaylistManager.h"
#include "JsonStorage.h"
#include <QUuid>
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <algorithm>

static JsonStorage* getStorage() {
    static JsonStorage* storage = new JsonStorage();
    return storage;
}

static QMap<QString, Playlist*> s_playlistCache;

PlaylistManager::PlaylistManager(QObject *parent)
    : QObject(parent) {
}

Playlist* PlaylistManager::createPlaylist(const QString &name, PlaylistType type) {
    QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    
    Playlist *playlist = new Playlist();
    playlist->playlistId = id;
    playlist->name = name;
    playlist->type = type;
    playlist->createdAt = QDateTime::currentDateTime();
    playlist->lastModified = playlist->createdAt;
    
    s_playlistCache[id] = playlist;
    
    emit playlistCreated(playlist);
    qDebug() << "[PlaylistManager] Created playlist:" << name << "(" << id << ")";
    
    return playlist;
}

bool PlaylistManager::deletePlaylist(const QString &playlistId) {
    if (playlistId.isEmpty() || !s_playlistCache.contains(playlistId)) {
        return false;
    }
    
    Playlist *playlist = s_playlistCache.take(playlistId);
    delete playlist;
    
    emit playlistDeleted(playlistId);
    qDebug() << "[PlaylistManager] Deleted playlist:" << playlistId;
    
    return true;
}

Playlist* PlaylistManager::getPlaylist(const QString &playlistId) const {
    return s_playlistCache.value(playlistId, nullptr);
}

QList<Playlist*> PlaylistManager::getAllPlaylists() const {
    return s_playlistCache.values();
}

bool PlaylistManager::addItem(const QString &playlistId, const QString &songId, int position) {
    Playlist *playlist = s_playlistCache.value(playlistId, nullptr);
    if (!playlist || songId.isEmpty()) return false;
    
    for (const auto &item : playlist->items) {
        if (item.songId == songId) {
            qWarning() << "[PlaylistManager] Song already in playlist:" << songId;
            return false;
        }
    }
    
    PlaylistItem newItem;
    newItem.songId = songId;
    newItem.position = (position >= 0 && position <= playlist->items.size()) 
                       ? position 
                       : playlist->items.size();
    newItem.addedAt = QDateTime::currentDateTime();
    
    if (newItem.position >= playlist->items.size()) {
        playlist->items.append(newItem);
    } else {
        playlist->items.insert(newItem.position, newItem;
        for (int i = newItem.position + 1; i < playlist->items.size(); ++i) {
            playlist->items[i].position = i;
        }
    }
    
    playlist->lastModified = QDateTime::currentDateTime();
    updateStats(playlist);
    
    emit playlistModified(playlistId);
    return true;
}

bool PlaylistManager::removeItem(const QString &playlistId, const QString &songId) {
    Playlist *playlist = s_playlistCache.value(playlistId, nullptr);
    if (!playlist) return false;
    
    auto it = std::find_if(playlist->items.begin(), playlist->items.end(),
        [&songId](const PlaylistItem &item) { return item.songId == songId; });
    
    if (it == playlist->items.end()) return false;
    
    playlist->items.erase(it);
    for (int i = 0; i < playlist->items.size(); ++i) {
        playlist->items[i].position = i;
    }
    
    playlist->lastModified = QDateTime::currentDateTime();
    updateStats(playlist);
    
    emit playlistModified(playlistId);
    return true;
}

bool PlaylistManager::moveItem(const QString &playlistId, const QString &songId, int newPosition) {
    Playlist *playlist = s_playlistCache.value(playlistId, nullptr);
    if (!playlist) return false;
    
    int oldPosition = -1;
    for (int i = 0; i < playlist->items.size(); ++i) {
        if (playlist->items[i].songId == songId) {
            oldPosition = i;
            break;
        }
    }
    
    if (oldPosition < 0 || newPosition < 0 || newPosition >= playlist->items.size()) {
        return false;
    }
    
    PlaylistItem item = playlist->items.takeAt(oldPosition);
    playlist->items.insert(newPosition, item);
    
    for (int i = 0; i < playlist->items.size(); ++i) {
        playlist->items[i].position = i;
    }
    
    playlist->lastModified = QDateTime::currentDateTime();
    emit playlistModified(playlistId);
    return true;
}

bool PlaylistManager::clearPlaylist(const QString &playlistId) {
    Playlist *playlist = s_playlistCache.value(playlistId, nullptr);
    if (!playlist) return false;
    
    playlist->items.clear();
    playlist->lastModified = QDateTime::currentDateTime();
    updateStats(playlist);
    
    emit playlistModified(playlistId);
    return true;
}

void PlaylistManager::updateStats(Playlist *playlist) {
    if (!playlist) return;
    
    playlist->stats.totalSongs = playlist->items.size();
    playlist->stats.totalDurationSec = 0;
    playlist->stats.averageBpm = 0.0f;
    
    float totalBpm = 0.0f;
    int bpmCount = 0;
    
    for (const auto &item : playlist->items) {
        Q_UNUSED(item);
        // TODO: 从MusicItem获取duration和BPM
        // totalDurationSec += item.duration;
        // totalBpm += item.bpm;
        // bpmCount++;
    }
    
    if (bpmCount > 0) {
        playlist->stats.averageBpm = totalBpm / bpmCount;
    }
}

Playlist PlaylistManager::createSmartRecentPlayed(int days) {
    Playlist p;
    p.name = QString("最近%1天播放").arg(days);
    p.type = PlaylistType::SmartAutoGenerated;
    p.smartRules.maxItems = 100;
    
    // TODO: 查询BehaviorRepository获取最近N天的歌曲
    // auto events = behaviorRepo->queryRecentEvents("default", p.smartRules.maxItems);
    // for (auto event : events) { addItem(p, event.songId); }
    
    return p;
}

Playlist PlaylistManager::createSmartMostPlayed(int limit) {
    Playlist p;
    p.name = QString("最常播放 Top %1").arg(limit);
    p.type = PlaylistType::SmartAutoGenerated;
    p.smartRules.maxItems = limit;
    
    // TODO: 统计播放次数并排序
    // auto stats = behaviorRepo->getPlayCountBySong("default", limit);
    // for (auto stat : stats) { addItem(p, stat.songId); }
    
    return p;
}

Playlist PlaylistManager::createDiscoverWeekly() {
    Playlist p;
    p.name = "每周发现";
    p.type = PlaylistType::SmartAutoGenerated;
    p.smartRules.excludeRecentlyPlayed = true;
    p.smartRules.maxItems = 30;
    
    // TODO: 使用推荐算法生成发现列表
    // auto recommendations = recommender->getRecommendations("default", p.smartRules.maxItems);
    // for (auto rec : recommendations) { addItem(p, rec.songId); }
    
    return p;
}

QList<QString> PlaylistManager::applyFilter(const SmartRules &rules, const QList<MusicItem> &library) {
    QList<QString> filteredIds;
    
    for (const auto &item : library) {
        bool matches = true;
        
        if (!rules.genreFilters.isEmpty() && !rules.genreFilters.contains(item.genre())) {
            matches = false;
        }
        
        if (matches && rules.onlyLiked && !item.isLiked()) {
            matches = false;
        }
        
        filteredIds.append(item.id());
        
        if (filteredIds.size() >= rules.maxItems) break;
    }
    
    return filteredIds;
}

// ==================== 导入导出功能 ====================

bool PlaylistManager::exportToM3U(const QString &playlistId, const QString &filePath) {
    Playlist *playlist = s_playlistCache.value(playlistId, nullptr);
    if (!playlist) return false;
    
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "[PlaylistManager] Cannot open M3U file for writing:" << filePath;
        return false;
    }
    
    QTextStream stream(&file);
    stream << "#EXTM3U\n";
    stream << "#PLAYLIST:" << playlist->name << "\n";
    
    for (const auto &item : playlist->items) {
        // TODO: 获取歌曲的完整路径和元数据
        // stream << "#EXTINF:-1," << artist << " - " << title << "\n";
        stream << item.songId << "\n";
    }
    
    file.close();
    qDebug() << "[PlaylistManager] Exported to M3U:" << filePath;
    return true;
}

bool PlaylistManager::exportToPLS(const QString &playlistId, const QString &filePath) {
    Playlist *playlist = s_playlistCache.value(playlistId, nullptr);
    if (!playlist) return false;
    
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "[PlaylistManager] Cannot open PLS file for writing:" << filePath;
        return false;
    }
    
    QTextStream stream(&file);
    stream << "[playlist]\n";
    stream << "NumberOfEntries=" << playlist->items.size() << "\n";
    stream << "Version=2\n";
    
    int index = 1;
    for (const auto &item : playlist->items) {
        stream << "File" << index << "=" << item.songId << "\n";
        // stream << "Title" << index << "=" << title << "\n";
        // stream << "Length" << index << "=" << duration << "\n";
        index++;
    }
    
    file.close();
    qDebug() << "[PlaylistManager] Exported to PLS:" << filePath;
    return true;
}

Playlist* PlaylistManager::importFromM3U(const QString &filePath, const QString &playlistName) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "[PlaylistManager] Cannot open M3U file:" << filePath;
        return nullptr;
    }
    
    Playlist *playlist = createPlaylist(
        playlistName.isEmpty() ? QFileInfo(filePath).baseName() : playlistName
    );
    
    QTextStream stream(&file);
    while (!stream.atEnd()) {
        QString line = stream.readLine().trimmed();
        
        if (line.isEmpty() || line.startsWith("#")) continue;
        
        addItem(playlist->playlistId, line);
    }
    
    file.close();
    qDebug() << "[PlaylistManager] Imported from M3U:" << filePath 
             << "(" << playlist->items.size() << "songs)";
    
    return playlist;
}

Playlist* PlaylistManager::importFromPLS(const QString &filePath, const QString &playlistName) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "[PlaylistManager] Cannot open PLS file:" << filePath;
        return nullptr;
    }
    
    Playlist *playlist = createPlaylist(
        playlistName.isEmpty() ? QFileInfo(filePath).baseName() : playlistName
    );
    
    QMap<int, QString> entries;
    
    QTextStream stream(&file);
    while (!stream.atEnd()) {
        QString line = stream.readLine().trimmed();
        
        if (line.startsWith("File")) {
            QStringList parts = line.split('=');
            if (parts.size() == 2) {
                int index = parts[0].mid(4).toInt();
                entries[index] = parts[1];
            }
        }
    }
    
    QList<int> indices = entries.keys();
    std::sort(indices.begin(), indices.end());
    
    for (int index : indices) {
        addItem(playlist->playlistId, entries[index]);
    }
    
    file.close();
    qDebug() << "[PlaylistManager] Imported from PLS:" << filePath 
             << "(" << playlist->items.size() << "songs)";
    
    return playlist;
}
