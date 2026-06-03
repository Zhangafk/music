#include "FeatureRepository.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonArray>
#include <QJsonDocument>
#include <cmath>
#include <QDebug>

QVector<double> AudioFeatureRecord::toVector() const {
    QVector<double> vec(40);
    vec[0] = bpm;
    vec[1] = rhythmRegularity;
    vec[2] = beatStrength;
    vec[3] = keyConfidence;
    vec[4] = static_cast<double>(musicalKey);
    vec[5] = mode;
    vec[6] = energy;
    vec[7] = dynamicRange;
    vec[8] = spectralCentroid;
    vec[9] = spectralBandwidth;
    
    int idx = 10;
    for (int i = 0; i < spectralBands.size() && i < 8; ++i) {
        vec[idx++] = spectralBands[i];
    }
    while (idx < 18) vec[idx++] = 0.0;
    
    vec[18] = danceability;
    vec[19] = acousticness;
    vec[20] = instrumentalness;
    vec[21] = valence;
    vec[22] = arousal;
    
    idx = 23;
    for (int i = 0; i < mfccs.size() && i < 13; ++i) {
        vec[idx++] = mfccs[i];
    }
    while (idx < 36) vec[idx++] = 0.0;
    
    vec[36] = durationSeconds;
    vec[37] = musicalKey;
    vec[38] = mode > 0.5 ? 1.0 : 0.0;
    vec[39] = keyConfidence;
    
    return vec;
}

AudioFeatureRecord AudioFeatureRecord::fromVector(const QString &songId, const QVector<double> &vec) {
    AudioFeatureRecord record;
    record.songId = songId;
    
    if (vec.size() >= 40) {
        record.bpm = vec[0];
        record.rhythmRegularity = vec[1];
        record.beatStrength = vec[2];
        record.keyConfidence = vec[3];
        record.musicalKey = static_cast<int>(vec[4]);
        record.mode = vec[5];
        record.energy = vec[6];
        record.dynamicRange = vec[7];
        record.spectralCentroid = vec[8];
        record.spectralBandwidth = vec[9];
        
        record.spectralBands.resize(8);
        for (int i = 0; i < 8; ++i) {
            record.spectralBands[i] = vec[10 + i];
        }
        
        record.danceability = vec[18];
        record.acousticness = vec[19];
        record.instrumentalness = vec[20];
        record.valence = vec[21];
        record.arousal = vec[22];
        
        record.mfccs.resize(13);
        for (int i = 0; i < 13; ++i) {
            record.mfccs[i] = vec[23 + i];
        }
        
        record.durationSeconds = vec[36];
    }
    
    return record;
}

FeatureRepository::FeatureRepository(QObject *parent)
    : QObject(parent) {
}

bool FeatureRepository::saveFeatures(const AudioFeatureRecord &features) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) {
        emit errorOccurred("Database not connected");
        return false;
    }
    
    QSqlQuery query(db);
    query.prepare(R"(
        INSERT OR REPLACE INTO audio_features (
            song_id, file_path, file_hash, extracted_at, file_modified_at,
            duration_seconds, bpm, rhythm_regularity, beat_strength,
            key_confidence, musical_key, mode, energy, dynamic_range,
            spectral_centroid, spectral_bandwidth,
            spectral_band_0, spectral_band_1, spectral_band_2, spectral_band_3,
            spectral_band_4, spectral_band_5, spectral_band_6, spectral_band_7,
            danceability, acousticness, instrumentalness, valence, arousal,
            mfcc_0, mfcc_1, mfcc_2, mfcc_3, mfcc_4, mfcc_5, mfcc_6, mfcc_7,
            mfcc_8, mfcc_9, mfcc_10, mfcc_11, mfcc_12
        ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
    )");
    
    query.addBindValue(features.songId);
    query.addBindValue(features.filePath);
    query.addBindValue(features.fileHash);
    query.addBindValue(features.extractedAt.toString(Qt::ISODate));
    query.addBindValue(features.fileModifiedAt.toString(Qt::ISODate));
    query.addBindValue(features.durationSeconds);
    query.addBindValue(features.bpm);
    query.addBindValue(features.rhythmRegularity);
    query.addBindValue(features.beatStrength);
    query.addBindValue(features.keyConfidence);
    query.addBindValue(features.musicalKey);
    query.addBindValue(features.mode);
    query.addBindValue(features.energy);
    query.addBindValue(features.dynamicRange);
    query.addBindValue(features.spectralCentroid);
    query.addBindValue(features.spectralBandwidth);
    
    for (int i = 0; i < 8; ++i) {
        query.addBindValue(i < features.spectralBands.size() ? features.spectralBands[i] : 0.0);
    }
    
    query.addBindValue(features.danceability);
    query.addBindValue(features.acousticness);
    query.addBindValue(features.instrumentalness);
    query.addBindValue(features.valence);
    query.addBindValue(features.arousal);
    
    for (int i = 0; i < 13; ++i) {
        query.addBindValue(i < features.mfccs.size() ? features.mfccs[i] : 0.0);
    }
    
    if (!query.exec()) {
        emit errorOccurred("Save features failed: " + query.lastError().text());
        return false;
    }
    
    emit featuresSaved(features.songId);
    return true;
}

