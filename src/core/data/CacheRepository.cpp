#include "CacheRepository.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QUuid>
#include <QCryptographicHash>
#include <QDebug>

CacheRepository::CacheRepository(QObject *parent)
    : QObject(parent) {
}

bool CacheRepository::put(const CacheEntry &entry) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) {
        emit errorOccurred("Database not connected");
        return false;
    }
    
    QString cacheKey = entry.cacheKey.isEmpty()
        ? generateKey(entry.userId, entry.profileId, entry.algorithmType, {})
        : entry.cacheKey;
    
    QSqlQuery query(db);
    query.prepare(R"(
        INSERT OR REPLACE INTO recommendations_cache 
        (cache_key, user_id, profile_id, algorithm_type, data_json, created_at, expires_at, hit_count)
        VALUES (?, ?, ?, ?, ?, CURRENT_TIMESTAMP, ?, 0)
    )");
    
    query.addBindValue(cacheKey);
    query.addBindValue(entry.userId);
    query.addBindValue(entry.profileId);
    query.addBindValue(entry.algorithmType);
    query.addBindValue(QJsonDocument(entry.data).toJson());
    query.addBindValue(entry.expiresAt.toString(Qt::ISODate));
    
    if (!query.exec()) {
        emit errorOccurred("Cache put failed: " + query.lastError().text());
        return false;
    }
    
    return true;
}

CacheEntry CacheRepository::get(const QString &cacheKey) {
    CacheEntry result;
    result.cacheKey = cacheKey;
    
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) {
        emit cacheMiss(cacheKey);
        return result;
    }
    
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT * FROM recommendations_cache 
        WHERE cache_key = ? AND expires_at > CURRENT_TIMESTAMP
    )");
    query.addBindValue(cacheKey);
    
    if (query.exec() && query.next()) {
        result = queryToEntry(query);
        incrementHitCount(cacheKey);
        emit cacheHit(cacheKey);
    } else {
        emit cacheMiss(cacheKey);
    }
    
    return result;
}

bool CacheRepository::exists(const QString &cacheKey) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT COUNT(*) FROM recommendations_cache 
        WHERE cache_key = ? AND expires_at > CURRENT_TIMESTAMP
    )");
    query.addBindValue(cacheKey);
    
    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }
    
    return false;
}

bool CacheRepository::remove(const QString &cacheKey) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QSqlQuery query(db);
    query.prepare("DELETE FROM recommendations_cache WHERE cache_key = ?");
    query.addBindValue(cacheKey);
    
    if (query.exec()) {
        emit cacheEvicted(cacheKey);
        return true;
    }
    
    return false;
}

bool CacheRepository::touch(const QString &cacheKey, int extendSeconds) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QDateTime newExpiry = QDateTime::currentDateTime().addSecs(extendSeconds);
    
    QSqlQuery query(db);
    query.prepare("UPDATE recommendations_cache SET expires_at = ? WHERE cache_key = ?");
    query.addBindValue(newExpiry.toString(Qt::ISODate));
    query.addBindValue(cacheKey);
    
    return query.exec();
}

void CacheRepository::incrementHitCount(const QString &cacheKey) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return;
    
    QSqlQuery query(db);
    query.prepare("UPDATE recommendations_cache SET hit_count = hit_count + 1 WHERE cache_key = ?");
    query.addBindValue(cacheKey);
    query.exec();
}

QList<CacheEntry> CacheRepository::getByUser(const QString &userId, const QString &profileId) {
    QList<CacheEntry> results;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return results;
    
    QSqlQuery query(db);
    
    if (profileId.isEmpty()) {
        query.prepare(R"(
            SELECT * FROM recommendations_cache 
            WHERE user_id = ? AND expires_at > CURRENT_TIMESTAMP
            ORDER BY created_at DESC
        )");
        query.addBindValue(userId);
    } else {
        query.prepare(R"(
            SELECT * FROM recommendations_cache 
            WHERE user_id = ? AND profile_id = ? AND expires_at > CURRENT_TIMESTAMP
            ORDER BY created_at DESC
        )");
        query.addBindValue(userId);
        query.addBindValue(profileId);
    }
    
    if (query.exec()) {
        while (query.next()) {
            results.append(queryToEntry(query));
        }
    }
    
    return results;
}

QList<CacheEntry> CacheRepository::getExpiredEntries() {
    QList<CacheEntry> results;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return results;
    
    QSqlQuery query(db);
    query.prepare("SELECT * FROM recommendations_cache WHERE expires_at <= CURRENT_TIMESTAMP");
    
    if (query.exec()) {
        while (query.next()) {
            results.append(queryToEntry(query));
        }
    }
    
    return results;
}

