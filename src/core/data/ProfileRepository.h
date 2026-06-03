#ifndef PROFILEREPOSITORY_H
#define PROFILEREPOSITORY_H

#include <QObject>
#include <QString>
#include <QList>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonDocument>
#include <QSqlQuery>

enum class RecommendationStrategy {
    Focus = 0,
    Energy = 1,
    Relax = 2,
    Discovery = 3,
    Nostalgia = 4,
    Sleep = 5,
    Workout = 6,
    Custom = 7
};

struct TriggerRule {
    int type;
    QTime startTime;
    QTime endTime;
    QList<int> activeDays;
};

struct UserProfileRecord {
    QString profileId;
    QString name;
    QString icon;
    QString colorHex;
    RecommendationStrategy strategyType;
    bool isSystemPreset;
    bool isActive;
    QJsonObject paramsJson;
    QJsonObject triggerRulesJson;
    QDateTime createdAt;
    QDateTime updatedAt;
};

class ProfileRepository : public QObject {
    Q_OBJECT
public:
    explicit ProfileRepository(QObject *parent = nullptr);
    
    bool createProfile(const UserProfileRecord &profile);
    UserProfileRecord* getProfile(const QString &profileId);
    QList<UserProfileRecord*> getAllProfiles();
    UserProfileRecord* getActiveProfile();
    
    bool updateProfile(const UserProfileRecord &profile);
    bool deleteProfile(const QString &profileId);
    
    bool setActiveProfile(const QString &profileId);
    bool deactivateAllProfiles();
    
    QList<UserProfileRecord*> getSystemPresets();
    QList<UserProfileRecord*> getUserCreatedProfiles();
    
    bool updateParams(const QString &profileId, const QJsonObject &params);
    bool updateTriggerRules(const QString &profileId, const QJsonObject &rules);
    
    QJsonObject getParams(const QString &profileId);
    QJsonObject getTriggerRules(const QString &profileId);
    
    int getProfileCount();
    bool profileExists(const QString &profileId);

signals:
    void profileCreated(const QString &profileId);
    void profileUpdated(const QString &profileId);
    void profileDeleted(const QString &profileId);
    void activeProfileChanged(const QString &profileId);
    void errorOccurred(const QString &error);

private:
    UserProfileRecord* queryToProfile(QSqlQuery &query) const;
    QJsonObject stringToJson(const QString &jsonStr) const;
};

#endif // PROFILEREPOSITORY_H
