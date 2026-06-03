#ifndef USERPROFILE_MODEL_H
#define USERPROFILE_MODEL_H

#include <QObject>
#include <QString>
#include <QDateTime>
#include <QColor>

struct UserProfileData {
    QString profileId;
    QString name;
    QString icon;
    QString description;
    QColor themeColor;
    bool isSystemPreset = false;
    
    int totalPlayCount = 0;
    qint64 totalListenTime = 0;
    float avgSessionDuration = 0.0f;
    QStringList topGenres;
    float skipRate = 0.0f;
    float completionRate = 0.0f;
    QDateTime lastActiveAt;
    int daysSinceLastUse = 0;
    
    int strategyType = 0;
    QDateTime createdAt;
    QDateTime updatedAt;
};

class UserProfile : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString profileId READ profileId WRITE setProfileId NOTIFY profileIdChanged)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString icon READ icon WRITE setIcon NOTIFY iconChanged)
    Q_PROPERTY(QString description READ description WRITE setDescription NOTIFY descriptionChanged)
    Q_PROPERTY(bool isSystemPreset READ isSystemPreset WRITE setIsSystemPreset NOTIFY isSystemPresetChanged)
    Q_PROPERTY(int strategyType READ strategyType WRITE setStrategyType NOTIFY strategyTypeChanged)
    Q_PROPERTY(int totalPlayCount READ totalPlayCount NOTIFY statsUpdated)
    Q_PROPERTY(float skipRate READ skipRate NOTIFY statsUpdated)
    
public:
    explicit UserProfile(QObject *parent = nullptr);
    UserProfile(const UserProfileData &data, QObject *parent = nullptr);
    
    QString profileId() const;
    void setProfileId(const QString &id);
    QString name() const;
    void setName(const QString &name);
    QString icon() const;
    void setIcon(const QString &icon);
    QString description() const;
    void setDescription(const QString &desc);
    bool isSystemPreset() const;
    void setIsSystemPreset(bool preset);
    int strategyType() const;
    void setStrategyType(int type);
    int totalPlayCount() const;
    float skipRate() const;
    
    UserProfileData toData() const;
    void fromData(const UserProfileData &data);

signals:
    void profileIdChanged();
    void nameChanged();
    void iconChanged();
    void descriptionChanged();
    void isSystemPresetChanged();
    void strategyTypeChanged();
    void statsUpdated();
    void profileModified();

private:
    UserProfileData m_data;
};

#endif // USERPROFILE_MODEL_H
