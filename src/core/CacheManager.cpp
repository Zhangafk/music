#include "CacheManager.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDebug>
#include <QStandardPaths>

const QString CacheManager::KEY_PREFIX = "mel:mind:";

CacheManager::CacheManager(QObject *parent)
    : QObject(parent)
    , m_redis(new RedisClient(this))
{
    // 监听 Redis 连接状态
    connect(m_redis, &RedisClient::connectionStateChanged, this, [this](bool connected) {
        qDebug() << "[Cache] Redis" << (connected ? "connected" : "disconnected");
        if (connected) {
            m_redis->ping();
        }
        emit redisStatusChanged(connected);
    });

    connect(m_redis, &RedisClient::errorOccurred, this, [this](const QString &error) {
        // 连接被拒绝是预期行为，不打印warning
        if (error.contains("refused") || error.contains("拒绝")) {
            qDebug() << "[Cache] Redis not available, using local cache only";
        } else {
            qWarning() << "[Cache] Redis error:" << error;
        }
    });
}

CacheManager::~CacheManager()
{
}

// ========== Redis 连接管理 ==========

void CacheManager::connectRedis(const QString &host, int port)
{
    m_redisHost = host;
    m_redisPort = port;
    m_redis->connectToHost(host, port);
}

void CacheManager::disconnectRedis()
{
    m_redis->disconnectFromHost();
}

void CacheManager::setRedisAuth(const QString &password)
{
    m_redis->auth(password);
}

void CacheManager::pingRedis()
{
    m_redis->ping();
}

// ========== Key 构建 ==========

QString CacheManager::makeKey(const QString &type, const QString &id) const
{
    if (id.isEmpty()) return KEY_PREFIX + type;
    return KEY_PREFIX + type + ":" + id;
}

// ========== L1 内存缓存 ==========

bool CacheManager::isMemoryCacheValid(const QString &key) const
{
    if (!m_memoryCache.contains(key)) return false;
    if (!m_memoryCacheExpiry.contains(key)) return true; // 永不过期
    return QDateTime::currentDateTime() < m_memoryCacheExpiry[key];
}

void CacheManager::setMemoryCache(const QString &key, const QVariant &value, int ttlSeconds)
{
    m_memoryCache[key] = value;
    if (ttlSeconds > 0) {
        m_memoryCacheExpiry[key] = QDateTime::currentDateTime().addSecs(ttlSeconds);
    } else {
        m_memoryCacheExpiry.remove(key);
    }
}

QVariant CacheManager::getMemoryCache(const QString &key) const
{
    if (isMemoryCacheValid(key)) {
        return m_memoryCache.value(key);
    }
    return QVariant();
}

// ========== L3 本地JSON文件缓存 ==========

QString CacheManager::cacheFilePath() const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/cache";
    QDir().mkpath(dir);
    return dir;
}

void CacheManager::saveLocalCache(const QString &key, const QByteArray &data)
{
    QString safeName = QString(key).replace(":", "_").replace("/", "_");
    QString path = cacheFilePath() + "/" + safeName + ".json";
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(data);
        file.close();
    }
}

QByteArray CacheManager::loadLocalCache(const QString &key) const
{
    QString safeName = QString(key).replace(":", "_").replace("/", "_");
    QString path = cacheFilePath() + "/" + safeName + ".json";
    QFile file(path);
    if (file.exists() && file.open(QIODevice::ReadOnly)) {
        QByteArray data = file.readAll();
        file.close();
        return data;
    }
    return QByteArray();
}

// ========== 推荐缓存 ==========

void CacheManager::saveAIRecommendations(const QVariantList &songs, const QString &date)
{
    QString key = makeKey("rec", date);

    // L1: 内存缓存 (24h TTL)
    setMemoryCache(key, songs, 86400);

    // L2: Redis (24h TTL)
    if (m_redis->isConnected()) {
        m_redis->setJson(key, songs, 86400);
    }

    // L3: 本地文件
    saveLocalCache(key, QJsonDocument(QJsonArray::fromVariantList(songs)).toJson(QJsonDocument::Compact));

    qDebug() << "[Cache] Saved AI recommendations:" << songs.size() << "songs, key:" << key;
}

