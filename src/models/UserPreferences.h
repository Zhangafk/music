#ifndef USERPREFERENCES_H
#define USERPREFERENCES_H

#include <QString>
#include <QMap>
#include <QDateTime>
#include <QStringList>
#include <QVector>
#include "types.h"

class UserPreferences {
public:
    UserPreferences();
    
    // Genre weights
    QMap<QString, double> genreWeights() const;
    void setGenreWeights(const QMap<QString, double> &weights);
    
    double genreWeight(const QString &genre) const;
    void setGenreWeight(const QString &genre, double weight);
    
    // Implicit genre weights from behavior analysis
    QMap<QString, float> implicitGenreWeights;
    
    // Analysis results
    double averageCompletionRate = 0.0;
    QVector<TimeSlotPreference> preferredTimeSlots;
    ActivityLevel activityLevel = ActivityLevel::Light;
    float genreDiversityScore = 0.0f;
    
    // Legacy fields
    int totalRatings() const;
    void setTotalRatings(int count);
    void incrementTotalRatings();
    
    QDateTime lastUpdated() const;
    void setLastUpdated(const QDateTime &dateTime);
    void touchLastUpdated();
    
    void resetToDefaults();
    
    static QStringList predefinedGenres();
    static QMap<QString, double> defaultGenreWeights();

private:
    QMap<QString, double> m_genreWeights;
    int m_totalRatings = 0;
    QDateTime m_lastUpdated;
};

#endif // USERPREFERENCES_H