bool FeatureRepository::saveFeaturesBatch(const QList<AudioFeatureRecord> &featuresList) {
    if (featuresList.isEmpty()) return true;
    
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    if (!db.transaction()) return false;
    
    for (const auto &features : featuresList) {
        if (!saveFeatures(features)) {
            db.rollback();
            return false;
        }
    }
    
    return db.commit();
}

AudioFeatureRecord FeatureRepository::getFeatures(const QString &songId) {
    AudioFeatureRecord record;
    record.songId = songId;
    
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return record;
    
    QSqlQuery query(db);
    query.prepare("SELECT * FROM audio_features WHERE song_id = ?");
    query.addBindValue(songId);
    
    if (query.exec() && query.next()) {
        record = queryToRecord(query);
    }
    
    return record;
}

bool FeatureRepository::isCached(const QString &songId) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM audio_features WHERE song_id = ?");
    query.addBindValue(songId);
    
    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }
    
    return false;
}

QList<AudioFeatureRecord> FeatureRepository::getFeaturesByBPM(double minBPM, double maxBPM, int limit) {
    QList<AudioFeatureRecord> results;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return results;
    
    QSqlQuery query(db);
    query.prepare("SELECT * FROM audio_features WHERE bpm BETWEEN ? AND ? ORDER BY bpm LIMIT ?");
    query.addBindValue(minBPM);
    query.addBindValue(maxBPM);
    query.addBindValue(limit);
    
    if (query.exec()) {
        while (query.next()) {
            results.append(queryToRecord(query));
        }
    }
    
    return results;
}

QList<AudioFeatureRecord> FeatureRepository::getFeaturesByEnergy(double minEnergy, double maxEnergy, int limit) {
    QList<AudioFeatureRecord> results;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return results;
    
    QSqlQuery query(db);
    query.prepare("SELECT * FROM audio_features WHERE energy BETWEEN ? AND ? ORDER BY energy LIMIT ?");
    query.addBindValue(minEnergy);
    query.addBindValue(maxEnergy);
    query.addBindValue(limit);
    
    if (query.exec()) {
        while (query.next()) {
            results.append(queryToRecord(query));
        }
    }
    
    return results;
}

QList<AudioFeatureRecord> FeatureRepository::getRecentFeatures(int limit) {
    QList<AudioFeatureRecord> results;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return results;
    
    QSqlQuery query(db);
    query.prepare("SELECT * FROM audio_features ORDER BY extracted_at DESC LIMIT ?");
    query.addBindValue(limit);
    
    if (query.exec()) {
        while (query.next()) {
            results.append(queryToRecord(query));
        }
    }
    
    return results;
}

QList<QPair<QString, double>> FeatureRepository::findMostSimilar(
    const QString &seedSongId,
    int limit,
    double minSimilarity
) {
    QList<QPair<QString, double>> results;
    
    AudioFeatureRecord seed = getFeatures(seedSongId);
    if (seed.songId.isEmpty()) return results;
    
    QVector<double> seedVec = seed.toVector();
    if (seedVec.isEmpty()) return results;
    
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return results;
    
    QSqlQuery query(db);
    query.prepare("SELECT * FROM audio_features WHERE song_id != ?");
    query.addBindValue(seedSongId);
    
    if (query.exec()) {
        QList<QPair<double, QString>> candidates;
        
        while (query.next()) {
            AudioFeatureRecord candidate = queryToRecord(query);
            QVector<double> candidateVec = candidate.toVector();
            
            double similarity = calculateCosineSimilarity(seedVec, candidateVec);
            
            if (similarity >= minSimilarity) {
                candidates.append(qMakePair(similarity, candidate.songId));
            }
        }
        
        std::sort(candidates.begin(), candidates.end(), 
                  [](const QPair<double, QString> &a, const QPair<double, QString> &b) {
                      return a.first > b.first;
                  });
        
        for (int i = 0; i < qMin(limit, candidates.size()); ++i) {
            results.append(qMakePair(candidates[i].second, candidates[i].first));
        }
    }
    
    return results;
}