void CacheManager::getAIRecommendations(const QString &date,
                                        std::function<void(const QVariantList &)> onHit,
                                        std::function<void()> onMiss)
{
    QString key = makeKey("rec", date);

    // L1: 内存缓存
    QVariant cached = getMemoryCache(key);
    if (cached.isValid() && !cached.isNull()) {
        m_l1HitCount++;
        emit cacheHit(key);
        onHit(cached.toList());
        return;
    }
    m_l1MissCount++;

    // L2: Redis
    if (m_redis->isConnected()) {
        m_redis->getJson(key, [this, key, onHit, onMiss](const QVariant &result) {
            if (result.isValid() && !result.isNull()) {
                // 回填 L1
                setMemoryCache(key, result, 86400);
                emit cacheHit(key);
                onHit(result.toList());
            } else {
                // L3: 本地文件
                QByteArray local = loadLocalCache(key);
                if (!local.isEmpty()) {
                    QJsonDocument doc = QJsonDocument::fromJson(local);
                    if (doc.isArray()) {
                        QVariantList list = doc.array().toVariantList();
                        setMemoryCache(key, list, 86400);
                        emit cacheHit(key);
                        onHit(list);
                        return;
                    }
                }
                emit cacheMiss(key);
                if (onMiss) onMiss();
            }
        });
        return;
    }

    // Redis 不可用，尝试本地文件
    QByteArray local = loadLocalCache(key);
    if (!local.isEmpty()) {
        QJsonDocument doc = QJsonDocument::fromJson(local);
        if (doc.isArray()) {
            QVariantList list = doc.array().toVariantList();
            setMemoryCache(key, list, 86400);
            emit cacheHit(key);
            onHit(list);
            return;
        }
    }

    emit cacheMiss(key);
    if (onMiss) onMiss();
}

void CacheManager::saveDailyRecommendations(const QVariantList &songs, const QString &date)
{
    QString key = makeKey("daily", date);
    setMemoryCache(key, songs, 86400);
    if (m_redis->isConnected()) {
        m_redis->setJson(key, songs, 86400);
    }
    saveLocalCache(key, QJsonDocument(QJsonArray::fromVariantList(songs)).toJson(QJsonDocument::Compact));
}

void CacheManager::getDailyRecommendations(const QString &date,
                                            std::function<void(const QVariantList &)> onHit,
                                            std::function<void()> onMiss)
{
    // 复用 getAIRecommendations 的逻辑，只是 key 不同
    QString key = makeKey("daily", date);

    QVariant cached = getMemoryCache(key);
    if (cached.isValid() && !cached.isNull()) {
        m_l1HitCount++;
        emit cacheHit(key);
        onHit(cached.toList());
        return;
    }
    m_l1MissCount++;

    if (m_redis->isConnected()) {
        m_redis->getJson(key, [this, key, onHit, onMiss](const QVariant &result) {
            if (result.isValid() && !result.isNull()) {
                setMemoryCache(key, result, 86400);
                emit cacheHit(key);
                onHit(result.toList());
            } else {
                QByteArray local = loadLocalCache(key);
                if (!local.isEmpty()) {
                    QJsonDocument doc = QJsonDocument::fromJson(local);
                    if (doc.isArray()) {
                        QVariantList list = doc.array().toVariantList();
                        setMemoryCache(key, list, 86400);
                        emit cacheHit(key);
                        onHit(list);
                        return;
                    }
                }
                emit cacheMiss(key);
                if (onMiss) onMiss();
            }
        });
        return;
    }

    QByteArray local = loadLocalCache(key);
    if (!local.isEmpty()) {
        QJsonDocument doc = QJsonDocument::fromJson(local);
        if (doc.isArray()) {
            QVariantList list = doc.array().toVariantList();
            setMemoryCache(key, list, 86400);
            emit cacheHit(key);
            onHit(list);
            return;
        }
    }

    emit cacheMiss(key);
    if (onMiss) onMiss();
}

void CacheManager::saveEmotionRecommendations(const QString &emotion, const QVariantList &songs)
{
    QString key = makeKey("emotion", emotion);
    setMemoryCache(key, songs, 21600); // 6小时
    if (m_redis->isConnected()) {
        m_redis->setJson(key, songs, 21600);
    }
}