int CacheRepository::cleanExpired() {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return 0;
    
    QSqlQuery query(db);
    query.prepare("DELETE FROM recommendations_cache WHERE expires_at <= CURRENT_TIMESTAMP");
    
    if (query.exec()) {
        int deleted = query.numRowsAffected();
        qDebug() << "[CacheRepository] Cleaned" << deleted << "expired entries";
        return deleted;
    }
    
    return 0;
}

int CacheRepository::cleanAll() {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return 0;
    
    QSqlQuery query(db);
    query.prepare("DELETE FROM recommendations_cache");
    
    if (query.exec()) {
        return query.numRowsAffected();
    }
    
    return 0;
}

qint64 CacheRepository::getTotalSize() {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return 0;
    
    QSqlQuery query(db);
    query.exec("SELECT SUM LENGTH(data_json) FROM recommendations_cache");
    
    if (query.next()) {
        return query.value(0).toLongLong();
    }
    
    return 0;
}

int CacheRepository::getCount() {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return 0;
    
    QSqlQuery query(db);
    query.exec("SELECT COUNT(*) FROM recommendations_cache");
    
    if (query.next()) {
        return query.value(0).toInt();
    }
    
    return 0;
}

int CacheRepository::getExpiredCount() {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return 0;
    
    QSqlQuery query(db);
    query.exec("SELECT COUNT(*) FROM recommendations_cache WHERE expires_at <= CURRENT_TIMESTAMP");
    
    if (query.next()) {
        return query.value(0).toInt();
    }
    
    return 0;
}

CacheRepository::Statistics CacheRepository::getStatistics() {
    Statistics stats;
    
    stats.totalEntries = getCount();
    stats.expiredEntries = getExpiredCount();
    stats.totalSizeBytes = getTotalSize();
    
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (db.isOpen()) {
        QSqlQuery oldestQuery(db);
        oldestQuery.exec("SELECT MIN(created_at) FROM recommendations_cache");
        if (oldestQuery.next() && !oldestQuery.value(0).isNull()) {
            stats.oldestEntry = QDateTime::fromString(oldestQuery.value(0).toString(), Qt::ISODate);
        }
        
        QSqlQuery newestQuery(db);
        newestQuery.exec("SELECT MAX(created_at) FROM recommendations_cache");
        if (newestQuery.next() && !newestQuery.value(0).isNull()) {
            stats.newestEntry = QDateTime::fromString(newestQuery.value(0).toString(), Qt::ISODate);
        }
        
        QDateTime todayStart = QDateTime(QDate::currentDate());
        QSqlQuery hitsQuery(db);
        hitsQuery.prepare("SELECT SUM(hit_count) FROM recommendations_cache WHERE created_at >= ?");
        hitsQuery.addBindValue(todayStart.toString(Qt::ISODate));
        if (hitsQuery.exec() && hitsQuery.next()) {
            stats.hitsToday = hitsQuery.value(0).toInt();
        }
    }
    
    return stats;
}

QString CacheRepository::generateKey(const QString &userId, const QString &profileId, 
                                     const QString &algorithmType, const QVariantMap &) const {
    QString raw = QString("%1:%2:%3:%4")
        .arg(userId)
        .arg(profileId)
        .arg(algorithmType)
        .arg(QDateTime::currentMSecsSinceEpoch());
    
    return QCryptographicHash::hash(raw.toUtf8(), QCryptographicHash::Md5).toHex();
}

CacheEntry CacheRepository::queryToEntry(QSqlQuery &query) const {
    CacheEntry entry;
    
    entry.cacheKey = query.value("cache_key").toString();
    entry.userId = query.value("user_id").toString();
    entry.profileId = query.value("profile_id").toString();
    entry.algorithmType = query.value("algorithm_type").toString();
    
    QJsonParseError parseError;
    QJsonDocument dataDoc = QJsonDocument::fromJson(query.value("data_json").toByteArray(), &parseError);
    if (parseError.error == QJsonParseError::NoError) {
        entry.data = dataDoc.object();
    }
    
    entry.createdAt = QDateTime::fromString(query.value("created_at").toString(), Qt::ISODate);
    entry.expiresAt = QDateTime::fromString(query.value("expires_at").toString(), Qt::ISODate);
    entry.hitCount = query.value("hit_count").toInt();
    
    return entry;
}
