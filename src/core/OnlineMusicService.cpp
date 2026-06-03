#include "OnlineMusicService.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QDebug>

OnlineMusicService::OnlineMusicService(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
{
    // 2026-05-20: 更新可用API服务器
    // music-api.heheda.top 已返回402（需付费）
    // music163.xuanmou.com.cn 经测试全套接口可用
    m_fallbackServers << "https://music163.xuanmou.com.cn";
    m_currentServerIndex = 0;
    m_apiServer = m_fallbackServers.value(0);

    qDebug() << "[OnlineMusic] Service initialized, API:" << m_apiServer;
}

OnlineMusicService::~OnlineMusicService()
{
    for (auto it = m_pendingRequests.begin(); it != m_pendingRequests.end(); ++it) {
        if (it.key()) {
            it.key()->abort();
            it.key()->deleteLater();
        }
    }
}

bool OnlineMusicService::isAvailable() const
{
    return !m_apiServer.isEmpty();
}

bool OnlineMusicService::isSearching() const
{
    return m_isSearching;
}

void OnlineMusicService::tryNextApiServer()
{
    m_currentServerIndex++;
    if (m_currentServerIndex < m_fallbackServers.size()) {
        m_apiServer = m_fallbackServers[m_currentServerIndex];
        qDebug() << "[OnlineMusic] Switched to fallback API:" << m_apiServer;
        emit availabilityChanged();
    } else {
        qWarning() << "[OnlineMusic] All API servers exhausted";
        m_currentServerIndex = m_fallbackServers.size() - 1;
    }
}

void OnlineMusicService::setApiServer(const QString &url)
{
    m_apiServer = url;
    if (!m_apiServer.isEmpty() && m_apiServer.endsWith("/"))
        m_apiServer.chop(1);
    emit availabilityChanged();
    qDebug() << "[OnlineMusic] API server set to:" << m_apiServer;
}

QString OnlineMusicService::apiServer() const
{
    return m_apiServer;
}

// ========== 搜索功能 ==========

void OnlineMusicService::searchSongs(const QString &keyword, int limit)
{
    if (m_apiServer.isEmpty()) {
        emit searchFailed("未配置音乐API服务器");
        return;
    }

    m_isSearching = true;
    emit searchingChanged();

    QUrl url(m_apiServer + "/cloudsearch");
    QUrlQuery query;
    query.addQueryItem("keywords", keyword);
    query.addQueryItem("limit", QString::number(limit));
    url.setQuery(query);

    qDebug() << "[OnlineMusic] Searching:" << keyword << "limit:" << limit;

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = m_networkManager->get(request);
    m_pendingRequests[reply] = "search";

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onSearchReply(reply);
    });
}

void OnlineMusicService::getSongDetail(const QString &songId)
{
    if (m_apiServer.isEmpty()) return;

    QUrl url(m_apiServer + "/song/detail");
    QUrlQuery query;
    query.addQueryItem("ids", songId);
    url.setQuery(query);

    QNetworkRequest request(url);
    QNetworkReply *reply = m_networkManager->get(request);
    m_pendingRequests[reply] = "detail_" + songId;

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onDetailReply(reply);
    });
}

void OnlineMusicService::getSongUrl(const QString &songId)
{
    if (m_apiServer.isEmpty()) return;

    QUrl url(m_apiServer + "/song/url");
    QUrlQuery query;
    query.addQueryItem("id", songId);
    url.setQuery(query);

    QNetworkRequest request(url);
    QNetworkReply *reply = m_networkManager->get(request);
    m_pendingRequests[reply] = "url_" + songId;

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onUrlReply(reply);
    });
}

