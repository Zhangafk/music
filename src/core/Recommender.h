#ifndef RECOMMENDER_H
#define RECOMMENDER_H

#include <QObject>
#include <QList>
#include "../models/MusicItem.h"
#include "../models/UserPreferences.h"

struct RecommendationResult {
    MusicItem song;
    double score;
    QString reason;
};

class Recommender : public QObject
{
    Q_OBJECT

public:
    explicit Recommender(QObject *parent = nullptr);

    QList<RecommendationResult> generateRecommendations(
        const QList<MusicItem> &musicLibrary,
        const UserPreferences &preferences,
        int maxResults = 20);

    void setMinScoreThreshold(double threshold);
    double minScoreThreshold() const;

signals:
    void recommendationsReady(const QList<RecommendationResult> &results);
    void noRecommendationsAvailable();

private:
    double calculateScore(const MusicItem &song,
                          const UserPreferences &preferences);
    QString generateReason(const MusicItem &song,
                           const UserPreferences &preferences,
                           double score);

    double m_minScoreThreshold = 0.05;
};

#endif // RECOMMENDER_H
