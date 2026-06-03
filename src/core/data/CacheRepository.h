#ifndef CACHEREPOSITORY_H
#define CACHEREPOSITORY_H

#include <QObject>
#include <QString>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonDocument>

struct CacheEntry {
    QString cacheKey;
    QString userId;
    QString profileId;
    QString algorithmType;
    QJsonObject data;
    QDateTime createdAt;
    QDateTime expiresAt;
    int hitCount;
};

class CacheRepository : public QObject {
    Q_OBJECT
public:
    explicit CacheRepository(QObject *parent = nullptr);
    
    bool put(const CacheEntry &entry);
    CacheEntry get(const QString &cacheKey);
    bool exists(const QString &cacheKey);
    bool remove(const QString &cacheKey);
    
    bool touch(const QString &cacheKey, int extendSeconds = 3600);
    void incrementHitCount(const QString &cacheKey);
    
    QList<CacheEntry> getByUser(const QString &userId, const QString &profileId = "");
    QList<CacheEntry> getExpiredEntries();
    
    int cleanExpired();
    int cleanAll();
    
    qint64 getTotalSize();
    int getCount();
    int getExpiredCount();
    
    struct Statistics {
        int totalEntries;
        int expiredEntries;
        qint64 totalSizeBytes;
        int hitsToday;
        QDateTime oldestEntry;
        QDateTime newestEntry;
    };
    
    Statistics getStatistics();

signals:
    void cacheHit(const QString &cacheKey);
    void cacheMiss(const QString &cacheKey);
    void cacheEvicted(const QString &cacheKey);
    void errorOccurred(const QString &error);

private:
    QString generateKey(const QString &userId, const QString &profileId, 
                        const QString &algorithmType, const QVariantMap &params) const;
    CacheEntry queryToEntry(QSqlQuery &query) const;
};

#endif // CACHEREPOSITORY_H