void OnlineMusicService::searchWithDetails(const QString &keyword, int limit)
{
    // 检查搜索结果缓存
    QString cacheKey = keyword.toLower().trimmed();
    auto cacheIt = m_searchCache.find(cacheKey);
    if (cacheIt != m_searchCache.end()) {
        qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - cacheIt.value().second;
        if (elapsed < SEARCH_CACHE_TTL_MS) {
            qDebug() << "[OnlineMusic] Search cache hit:" << keyword
                     << "results:" << cacheIt.value().first.size()
                     << "(age:" << (elapsed / 1000) << "s)";
            m_lastSearchResults = cacheIt.value().first;
            emit searchWithDetailsCompleted(m_lastSearchResults);
            return;
        } else {
            m_searchCache.erase(cacheIt); // 过期清除
        }
    }

    qDebug() << "[OnlineMusic] Searching:" << keyword << "limit:" << limit;
    m_lastSearchResults.clear();

    QUrl url(m_apiServer + "/cloudsearch");
    QUrlQuery query;
    query.addQueryItem("keywords", keyword);
    query.addQueryItem("limit", QString::number(limit));
    url.setQuery(query);

    m_isSearching = true;
    emit searchingChanged();

    QNetworkRequest request(url);
    QNetworkReply *reply = m_networkManager->get(request);
    m_pendingRequests[reply] = "search_detail";
    m_searchKeywords[reply] = keyword; // 缓存搜索keyword

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onSearchReply(reply);
    });
}

void OnlineMusicService::searchByEmotion(const QString &emotion, int limit)
{
    QString keyword = emotionToKeyword(emotion);
    searchWithDetails(keyword, limit);
}

// ========== 响应处理 ==========

void OnlineMusicService::onSearchReply(QNetworkReply *reply)
{
    qDebug() << "[OnlineMusic] onSearchReply ENTER, reply=" << reply;
    QString requestType = m_pendingRequests.take(reply);
    m_searchKeywords.remove(reply);

    if (reply->error() != QNetworkReply::NoError) {
        QString error = reply->errorString();
        qWarning() << "[OnlineMusic] Search error:" << error;

        if (error.contains("host", Qt::CaseInsensitive) || error.contains("not found", Qt::CaseInsensitive) || error.contains("TLS", Qt::CaseInsensitive)) {
            tryNextApiServer();
            qDebug() << "[OnlineMusic] Auto-retry with next API server...";
        }

        emit searchFailed(error);
        m_isSearching = false;
        emit searchingChanged();
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);

    if (doc.isNull()) {
        emit searchFailed("无法解析搜索结果");
        m_isSearching = false;
        emit searchingChanged();
        reply->deleteLater();
        return;
    }

    QVariantList songs;
    QJsonObject root = doc.object();
    QJsonObject result = root["result"].toObject();
    QJsonArray songArray = result["songs"].toArray();

    for (const QJsonValue &val : songArray) {
        QVariantMap song = parseNeteaseSong(val.toObject());
        if (!song.isEmpty()) {
            songs.append(song);
        }
    }

    // 2026-05-17: 将免费歌曲排在前面（fee=0/8优先，VIP歌曲放后面）
    std::stable_sort(songs.begin(), songs.end(),
        [](const QVariant &a, const QVariant &b) {
            bool aFree = a.toMap()["isFree"].toBool();
            bool bFree = b.toMap()["isFree"].toBool();
            return aFree > bFree;  // free=true 排前面
        });

    qDebug() << "[OnlineMusic] Search returned" << songs.size() << "songs"
             << "(free:" << std::count_if(songs.begin(), songs.end(),
                [](const QVariant &s){ return s.toMap()["isFree"].toBool(); }) << ")";

    if (requestType == "search_detail") {
        m_lastSearchResults = songs;
        // 写入搜索缓存
        QString searchKw = m_searchKeywords.take(reply);
        if (!songs.isEmpty() && !searchKw.isEmpty()) {
            m_searchCache[searchKw.toLower().trimmed()] =
                qMakePair(songs, QDateTime::currentMSecsSinceEpoch());
        }
        emit searchWithDetailsCompleted(songs);
    } else {
        emit searchCompleted(songs);
    }

    m_isSearching = false;
    emit searchingChanged();
    reply->deleteLater();
}

void OnlineMusicService::onDetailReply(QNetworkReply *reply)
{
    QString requestType = m_pendingRequests.take(reply);

    if (reply->error() != QNetworkReply::NoError) {
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);

    if (doc.isNull()) {
        reply->deleteLater();
        return;
    }

    QJsonArray songs = doc.object()["songs"].toArray();
    if (!songs.isEmpty()) {
        QVariantMap detail = parseNeteaseSong(songs.first().toObject());
        emit songDetailReady(detail);
    }

    reply->deleteLater();
}

