#include "UserPreferences.h"

UserPreferences::UserPreferences()
{
    resetToDefaults();
}

QMap<QString, double> UserPreferences::genreWeights() const
{
    return m_genreWeights;
}

void UserPreferences::setGenreWeights(const QMap<QString, double> &weights)
{
    m_genreWeights = weights;
}

double UserPreferences::genreWeight(const QString &genre) const
{
    return m_genreWeights.value(genre, 0.0);
}

void UserPreferences::setGenreWeight(const QString &genre, double weight)
{
    m_genreWeights[genre] = qMax(0.0, qMin(1.0, weight));
}

int UserPreferences::totalRatings() const
{
    return m_totalRatings;
}

void UserPreferences::setTotalRatings(int count)
{
    m_totalRatings = qMax(0, count);
}

void UserPreferences::incrementTotalRatings()
{
    ++m_totalRatings;
    touchLastUpdated();
}

QDateTime UserPreferences::lastUpdated() const
{
    return m_lastUpdated;
}

void UserPreferences::setLastUpdated(const QDateTime &dateTime)
{
    m_lastUpdated = dateTime;
}

void UserPreferences::touchLastUpdated()
{
    m_lastUpdated = QDateTime::currentDateTime();
}

void UserPreferences::resetToDefaults()
{
    m_genreWeights = defaultGenreWeights();
    m_totalRatings = 0;
    m_lastUpdated = QDateTime();
}

QStringList UserPreferences::predefinedGenres()
{
    return {
        QStringLiteral("古典"),
        QStringLiteral("流行"),
        QStringLiteral("摇滚"),
        QStringLiteral("电子"),
        QStringLiteral("爵士"),
        QStringLiteral("民谣"),
        QStringLiteral("说唱"),
        QStringLiteral("R&B"),
        QStringLiteral("轻音乐")
    };
}

QMap<QString, double> UserPreferences::defaultGenreWeights()
{
    QMap<QString, double> weights;
    for (const auto &genre : predefinedGenres()) {
        weights[genre] = 0.0;
    }
    return weights;
}