void CacheManager::getEmotionRecommendations(const QString &emotion,
                                              std::function<void(const QVariantList &)> onHit,
                                              std::function<void()> onMiss)
{
    QString key = makeKey("emotion", emotion);

    QVariant cached = getMemoryCache(key);
    if (cached.isValid() && !cached.isNull()) {
        m_l1HitCount++;
        emit cacheHit(key);
        onHit(cached.toList());
        return;
    }
    m_l1MissCount++;

    if (m_redis->isConnected()) {
        m_redis->getJson(key, [this, key, onHit, onMiss](const QVariant &result) {
            if (result.isValid() && !result.isNull()) {
                setMemoryCache(key, result, 21600);
                emit cacheHit(key);
                onHit(result.toList());
            } else {
                emit cacheMiss(key);
                if (onMiss) onMiss();
            }
        });
        return;
    }

    emit cacheMiss(key);
    if (onMiss) onMiss();
}

void CacheManager::clearRecommendationCache()
{
    // 清除内存中所有推荐相关的key
    QStringList keysToRemove;
    for (auto it = m_memoryCache.begin(); it != m_memoryCache.end(); ++it) {
        if (it.key().contains(KEY_PREFIX + "rec") ||
            it.key().contains(KEY_PREFIX + "daily") ||
            it.key().contains(KEY_PREFIX + "emotion")) {
            keysToRemove.append(it.key());
        }
    }
    for (const QString &k : keysToRemove) {
        m_memoryCache.remove(k);
        m_memoryCacheExpiry.remove(k);
    }

    qDebug() << "[Cache] Cleared recommendation cache, removed" << keysToRemove.size() << "keys";
}

// ========== 评论缓存 ==========

void CacheManager::saveComments(const QVariantList &data)
{
    QString key = makeKey("comments", "");
    setMemoryCache(key, data, 3600); // 1小时
    if (m_redis->isConnected()) {
        m_redis->setJson(key, data, 3600);
    }
    saveLocalCache(key, QJsonDocument(QJsonArray::fromVariantList(data)).toJson(QJsonDocument::Compact));
}

void CacheManager::getComments(std::function<void(const QVariantList &)> onHit,
                                std::function<void()> onMiss)
{
    QString key = makeKey("comments", "");

    QVariant cached = getMemoryCache(key);
    if (cached.isValid() && !cached.isNull()) {
        m_l1HitCount++;
        emit cacheHit(key);
        onHit(cached.toList());
        return;
    }
    m_l1MissCount++;

    if (m_redis->isConnected()) {
        m_redis->getJson(key, [this, key, onHit, onMiss](const QVariant &result) {
            if (result.isValid() && !result.isNull()) {
                setMemoryCache(key, result, 3600);
                emit cacheHit(key);
                onHit(result.toList());
            } else {
                emit cacheMiss(key);
                if (onMiss) onMiss();
            }
        });
        return;
    }

    emit cacheMiss(key);
    if (onMiss) onMiss();
}

void CacheManager::invalidateComments()
{
    QString key = makeKey("comments", "");
    m_memoryCache.remove(key);
    m_memoryCacheExpiry.remove(key);
    if (m_redis->isConnected()) {
        m_redis->del(key);
    }
}

// ========== 搜索缓存 ==========

// ========== 会话与用户缓存 ==========

void CacheManager::saveSession(const QString &token, const QVariantMap &data, int ttlSeconds)
{
    QString key = makeKey("session", token);
    setMemoryCache(key, data, ttlSeconds);
    if (m_redis->isConnected()) {
        m_redis->setJson(key, data, ttlSeconds);
    }
}

void CacheManager::getSession(const QString &token,
                               std::function<void(const QVariantMap &)> onHit,
                               std::function<void()> onMiss)
{
    QString key = makeKey("session", token);
    QVariant cached = getMemoryCache(key);
    if (cached.isValid() && !cached.isNull()) {
        onHit(cached.toMap());
        return;
    }
    if (m_redis->isConnected()) {
        m_redis->getJson(key, [this, key, onHit, onMiss](const QVariant &result) {
            if (result.isValid() && !result.isNull()) {
                setMemoryCache(key, result, 604800);
                onHit(result.toMap());
            } else {
                if (onMiss) onMiss();
            }
        });
        return;
    }
    if (onMiss) onMiss();
}

void CacheManager::invalidateSession(const QString &token)
{
    QString key = makeKey("session", token);
    m_memoryCache.remove(key);
    m_memoryCacheExpiry.remove(key);
    if (m_redis->isConnected()) {
        m_redis->del(key);
    }
}