void OnlineMusicService::onUrlReply(QNetworkReply *reply)
{
    QString requestType = m_pendingRequests.take(reply);

    if (reply->error() != QNetworkReply::NoError) {
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);

    if (doc.isNull()) {
        reply->deleteLater();
        return;
    }

    QJsonArray urlData = doc.object()["data"].toArray();
    if (!urlData.isEmpty()) {
        QString songUrl = urlData.first().toObject()["url"].toString();
        QString songId = requestType.startsWith("url_") ? requestType.mid(4) : "";
        if (!songUrl.isEmpty()) {
            emit songUrlReady(songId, songUrl);
            qDebug() << "[OnlineMusic] Got URL for song" << songId << ":" << songUrl.left(50);
        }
    }

    reply->deleteLater();
}

void OnlineMusicService::getLyric(const QString &songId)
{
    if (m_apiServer.isEmpty() || songId.isEmpty()) return;

    QUrl url(m_apiServer + "/lyric");
    QUrlQuery query;
    query.addQueryItem("id", songId);
    url.setQuery(query);

    qDebug() << "[OnlineMusic] Getting lyric for song:" << songId;

    QNetworkRequest request(url);
    QNetworkReply *reply = m_networkManager->get(request);
    m_pendingRequests[reply] = "lyric_" + songId;

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onLyricReply(reply);
    });
}

void OnlineMusicService::searchAndGetUrl(const QString &keyword)
{
    if (m_apiServer.isEmpty() || keyword.isEmpty()) return;

    m_isSearching = true;
    emit searchingChanged();

    QUrl url(m_apiServer + "/cloudsearch");
    QUrlQuery query;
    query.addQueryItem("keywords", keyword);
    query.addQueryItem("limit", "1");
    url.setQuery(query);

    qDebug() << "[OnlineMusic] searchAndGetUrl:" << keyword;

    QNetworkRequest request(url);
    QNetworkReply *reply = m_networkManager->get(request);
    m_pendingRequests[reply] = "aggressive_" + keyword;

    connect(reply, &QNetworkReply::finished, this, [this, reply, keyword]() {
        m_pendingRequests.take(reply);

        if (reply->error() != QNetworkReply::NoError) {
            QString error = reply->errorString();
            qWarning() << "[OnlineMusic] searchAndGetUrl search error:" << error;
            if (error.contains("host", Qt::CaseInsensitive) || error.contains("not found", Qt::CaseInsensitive) || error.contains("TLS", Qt::CaseInsensitive)) {
                tryNextApiServer();
            }
            emit searchFailed("\u641C\u7D22\u5931\u8D25: " + error);
            m_isSearching = false;
            emit searchingChanged();
            reply->deleteLater();
            return;
        }

        QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (doc.isNull()) {
            emit searchFailed("\u89E3\u6790\u641C\u7D22\u7ED3\u679C\u5931\u8D25");
            m_isSearching = false;
            emit searchingChanged();
            reply->deleteLater();
            return;
        }

        QJsonArray songArray = doc.object()["result"].toObject()["songs"].toArray();
        if (songArray.isEmpty()) {
            songArray = doc.object()["data"].toArray();
        }
        if (songArray.isEmpty()) {
            emit searchFailed("\u672A\u627E\u5230\u7ED3\u679C: " + keyword);
            m_isSearching = false;
            emit searchingChanged();
            reply->deleteLater();
            return;
        }

        QVariantMap song = parseNeteaseSong(songArray.first().toObject());
        int songId = song["id"].toInt();
        QString title = song["title"].toString();
        QString artist = song["artist"].toString();
        int duration = song["duration"].toInt();
        QString albumArt = song["albumArt"].toString();

        fetchUrlById(songId, title, artist, duration, albumArt);
        reply->deleteLater();
    });
}