bool FeatureRepository::updateFileHash(const QString &songId, const QString &newHash) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QSqlQuery query(db);
    query.prepare("UPDATE audio_features SET file_hash = ? WHERE song_id = ?");
    query.addBindValue(newHash);
    query.addBindValue(songId);
    
    return query.exec();
}

bool FeatureRepository::removeFeatures(const QString &songId) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QSqlQuery query(db);
    query.prepare("DELETE FROM audio_features WHERE song_id = ?");
    query.addBindValue(songId);
    
    return query.exec();
}

int FeatureRepository::getCachedCount() {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return 0;
    
    QSqlQuery query(db);
    query.exec("SELECT COUNT(*) FROM audio_features");
    
    if (query.next()) {
        return query.value(0).toInt();
    }
    
    return 0;
}

QStringList FeatureRepository::getAllCachedSongIds() {
    QStringList ids;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return ids;
    
    QSqlQuery query(db);
    query.exec("SELECT song_id FROM audio_features");
    
    while (query.next()) {
        ids.append(query.value(0).toString());
    }
    
    return ids;
}

bool FeatureRepository::cleanupExpiredCache(int olderThanDays) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QDateTime cutoff = QDateTime::currentDateTime().addDays(-olderThanDays);
    
    QSqlQuery query(db);
    query.prepare("DELETE FROM audio_features WHERE extracted_at < ?");
    query.addBindValue(cutoff.toString(Qt::ISODate));
    
    if (query.exec()) {
        qDebug() << "[FeatureRepository] Cleaned up" << query.numRowsAffected() << "expired cache entries";
        return true;
    }
    
    return false;
}

AudioFeatureRecord FeatureRepository::queryToRecord(QSqlQuery &query) const {
    AudioFeatureRecord record;
    record.songId = query.value("song_id").toString();
    record.filePath = query.value("file_path").toString();
    record.fileHash = query.value("file_hash").toString();
    record.extractedAt = QDateTime::fromString(query.value("extracted_at").toString(), Qt::ISODate);
    record.fileModifiedAt = QDateTime::fromString(query.value("file_modified_at").toString(), Qt::ISODate);
    record.durationSeconds = query.value("duration_seconds").toDouble();
    record.bpm = query.value("bpm").toDouble();
    record.rhythmRegularity = query.value("rhythm_regularity").toDouble();
    record.beatStrength = query.value("beat_strength").toDouble();
    record.keyConfidence = query.value("key_confidence").toDouble();
    record.musicalKey = query.value("musical_key").toInt();
    record.mode = query.value("mode").toDouble();
    record.energy = query.value("energy").toDouble();
    record.dynamicRange = query.value("dynamic_range").toDouble();
    record.spectralCentroid = query.value("spectral_centroid").toDouble();
    record.spectralBandwidth = query.value("spectral_bandwidth").toDouble();
    
    record.spectralBands.resize(8);
    for (int i = 0; i < 8; ++i) {
        record.spectralBands[i] = query.value(QString("spectral_band_%1").arg(i)).toDouble();
    }
    
    record.danceability = query.value("danceability").toDouble();
    record.acousticness = query.value("acousticness").toDouble();
    record.instrumentalness = query.value("instrumentalness").toDouble();
    record.valence = query.value("valence").toDouble();
    record.arousal = query.value("arousal").toDouble();
    
    record.mfccs.resize(13);
    for (int i = 0; i < 13; ++i) {
        record.mfccs[i] = query.value(QString("mfcc_%1").arg(i)).toDouble();
    }
    
    return record;
}

double FeatureRepository::calculateCosineSimilarity(const QVector<double> &a, const QVector<double> &b) const {
    if (a.size() != b.size() || a.isEmpty()) return 0.0;
    
    double dotProduct = 0.0;
    double normA = 0.0;
    double normB = 0.0;
    
    for (int i = 0; i < a.size(); ++i) {
        dotProduct += a[i] * b[i];
        normA += a[i] * a[i];
        normB += b[i] * b[i];
    }
    
    normA = std::sqrt(normA);
    normB = std::sqrt(normB);
    
    if (normA == 0.0 || normB == 0.0) return 0.0;
    
    return dotProduct / (normA * normB);
}
