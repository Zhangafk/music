#ifndef JSONHELPER_H
#define JSONHELPER_H

#include <QString>
#include <QList>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include "../models/MusicItem.h"
#include "../models/UserPreferences.h"

class JsonHelper
{
public:
    struct ParseResult {
        bool success = false;
        QString errorMessage;
    };

    static ParseResult saveMusicLibrary(const QString &filePath,
                                        const QList<MusicItem> &songs);
    static std::pair<QList<MusicItem>, ParseResult> loadMusicLibrary(
        const QString &filePath);

    static ParseResult saveUserPreferences(const QString &filePath,
                                           const UserPreferences &prefs);
    static std::pair<UserPreferences, ParseResult> loadUserPreferences(
        const QString &filePath);

private:
    static QJsonObject musicItemToJson(const MusicItem &item);
    static MusicItem jsonToMusicItem(const QJsonObject &obj);
    static QJsonObject userPreferencesToJson(const UserPreferences &prefs);
    static UserPreferences jsonToUserPreferences(const QJsonObject &obj);
};

#endif // JSONHELPER_H
