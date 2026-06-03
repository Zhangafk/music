#include "ProfileRepository.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QUuid>
#include <QDebug>

ProfileRepository::ProfileRepository(QObject *parent)
    : QObject(parent) {
}

bool ProfileRepository::createProfile(const UserProfileRecord &profile) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) {
        emit errorOccurred("Database not connected");
        return false;
    }
    
    QString profileId = profile.profileId.isEmpty() 
        ? QUuid::createUuid().toString(QUuid::WithoutBraces)
        : profile.profileId;
    
    QSqlQuery query(db);
    query.prepare(R"(
        INSERT INTO user_profiles 
        (profile_id, name, icon, color_hex, strategy_type, is_system_preset, 
         is_active, params_json, trigger_rules_json, created_at, updated_at)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP)
    )");
    
    query.addBindValue(profileId);
    query.addBindValue(profile.name);
    query.addBindValue(profile.icon.isEmpty() ? "🎵" : profile.icon);
    query.addBindValue(profile.colorHex.isEmpty() ? "#4A90E9" : profile.colorHex);
    query.addBindValue(static_cast<int>(profile.strategyType));
    query.addBindValue(profile.isSystemPreset ? 1 : 0);
    query.addBindValue(profile.isActive ? 1 : 0);
    query.addBindValue(QJsonDocument(profile.paramsJson).toJson());
    query.addBindValue(QJsonDocument(profile.triggerRulesJson).toJson());
    
    if (!query.exec()) {
        emit errorOccurred("Create profile failed: " + query.lastError().text());
        return false;
    }
    
    emit profileCreated(profileId);
    return true;
}

UserProfileRecord* ProfileRepository::getProfile(const QString &profileId) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return nullptr;
    
    QSqlQuery query(db);
    query.prepare("SELECT * FROM user_profiles WHERE profile_id = ?");
    query.addBindValue(profileId);
    
    if (query.exec() && query.next()) {
        return queryToProfile(query);
    }
    
    return nullptr;
}

QList<UserProfileRecord*> ProfileRepository::getAllProfiles() {
    QList<UserProfileRecord*> results;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return results;
    
    QSqlQuery query(db);
    query.exec("SELECT * FROM user_profiles ORDER BY created_at");
    
    while (query.next()) {
        results.append(queryToProfile(query));
    }
    
    return results;
}

UserProfileRecord* ProfileRepository::getActiveProfile() {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return nullptr;
    
    QSqlQuery query(db);
    query.exec("SELECT * FROM user_profiles WHERE is_active = 1 LIMIT 1");
    
    if (query.next()) {
        return queryToProfile(query);
    }
    
    return nullptr;
}

bool ProfileRepository::updateProfile(const UserProfileRecord &profile) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QSqlQuery query(db);
    query.prepare(R"(
        UPDATE user_profiles SET
            name = ?, icon = ?, color_hex = ?, strategy_type = ?,
            is_system_preset = ?, is_active = ?,
            params_json = ?, trigger_rules_json = ?,
            updated_at = CURRENT_TIMESTAMP
        WHERE profile_id = ?
    )");
    
    query.addBindValue(profile.name);
    query.addBindValue(profile.icon);
    query.addBindValue(profile.colorHex);
    query.addBindValue(static_cast<int>(profile.strategyType));
    query.addBindValue(profile.isSystemPreset ? 1 : 0);
    query.addBindValue(profile.isActive ? 1 : 0);
    query.addBindValue(QJsonDocument(profile.paramsJson).toJson());
    query.addBindValue(QJsonDocument(profile.triggerRulesJson).toJson());
    query.addBindValue(profile.profileId);
    
    if (!query.exec()) {
        emit errorOccurred("Update profile failed: " + query.lastError().text());
        return false;
    }
    
    emit profileUpdated(profile.profileId);
    return true;
}

bool ProfileRepository::deleteProfile(const QString &profileId) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QSqlQuery query(db);
    query.prepare("DELETE FROM user_profiles WHERE profile_id = ?");
    query.addBindValue(profileId);
    
    if (!query.exec()) {
        emit errorOccurred("Delete profile failed: " + query.lastError().text());
        return false;
    }
    
    emit profileDeleted(profileId);
    return true;
}

bool ProfileRepository::setActiveProfile(const QString &profileId) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    if (!db.transaction()) return false;
    
    try {
        QSqlQuery deactivateAll(db);
        deactivateAll.prepare("UPDATE user_profiles SET is_active = 0");
        if (!deactivateAll.exec()) throw false;
        
        QSqlQuery activate(db);
        activate.prepare("UPDATE user_profiles SET is_active = 1 WHERE profile_id = ?");
        activate.addBindValue(profileId);
        if (!activate.exec()) throw false;
        
        if (!db.commit()) throw false;
        
        emit activeProfileChanged(profileId);
        return true;
    } catch (...) {
        db.rollback();
        return false;
    }
}

