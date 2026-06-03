#include "BehaviorRepository.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QDebug>

BehaviorRepository::BehaviorRepository(QObject *parent)
    : QObject(parent) {
}

bool BehaviorRepository::insertEvent(const BehaviorEventRecord &event) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) {
        emit errorOccurred("Database not connected");
        return false;
    }
    
    QSqlQuery query(db);
    query.prepare(R"(
        INSERT OR REPLACE INTO user_behavior 
        (event_id, song_id, user_id, event_type, timestamp, playback_progress, session_id, metadata)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?)
    )");
    
    query.addBindValue(event.eventId);
    query.addBindValue(event.songId);
    query.addBindValue(event.userId.isEmpty() ? "default" : event.userId);
    query.addBindValue(event.eventType);
    query.addBindValue(event.timestamp.toString(Qt::ISODate));
    query.addBindValue(event.playbackProgress);
    query.addBindValue(event.sessionId);
    query.addBindValue(QJsonDocument::fromVariant(event.metadata).toJson());
    
    if (!query.exec()) {
        emit errorOccurred("Insert behavior event failed: " + query.lastError().text());
        return false;
    }
    
    emit eventInserted(event.eventId);
    return true;
}

bool BehaviorRepository::insertEvents(const QList<BehaviorEventRecord> &events) {
    if (events.isEmpty()) return true;
    
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) {
        emit errorOccurred("Database not connected");
        return false;
    }
    
    if (!db.transaction()) {
        emit errorOccurred("Transaction start failed");
        return false;
    }
    
    for (const auto &event : events) {
        if (!insertEvent(event)) {
            db.rollback();
            return false;
        }
    }
    
    if (!db.commit()) {
        emit errorOccurred("Transaction commit failed: " + db.lastError().text());
        return false;
    }
    
    return true;
}

QList<BehaviorEventRecord> BehaviorRepository::queryEvents(
    const QString &userId,
    const QDateTime &startTime,
    const QDateTime &endTime,
    int eventType,
    int limit,
    int offset
) {
    QList<BehaviorEventRecord> results;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return results;
    
    QString sql = R"(
        SELECT event_id, song_id, user_id, event_type, timestamp, 
               playback_progress, session_id, metadata
        FROM user_behavior
        WHERE user_id = ?
    )";
    QList<QVariant> params {userId.isEmpty() ? "default" : userId};
    
    if (startTime.isValid()) {
        sql += " AND timestamp >= ?";
        params.append(startTime.toString(Qt::ISODate));
    }
    
    if (endTime.isValid()) {
        sql += " AND timestamp <= ?";
        params.append(endTime.toString(Qt::ISODate));
    }
    
    if (eventType >= 0) {
        sql += " AND event_type = ?";
        params.append(eventType);
    }
    
    sql += " ORDER BY timestamp DESC LIMIT ? OFFSET ?";
    params.append(limit);
    params.append(offset);
    
    QSqlQuery query(db);
    query.prepare(sql);
    for (const auto &param : params) {
        query.addBindValue(param);
    }
    
    if (query.exec()) {
        while (query.next()) {
            results.append(recordToEvent(query));
        }
    }
    
    return results;
}

QList<BehaviorEventRecord> BehaviorRepository::queryRecentEvents(
    const QString &userId,
    int limit
) {
    return queryEvents(userId, QDateTime(), QDateTime(), -1, limit, 0);
}

QList<BehaviorEventRecord> BehaviorRepository::queryEventsBySong(
    const QString &songId,
    const QString &userId,
    int limit
) {
    QList<BehaviorEventRecord> results;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return results;
    
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT event_id, song_id, user_id, event_type, timestamp, 
               playback_progress, session_id, metadata
        FROM user_behavior
        WHERE song_id = ? AND user_id = ?
        ORDER BY timestamp DESC
        LIMIT ?
    )");
    
    query.addBindValue(songId);
    query.addBindValue(userId.isEmpty() ? "default" : userId);
    query.addBindValue(limit);
    
    if (query.exec()) {
        while (query.next()) {
            results.append(recordToEvent(query));
        }
    }
    
    return results;
}

QMap<QString, double> BehaviorRepository::getCompletionStats(
    const QString &songId,
    const QString &userId,
    int days
) {
    QMap<QString, double> stats;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return stats;
    
    QDateTime cutoff = QDateTime::currentDateTime().addDays(-days);
    
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT 
            COUNT(CASE WHEN event_type = 2 THEN 1 END) as play_complete_count,
            COUNT(CASE WHEN event_type = 0 THEN 1 END) as play_start_count,
            AVG(CASE WHEN event_type = 2 THEN playback_progress ELSE NULL END) as avg_completion,
            COUNT(*) as total_events
        FROM user_behavior
        WHERE song_id = ? 
          AND user_id = ?
          AND timestamp >= ?
          AND event_type IN (0, 2)
    )");
    
    query.addBindValue(songId);
    query.addBindValue(userId.isEmpty() ? "default" : userId);
    query.addBindValue(cutoff.toString(Qt::ISODate));
    
    if (query.exec() && query.next()) {
        stats["play_complete"] = query.value(0).toDouble();
        stats["play_start"] = query.value(1).toDouble();
        stats["avg_completion"] = query.value(2).toDouble();
        stats["total_events"] = query.value(3).toDouble();
        
        double completionRate = 0.0;
        if (stats["play_start"] > 0) {
            completionRate = stats["play_complete"] / stats["play_start"];
        }
        stats["completion_rate"] = completionRate;
    }
    
    return stats;
}