void OnlineMusicService::fetchUrlById(int songId, const QString &title, const QString &artist, int duration, const QString &albumArt)
{
    if (songId <= 0) {
        emit searchFailed("无效的歌曲ID");
        return;
    }

    m_isSearching = true;
    emit searchingChanged();

    // 2026-05-20: 网易云直链已失效（返回404），改为通过API获取真实播放URL
    QUrl url(m_apiServer + "/song/url");
    QUrlQuery query;
    query.addQueryItem("id", QString::number(songId));
    url.setQuery(query);

    qDebug() << "[OnlineMusic] fetchUrlById calling API for:" << title << "id:" << songId;

    QNetworkRequest request(url);
    QNetworkReply *reply = m_networkManager->get(request);
    m_pendingRequests[reply] = "fetchurl_" + QString::number(songId);

    // 暂存歌曲信息，等响应回来再emit
    QVariantMap info;
    info["title"] = title;
    info["artist"] = artist;
    info["duration"] = duration;
    info["albumArt"] = albumArt;
    m_pendingFetchUrlData[reply] = info;

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onFetchUrlReply(reply);
    });
}

void OnlineMusicService::getUrlById(int songId, const QString &title, const QString &artist, int duration, const QString &albumArt)
{
    if (songId <= 0) return;

    m_isSearching = true;
    emit searchingChanged();

    m_currentRequestId++;
    qDebug() << "[OnlineMusic] getUrlById request #" << m_currentRequestId << songId << title << "-" << artist;

    // 2026-05-20: 与fetchUrlById使用相同的API获取逻辑
    QUrl url(m_apiServer + "/song/url");
    QUrlQuery query;
    query.addQueryItem("id", QString::number(songId));
    url.setQuery(query);

    QNetworkRequest request(url);
    QNetworkReply *reply = m_networkManager->get(request);
    m_pendingRequests[reply] = "fetchurl_" + QString::number(songId);

    QVariantMap info;
    info["title"] = title;
    info["artist"] = artist;
    info["duration"] = duration;
    info["albumArt"] = albumArt;
    m_pendingFetchUrlData[reply] = info;

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onFetchUrlReply(reply);
    });
}

void OnlineMusicService::onLyricReply(QNetworkReply *reply)
{
    QString requestType = m_pendingRequests.take(reply);

    if (reply->error() != QNetworkReply::NoError) {
        qWarning() << "[OnlineMusic] Lyric error:" << reply->errorString();
        emit lyricFailed(reply->errorString());
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);

    if (doc.isNull()) {
        emit lyricFailed("parse error");
        reply->deleteLater();
        return;
    }

    QJsonObject root = doc.object();
    QString lrc;
    if (root.contains("lrc")) {
        lrc = root["lrc"].toObject()["lyric"].toString();
    } else if (root.contains("lyric")) {
        lrc = root["lyric"].toString();
    }

    QString songId = requestType.startsWith("lyric_") ? requestType.mid(6) : "";
    if (!lrc.isEmpty()) {
        emit lyricReady(songId, lrc);
        qDebug() << "[OnlineMusic] Lyric fetched for" << songId << ":" << lrc.length() << "chars";
    } else {
        emit lyricFailed("empty lyric");
    }

    reply->deleteLater();
}