void CacheManager::saveUserInfo(int userId, const QVariantMap &data, int ttlSeconds)
{
    QString key = makeKey("user", QString::number(userId));
    setMemoryCache(key, data, ttlSeconds);
    if (m_redis->isConnected()) {
        m_redis->setJson(key, data, ttlSeconds);
    }
}

void CacheManager::getUserInfo(int userId,
                                std::function<void(const QVariantMap &)> onHit,
                                std::function<void()> onMiss)
{
    QString key = makeKey("user", QString::number(userId));
    QVariant cached = getMemoryCache(key);
    if (cached.isValid() && !cached.isNull()) {
        onHit(cached.toMap());
        return;
    }
    if (m_redis->isConnected()) {
        m_redis->getJson(key, [this, key, onHit, onMiss](const QVariant &result) {
            if (result.isValid() && !result.isNull()) {
                setMemoryCache(key, result, 3600);
                onHit(result.toMap());
            } else {
                if (onMiss) onMiss();
            }
        });
        return;
    }
    if (onMiss) onMiss();
}

void CacheManager::saveSearchResult(const QString &keyword, const QVariantList &songs)
{
    // 简单hash作为key一部分
    QString key = makeKey("search", keyword.toLower().trimmed());
    setMemoryCache(key, songs, 1800); // 30分钟
    if (m_redis->isConnected()) {
        m_redis->setJson(key, songs, 1800);
    }
}

void CacheManager::getSearchResult(const QString &keyword,
                                    std::function<void(const QVariantList &)> onHit,
                                    std::function<void()> onMiss)
{
    QString key = makeKey("search", keyword.toLower().trimmed());

    QVariant cached = getMemoryCache(key);
    if (cached.isValid() && !cached.isNull()) {
        m_l1HitCount++;
        emit cacheHit(key);
        onHit(cached.toList());
        return;
    }
    m_l1MissCount++;

    if (m_redis->isConnected()) {
        m_redis->getJson(key, [this, key, onHit, onMiss](const QVariant &result) {
            if (result.isValid() && !result.isNull()) {
                setMemoryCache(key, result, 1800);
                emit cacheHit(key);
                onHit(result.toList());
            } else {
                emit cacheMiss(key);
                if (onMiss) onMiss();
            }
        });
        return;
    }

    emit cacheMiss(key);
    if (onMiss) onMiss();
}

// ========== 歌曲URL缓存 ==========

void CacheManager::saveSongUrl(const QString &songId, const QString &url)
{
    QString key = makeKey("url", songId);
    setMemoryCache(key, url, 1800); // 30分钟
    if (m_redis->isConnected()) {
        m_redis->set(key, url, 1800);
    }
}

void CacheManager::getSongUrl(const QString &songId,
                               std::function<void(const QString &)> onHit,
                               std::function<void()> onMiss)
{
    QString key = makeKey("url", songId);

    QVariant cached = getMemoryCache(key);
    if (cached.isValid() && !cached.isNull() && !cached.toString().isEmpty()) {
        m_l1HitCount++;
        emit cacheHit(key);
        onHit(cached.toString());
        return;
    }
    m_l1MissCount++;

    if (m_redis->isConnected()) {
        m_redis->get(key, [this, key, onHit, onMiss](const QVariant &result) {
            if (result.isValid() && !result.isNull()) {
                setMemoryCache(key, result.toString(), 1800);
                emit cacheHit(key);
                onHit(result.toString());
            } else {
                emit cacheMiss(key);
                if (onMiss) onMiss();
            }
        });
        return;
    }

    emit cacheMiss(key);
    if (onMiss) onMiss();
}

// ========== 通用操作 ==========

void CacheManager::clearAllCache()
{
    m_memoryCache.clear();
    m_memoryCacheExpiry.clear();
    m_l1HitCount = 0;
    m_l1MissCount = 0;

    if (m_redis->isConnected()) {
        // 使用 SCAN + DEL 来清除 mel:mind:* 的所有key
        // 简化处理：直接清除当前数据库
        // 实际生产中应该用 SCAN 避免阻塞
        qDebug() << "[Cache] All cache cleared (memory). Redis cache uses TTL expiry.";
    }

    emit statsChanged();
    qDebug() << "[Cache] All cache cleared";
}
