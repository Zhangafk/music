#ifndef FEATUREREPOSITORY_H
#define FEATUREREPOSITORY_H

#include <QObject>
#include <QString>
#include <QList>
#include <QDateTime>
#include <QVector>
#include <QSqlQuery>

struct AudioFeatureRecord {
    QString songId;
    QString filePath;
    QString fileHash;
    QDateTime extractedAt;
    QDateTime fileModifiedAt;
    double durationSeconds;
    double bpm;
    double rhythmRegularity;
    double beatStrength;
    double keyConfidence;
    int musicalKey;
    double mode;
    double energy;
    double dynamicRange;
    double spectralCentroid;
    double spectralBandwidth;
    QVector<double> spectralBands;
    double danceability;
    double acousticness;
    double instrumentalness;
    double valence;
    double arousal;
    QVector<double> mfccs;
    
    QVector<double> toVector() const;
    static AudioFeatureRecord fromVector(const QString &songId, const QVector<double> &vec);
};

class FeatureRepository : public QObject {
    Q_OBJECT
public:
    explicit FeatureRepository(QObject *parent = nullptr);
    
    bool saveFeatures(const AudioFeatureRecord &features);
    bool saveFeaturesBatch(const QList<AudioFeatureRecord> &featuresList);
    
    AudioFeatureRecord getFeatures(const QString &songId);
    bool isCached(const QString &songId);
    
    QList<AudioFeatureRecord> getFeaturesByBPM(double minBPM, double maxBPM, int limit = 50);
    QList<AudioFeatureRecord> getFeaturesByEnergy(double minEnergy, double maxEnergy, int limit = 50);
    QList<AudioFeatureRecord> getRecentFeatures(int limit = 100);
    
    QList<QPair<QString, double>> findMostSimilar(
        const QString &seedSongId,
        int limit = 20,
        double minSimilarity = 0.6
    );
    
    bool updateFileHash(const QString &songId, const QString &newHash);
    bool removeFeatures(const QString &songId);
    
    int getCachedCount();
    QStringList getAllCachedSongIds();
    
    bool cleanupExpiredCache(int olderThanDays = 30);

signals:
    void featuresSaved(const QString &songId);
    void errorOccurred(const QString &error);

private:
    AudioFeatureRecord queryToRecord(QSqlQuery &query) const;
    double calculateCosineSimilarity(const QVector<double> &a, const QVector<double> &b) const;
};

#endif // FEATUREREPOSITORY_H