bool ProfileRepository::deactivateAllProfiles() {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QSqlQuery query(db);
    query.prepare("UPDATE user_profiles SET is_active = 0");
    
    return query.exec();
}

QList<UserProfileRecord*> ProfileRepository::getSystemPresets() {
    QList<UserProfileRecord*> results;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return results;
    
    QSqlQuery query(db);
    query.exec("SELECT * FROM user_profiles WHERE is_system_preset = 1 ORDER BY name");
    
    while (query.next()) {
        results.append(queryToProfile(query));
    }
    
    return results;
}

QList<UserProfileRecord*> ProfileRepository::getUserCreatedProfiles() {
    QList<UserProfileRecord*> results;
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return results;
    
    QSqlQuery query(db);
    query.exec("SELECT * FROM user_profiles WHERE is_system_preset = 0 ORDER BY updated_at DESC");
    
    while (query.next()) {
        results.append(queryToProfile(query));
    }
    
    return results;
}

bool ProfileRepository::updateParams(const QString &profileId, const QJsonObject &params) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QSqlQuery query(db);
    query.prepare("UPDATE user_profiles SET params_json = ?, updated_at = CURRENT_TIMESTAMP WHERE profile_id = ?");
    query.addBindValue(QJsonDocument(params).toJson());
    query.addBindValue(profileId);
    
    if (query.exec()) {
        emit profileUpdated(profileId);
        return true;
    }
    
    return false;
}

bool ProfileRepository::updateTriggerRules(const QString &profileId, const QJsonObject &rules) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QSqlQuery query(db);
    query.prepare("UPDATE user_profiles SET trigger_rules_json = ?, updated_at = CURRENT_TIMESTAMP WHERE profile_id = ?");
    query.addBindValue(QJsonDocument(rules).toJson());
    query.addBindValue(profileId);
    
    if (query.exec()) {
        emit profileUpdated(profileId);
        return true;
    }
    
    return false;
}

QJsonObject ProfileRepository::getParams(const QString &profileId) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return {};
    
    QSqlQuery query(db);
    query.prepare("SELECT params_json FROM user_profiles WHERE profile_id = ?");
    query.addBindValue(profileId);
    
    if (query.exec() && query.next()) {
        return stringToJson(query.value(0).toString());
    }
    
    return {};
}

QJsonObject ProfileRepository::getTriggerRules(const QString &profileId) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return {};
    
    QSqlQuery query(db);
    query.prepare("SELECT trigger_rules_json FROM user_profiles WHERE profile_id = ?");
    query.addBindValue(profileId);
    
    if (query.exec() && query.next()) {
        return stringToJson(query.value(0).toString());
    }
    
    return {};
}

int ProfileRepository::getProfileCount() {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return 0;
    
    QSqlQuery query(db);
    query.exec("SELECT COUNT(*) FROM user_profiles");
    
    if (query.next()) {
        return query.value(0).toInt();
    }
    
    return 0;
}

bool ProfileRepository::profileExists(const QString &profileId) {
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    if (!db.isOpen()) return false;
    
    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM user_profiles WHERE profile_id = ?");
    query.addBindValue(profileId);
    
    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }
    
    return false;
}

UserProfileRecord* ProfileRepository::queryToProfile(QSqlQuery &query) const {
    UserProfileRecord* profile = new UserProfileRecord();
    
    profile->profileId = query.value("profile_id").toString();
    profile->name = query.value("name").toString();
    profile->icon = query.value("icon").toString();
    profile->colorHex = query.value("color_hex").toString();
    profile->strategyType = static_cast<RecommendationStrategy>(query.value("strategy_type").toInt());
    profile->isSystemPreset = query.value("is_system_preset").toInt() == 1;
    profile->isActive = query.value("is_active").toInt() == 1;
    profile->paramsJson = stringToJson(query.value("params_json").toString());
    profile->triggerRulesJson = stringToJson(query.value("trigger_rules_json").toString());
    profile->createdAt = QDateTime::fromString(query.value("created_at").toString(), Qt::ISODate);
    profile->updatedAt = QDateTime::fromString(query.value("updated_at").toString(), Qt::ISODate);
    
    return profile;
}

QJsonObject ProfileRepository::stringToJson(const QString &jsonStr) const {
    if (jsonStr.isEmpty()) return {};
    
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8(), &error);
    
    if (error.error == QJsonParseError::NoError && doc.isObject()) {
        return doc.object();
    }
    
    return {};
}