int BehaviorRepository::getRepeatCount(
    const QString &songId,
    const QString &userId,
    qint64 windowHours
) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return 0;
    
    QDateTime cutoff = QDateTime::currentDateTime().addSecs(-windowHours * 3600);
    
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT COUNT(DISTINCT DATE(timestamp))
        FROM user_behavior
        WHERE song_id = ? 
          AND user_id = ?
          AND timestamp >= ?
          AND event_type = 0
    )");
    
    query.addBindValue(songId);
    query.addBindValue(userId.isEmpty() ? "default" : userId);
    query.addBindValue(cutoff.toString(Qt::ISODate));
    
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    
    return 0;
}

QMap<int, int> BehaviorRepository::getHourlyDistribution(
    const QString &userId,
    int days
) {
    QMap<int, int> distribution;
    for (int i = 0; i < 24; ++i) distribution[i] = 0;
    
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return distribution;
    
    QDateTime cutoff = QDateTime::currentDateTime().addDays(-days);
    
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT CAST(strftime('%H', timestamp) AS INTEGER) as hour, COUNT(*)
        FROM user_behavior
        WHERE user_id = ? AND timestamp >= ? AND event_type = 0
        GROUP BY hour
        ORDER BY hour
    )");
    
    query.addBindValue(userId.isEmpty() ? "default" : userId);
    query.addBindValue(cutoff.toString(Qt::ISODate));
    
    if (query.exec()) {
        while (query.next()) {
            int hour = query.value(0).toInt();
            int count = query.value(1).toInt();
            distribution[hour] = count;
        }
    }
    
    return distribution;
}

QMap<int, int> BehaviorRepository::getWeeklyDistribution(
    const QString &userId,
    int days
) {
    QMap<int, int> distribution;
    for (int i = 1; i <= 7; ++i) distribution[i] = 0;
    
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return distribution;
    
    QDateTime cutoff = QDateTime::currentDateTime().addDays(-days);
    
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT CAST(strftime('%w', timestamp) AS INTEGER) as weekday, COUNT(*)
        FROM user_behavior
        WHERE user_id = ? AND timestamp >= ? AND event_type = 0
        GROUP BY weekday
        ORDER BY weekday
    )");
    
    query.addBindValue(userId.isEmpty() ? "default" : userId);
    query.addBindValue(cutoff.toString(Qt::ISODate));
    
    if (query.exec()) {
        while (query.next()) {
            int weekday = query.value(0).toInt();
            int count = query.value(1).toInt();
            distribution[weekday == 0 ? 7 : weekday] = count;
        }
    }
    
    return distribution;
}

int BehaviorRepository::getTotalEventCount(const QString &userId, int eventType) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return 0;
    
    QString sql = "SELECT COUNT(*) FROM user_behavior WHERE user_id = ?";
    QSqlQuery query(db);
    query.prepare(sql);
    query.addBindValue(userId.isEmpty() ? "default" : userId);
    
    if (eventType >= 0) {
        sql += " AND event_type = ?";
        query.addBindValue(eventType);
    }
    
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    
    return 0;
}

bool BehaviorRepository::deleteOldEvents(int olderThanDays) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QDateTime cutoff = QDateTime::currentDateTime().addDays(-olderThanDays);
    
    QSqlQuery query(db);
    query.prepare("DELETE FROM user_behavior WHERE timestamp < ?");
    query.addBindValue(cutoff.toString(Qt::ISODate));
    
    if (!query.exec()) {
        emit errorOccurred("Delete old events failed: " + query.lastError().text());
        return false;
    }
    
    qDebug() << "[BehaviorRepository] Deleted" << query.numRowsAffected() << "old events";
    return true;
}

BehaviorEventRecord BehaviorRepository::recordToEvent(const QSqlQuery &query) const {
    BehaviorEventRecord record;
    record.eventId = query.value(0).toString();
    record.songId = query.value(1).toString();
    record.userId = query.value(2).toString();
    record.eventType = query.value(3).toInt();
    record.timestamp = QDateTime::fromString(query.value(4).toString(), Qt::ISODate);
    record.playbackProgress = query.value(5).toDouble();
    record.sessionId = query.value(6).toString();

    QJsonParseError parseError;
    QJsonDocument metadataDoc = QJsonDocument::fromJson(query.value(7).toByteArray(), &parseError);
    if (parseError.error == QJsonParseError::NoError) {
        record.metadata = metadataDoc.object().toVariantMap();
    }

    return record;
}