void OnlineMusicService::onFetchUrlReply(QNetworkReply *reply)
{
    QString requestType = m_pendingRequests.take(reply);
    QVariantMap info = m_pendingFetchUrlData.take(reply);

    if (reply->error() != QNetworkReply::NoError) {
        QString error = reply->errorString();
        qWarning() << "[OnlineMusic] Fetch URL error:" << error;

        // 如果是连接类错误，尝试切换API服务器
        if (error.contains("host", Qt::CaseInsensitive) ||
            error.contains("not found", Qt::CaseInsensitive) ||
            error.contains("TLS", Qt::CaseInsensitive)) {
            tryNextApiServer();
        }

        emit searchFailed("获取播放链接失败: " + error);
        m_isSearching = false;
        emit searchingChanged();
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);

    if (doc.isNull()) {
        emit searchFailed("解析播放链接失败");
        m_isSearching = false;
        emit searchingChanged();
        reply->deleteLater();
        return;
    }

    QJsonArray urlData = doc.object()["data"].toArray();
    if (!urlData.isEmpty()) {
        QJsonObject first = urlData.first().toObject();
        QString songUrl = first["url"].toString();
        int fee = first["fee"].toInt(-1);
        int code = first["code"].toInt(0);

        if (!songUrl.isEmpty() && code == 200) {
            // 从 requestType "fetchurl_12345" 中提取 songId
            QString songId;
            if (requestType.startsWith("fetchurl_")) {
                songId = requestType.mid(9); // 跳过 "fetchurl_"
            } else if (requestType.startsWith("searchgeturl_")) {
                songId = requestType.mid(14); // 跳过 "searchgeturl_"
            }
            qDebug() << "[OnlineMusic] Got real play URL, fee=" << fee
                     << "url=" << songUrl.left(60) << "songId=" << songId;
            emit searchAndGetUrlCompleted(
                songUrl,
                info["title"].toString(),
                info["artist"].toString(),
                info["duration"].toInt(),
                info["albumArt"].toString(),
                songId
            );
        } else {
            qWarning() << "[OnlineMusic] API returned empty URL, fee=" << fee << "code=" << code;
            emit searchFailed("该歌曲暂无法播放（可能是VIP歌曲或无版权）");
        }
    } else {
        emit searchFailed("未找到播放链接");
    }

    m_isSearching = false;
    emit searchingChanged();
    reply->deleteLater();
}

// ========== 辅助方法 ==========

QVariantMap OnlineMusicService::parseNeteaseSong(const QJsonObject &obj)
{
    QVariantMap song;

    song["id"] = QString::number(obj["id"].toInt());
    song["title"] = obj["name"].toString();
    song["songId"] = obj["id"].toInt();

    // 艺术家
    QJsonArray artists = obj["ar"].toArray();
    if (artists.isEmpty()) {
        artists = obj["artists"].toArray();
    }
    QStringList artistNames;
    for (const QJsonValue &a : artists) {
        artistNames.append(a.toObject()["name"].toString());
    }
    song["artist"] = artistNames.join(" / ");

    // 专辑
    QJsonObject album = obj["al"].toObject();
    if (album.isEmpty()) {
        album = obj["album"].toObject();
    }
    song["album"] = album["name"].toString();

    // 封面URL - 直接使用网易云图片服务器（weserv.nl 代理可能不可用）
    QString coverUrl = album["picUrl"].toString();
    if (coverUrl.isEmpty()) {
        QString picId = album["pic_str"].toString();
        if (picId.isEmpty()) picId = QString::number(album["pic"].toInt());
        if (!picId.isEmpty() && picId != "0") {
            coverUrl = QString("https://p2.music.126.net/%1/%2.jpg")
                .arg(picId.left(8), picId);
        }
    }
    // 2026-05-21: 不再使用 weserv.nl 代理（网络不稳定），直接用网易云原图
    song["albumArt"] = coverUrl;
    song["coverUrl"] = coverUrl;

    // 时长（毫秒转秒）
    int durationMs = obj["dt"].toInt();
    if (durationMs == 0) durationMs = obj["duration"].toInt();
    song["duration"] = durationMs / 1000;
    song["durationMs"] = durationMs;

    // fee字段: 0=免费, 1=VIP, 8=免费低音质 (用于过滤可播放歌曲)
    int fee = obj["fee"].toInt();
    song["fee"] = fee;
    song["isFree"] = (fee == 0 || fee == 8);
    song["isVip"] = (fee == 1);

    // 标记为在线歌曲
    song["isOnline"] = true;
    song["filePath"] = "";  // 在线歌曲没有本地路径

    return song;
}

QString OnlineMusicService::emotionToKeyword(const QString &emotion)
{
    // 将情绪映射为搜索关键词
    static QMap<QString, QString> emotionKeywords = {
        {"happy", "欢快 开心 快乐"},
        {"sad", "伤感 悲伤 忧伤"},
        {"calm", "安静 轻音乐 纯音乐 舒缓"},
        {"energetic", "动感 热血 激昂 运动"},
        {"romantic", "浪漫 情歌 温柔 甜蜜"},
        {"melancholy", "忧郁 怀念 孤独"}
    };

    return emotionKeywords.value(emotion, "流行 热门");
}
