#include "UserProfile.h"

UserProfile::UserProfile(QObject *parent)
    : QObject(parent) {
    m_data.profileId = "";
    m_data.name = "New Profile";
    m_data.icon = "🎵";
    m_data.isSystemPreset = false;
    m_data.strategyType = 0;
    m_data.totalPlayCount = 0;
    m_data.skipRate = 0.0f;
}

UserProfile::UserProfile(const UserProfileData &data, QObject *parent)
    : QObject(parent), m_data(data) {
}

QString UserProfile::profileId() const { return m_data.profileId; }
void UserProfile::setProfileId(const QString &id) { 
    if (m_data.profileId != id) { m_data.profileId = id; emit profileIdChanged(); } 
}
QString UserProfile::name() const { return m_data.name; }
void UserProfile::setName(const QString &name) { 
    if (m_data.name != name) { m_data.name = name; emit nameChanged(); emit profileModified(); } 
}
QString UserProfile::icon() const { return m_data.icon; }
void UserProfile::setIcon(const QString &icon) { 
    if (m_data.icon != icon) { m_data.icon = icon; emit iconChanged(); } 
}
QString UserProfile::description() const { return m_data.description; }
void UserProfile::setDescription(const QString &desc) { 
    if (m_data.description != desc) { m_data.description = desc; emit descriptionChanged(); } 
}
bool UserProfile::isSystemPreset() const { return m_data.isSystemPreset; }
void UserProfile::setIsSystemPreset(bool preset) { 
    if (m_data.isSystemPreset != preset) { m_data.isSystemPreset = preset; emit isSystemPresetChanged(); } 
}
int UserProfile::strategyType() const { return m_data.strategyType; }
void UserProfile::setStrategyType(int type) { 
    if (m_data.strategyType != type) { m_data.strategyType = type; emit strategyTypeChanged(); } 
}
int UserProfile::totalPlayCount() const { return m_data.totalPlayCount; }
float UserProfile::skipRate() const { return m_data.skipRate; }

UserProfileData UserProfile::toData() const { return m_data; }
void UserProfile::fromData(const UserProfileData &data) {
    bool changed = false;
    if (m_data.profileId != data.profileId) { m_data.profileId = data.profileId; changed = true; }
    if (m_data.name != data.name) { m_data.name = data.name; changed = true; }
    if (m_data.icon != data.icon) { m_data.icon = data.icon; changed = true; }
    if (m_data.isSystemPreset != data.isSystemPreset) { m_data.isSystemPreset = data.isSystemPreset; changed = true; }
    if (m_data.strategyType != data.strategyType) { m_data.strategyType = data.strategyType; changed = true; }
    if (changed) emit profileModified();
}
