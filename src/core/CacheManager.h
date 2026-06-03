#ifndef CACHEMANAGER_H
#define CACHEMANAGER_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QDateTime>
#include <functional>
#include "RedisClient.h"

/**
 * @brief 缓存管理器 - L1 本地内存 + L2 Redis 两级缓存
 *
 * 架构:
 *   读取: 内存 → Redis → 本地JSON文件 → 回调miss
 *   写入: 内存 + Redis(异步) + 本地JSON(异步)
 *
 * 缓存 Key 设计:
 *   mel:mind:rec:{date}         - AI推荐结果 (TTL: 24h)
 *   mel:mind:daily:{date}      - 每日推荐 (TTL: 24h)
 *   mel:mind:emotion:{type}     - 情绪推荐 (TTL: 6h)
 *   mel:mind:comments           - 评论数据 (TTL: 1h)
 *   mel:mind:search:{keyword}   - 搜索结果 (TTL: 30min)
 *   mel:mind:url:{songId}       - 歌曲URL (TTL: 30min)
 *   mel:mind:session:{token}    - 用户会话 (TTL: 7d)
 *   mel:mind:user:{userId}      - 用户信息 (TTL: 1h)
 */
class CacheManager : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool redisConnected READ redisConnected NOTIFY redisStatusChanged)
    Q_PROPERTY(QString redisHost READ redisHost WRITE setRedisHost NOTIFY redisHostChanged)
    Q_PROPERTY(int redisPort READ redisPort WRITE setRedisPort NOTIFY redisPortChanged)
    Q_PROPERTY(int hitCount READ hitCount NOTIFY statsChanged)
    Q_PROPERTY(int missCount READ missCount NOTIFY statsChanged)

public:
    explicit CacheManager(QObject *parent = nullptr);
    ~CacheManager();

    // Redis 连接配置
    Q_INVOKABLE void connectRedis(const QString &host, int port);
    Q_INVOKABLE void disconnectRedis();
    Q_INVOKABLE void setRedisAuth(const QString &password);
    bool redisConnected() const { return m_redis && m_redis->isConnected(); }
    QString redisHost() const { return m_redisHost; }
    int redisPort() const { return m_redisPort; }
    void setRedisHost(const QString &h) { m_redisHost = h; }
    void setRedisPort(int p) { m_redisPort = p; }
    int hitCount() const { return m_l1HitCount + (m_redis ? m_redis->hitCount() : 0); }
    int missCount() const { return m_l1MissCount + (m_redis ? m_redis->missCount() : 0); }

    // ========== 推荐缓存 ==========

    /** 保存AI推荐到缓存 */
    void saveAIRecommendations(const QVariantList &songs, const QString &date);

    /** 读取AI推荐（先查内存→Redis→回调miss） */
    void getAIRecommendations(const QString &date,
                              std::function<void(const QVariantList &)> onHit,
                              std::function<void()> onMiss = nullptr);

    /** 保存每日推荐 */
    void saveDailyRecommendations(const QVariantList &songs, const QString &date);

    /** 读取每日推荐 */
    void getDailyRecommendations(const QString &date,
                                 std::function<void(const QVariantList &)> onHit,
                                 std::function<void()> onMiss = nullptr);

    /** 保存情绪推荐 */
    void saveEmotionRecommendations(const QString &emotion, const QVariantList &songs);

    /** 读取情绪推荐 */
    void getEmotionRecommendations(const QString &emotion,
                                    std::function<void(const QVariantList &)> onHit,
                                    std::function<void()> onMiss = nullptr);

    /** 清除推荐缓存 */
    Q_INVOKABLE void clearRecommendationCache();

    // ========== 评论缓存 ==========

    /** 保存评论数据到缓存 */
    void saveComments(const QVariantList &data);

    /** 读取评论数据 */
    void getComments(std::function<void(const QVariantList &)> onHit,
                     std::function<void()> onMiss = nullptr);

    /** 使评论缓存失效 */
    Q_INVOKABLE void invalidateComments();

    // ========== 搜索缓存 ==========

    /** 保存搜索结果 */
    void saveSearchResult(const QString &keyword, const QVariantList &songs);

    /** 读取搜索结果 */
    void getSearchResult(const QString &keyword,
                         std::function<void(const QVariantList &)> onHit,
                         std::function<void()> onMiss = nullptr);

    // ========== 歌曲URL缓存 ==========

    /** 保存歌曲URL */
    void saveSongUrl(const QString &songId, const QString &url);

    /** 读取歌曲URL */
    void getSongUrl(const QString &songId,
                    std::function<void(const QString &)> onHit,
                    std::function<void()> onMiss = nullptr);

    // ========== 通用操作 ==========

    Q_INVOKABLE void clearAllCache();
    Q_INVOKABLE void pingRedis();

    // ========== 会话与用户缓存 ==========

    /** 保存用户会话（token → user_id/username/nickname） */
    void saveSession(const QString &token, const QVariantMap &data, int ttlSeconds = 604800);

    /** 获取用户会话 */
    void getSession(const QString &token,
                    std::function<void(const QVariantMap &)> onHit,
                    std::function<void()> onMiss = nullptr);

    /** 使会话失效 */
    void invalidateSession(const QString &token);

    /** 保存用户信息缓存 */
    void saveUserInfo(int userId, const QVariantMap &data, int ttlSeconds = 3600);

    /** 获取用户信息缓存 */
    void getUserInfo(int userId,
                     std::function<void(const QVariantMap &)> onHit,
                     std::function<void()> onMiss = nullptr);

signals:
    void redisStatusChanged(bool connected);
    void redisHostChanged();
    void redisPortChanged();
    void statsChanged();
    void cacheHit(const QString &key);
    void cacheMiss(const QString &key);

private:
    // L1 内存缓存
    QVariantMap m_memoryCache;
    QMap<QString, QDateTime> m_memoryCacheExpiry;

    // L2 Redis
    RedisClient *m_redis = nullptr;
    QString m_redisHost = "127.0.0.1";
    int m_redisPort = 6379;

    // 统计
    int m_l1HitCount = 0;
    int m_l1MissCount = 0;

    // Key 前缀
    static const QString KEY_PREFIX;

    // 辅助方法
    QString makeKey(const QString &type, const QString &id) const;
    bool isMemoryCacheValid(const QString &key) const;
    void setMemoryCache(const QString &key, const QVariant &value, int ttlSeconds = 0);
    QVariant getMemoryCache(const QString &key) const;

    // 本地JSON文件缓存（L3，Redis不可用时的降级方案）
    QString cacheFilePath() const;
    void saveLocalCache(const QString &key, const QByteArray &data);
    QByteArray loadLocalCache(const QString &key) const;
};

#endif // CACHEMANAGER_H
