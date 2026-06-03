#ifndef PROFILEMANAGER_H
#define PROFILEMANAGER_H

#include <QObject>
#include <QList>
#include <QString>
#include <QDateTime>
#include <QColor>

enum class RecommendationStrategy {
    Focus = 0,
    Energy = 1,
    Relax = 2,
    Discovery = 3,
    Nostalgia = 4,
    Sleep = 5,
    Workout = 6,
    Custom = 99
};

struct UserProfile {
    QString profileId;
    QString name;
    QString icon;
    QString description;
    QColor themeColor;
    bool isSystemPreset = false;
    RecommendationStrategy strategy = RecommendationStrategy::Focus;
    QDateTime createdAt;
    QDateTime updatedAt;
    QDateTime lastActiveAt;
};

struct TriggerRule {
    enum class Type { TimeOfDay, DayOfWeek, ManualOnly } type;
    QVariant condition;
    float confidence = 1.0f;
    bool isEnabled = true;
};

class ProfileManager : public QObject {
    Q_OBJECT
public:
    explicit ProfileManager(QObject *parent = nullptr);
    
    UserProfile* createProfile(const QString &name, const QString &icon = "🎵");
    bool deleteProfile(const QString &profileId);
    UserProfile* getProfile(const QString &profileId) const;
    QList<UserProfile*> getAllProfiles() const;
    UserProfile* getActiveProfile(const QDateTime &now) const;
    bool setActiveProfile(const QString &profileId);
    
    QList<TriggerRule> getTriggers(const QString &profileId) const;
    bool addTrigger(const QString &profileId, const TriggerRule &rule);
    bool removeTrigger(const QString &profileId, int triggerIndex);

signals:
    void profileCreated(UserProfile *profile);
    void profileDeleted(const QString &profileId);
    void activeProfileChanged(UserProfile *profile);
};

#endif // PROFILEMANAGER_H
