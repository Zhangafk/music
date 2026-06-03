#include "Recommender.h"
#include <algorithm>
#include <QDebug>

Recommender::Recommender(QObject *parent)
    : QObject(parent)
{
}

QList<RecommendationResult> Recommender::generateRecommendations(
    const QList<MusicItem> &musicLibrary,
    const UserPreferences &preferences,
    int maxResults)
{
    QList<RecommendationResult> results;

    if (musicLibrary.isEmpty()) {
        emit noRecommendationsAvailable();
        return results;
    }

    int totalRatings = preferences.totalRatings();

    if (totalRatings <= 0) {
        qDebug() << "Recommender: 用户尚未标记任何歌曲风格，返回随机推荐";
        int count = qMin(maxResults, musicLibrary.size());
        QList<MusicItem> shuffled = musicLibrary;
        std::random_shuffle(shuffled.begin(), shuffled.end());

        for (int i = 0; i < count; ++i) {
            RecommendationResult result;
            result.song = shuffled[i];
            result.score = 0.5;
            result.reason = QStringLiteral("随机推荐（您尚未建立风格偏好）");
            results.append(result);
        }

        emit recommendationsReady(results);
        return results;
    }

    for (const auto &song : musicLibrary) {
        if (song.genre().isEmpty()) {
            continue;
        }

        double score = calculateScore(song, preferences);

        if (score >= m_minScoreThreshold) {
            RecommendationResult result;
            result.song = song;
            result.score = score;
            result.reason = generateReason(song, preferences, score);
            results.append(result);
        }
    }

    std::sort(results.begin(), results.end(),
              [](const RecommendationResult &a, const RecommendationResult &b) {
                  return a.score > b.score;
              });

    if (results.size() > maxResults) {
        results = results.mid(0, maxResults);
    }

    if (results.isEmpty()) {
        emit noRecommendationsAvailable();
    } else {
        emit recommendationsReady(results);
    }

    qDebug() << "Recommender: 生成了" << results.size() << "条推荐";
    return results;
}

void Recommender::setMinScoreThreshold(double threshold)
{
    m_minScoreThreshold = qBound(0.0, threshold, 1.0);
}

double Recommender::minScoreThreshold() const
{
    return m_minScoreThreshold;
}

double Recommender::calculateScore(const MusicItem &song,
                                    const UserPreferences &preferences)
{
    if (song.genre().isEmpty()) {
        return 0.0;
    }

    double baseScore = preferences.genreWeight(song.genre());

    double bonus = 0.0;

    if (song.genreSource() == MusicItem::GenreSource::Manual) {
        bonus += 0.1;
    }

    double finalScore = qBound(0.0, baseScore + bonus, 1.0);
    return finalScore;
}

QString Recommender::generateReason(const MusicItem &song,
                                     const UserPreferences &preferences,
                                     double score)
{
    QString reason;

    if (song.genre().isEmpty()) {
        return QStringLiteral("未分类歌曲");
    }

    double weight = preferences.genreWeight(song.genre());
    int percentage = static_cast<int>(weight * 100);

    reason = QStringLiteral("基于您的「%1」风格偏好 (权重%2%)")
                 .arg(song.genre())
                 .arg(percentage);

    if (score > 0.5) {
        reason += QStringLiteral("，强烈推荐");
    } else if (score > 0.25) {
        reason += QStringLiteral("，可能适合您");
    } else {
        reason += QStringLiteral("，尝试性推荐");
    }

    return reason;
}
