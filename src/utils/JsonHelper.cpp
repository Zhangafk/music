#include "JsonHelper.h"
#include <QFile>
#include <QTextStream>
#include <QDebug>

JsonHelper::ParseResult JsonHelper::saveMusicLibrary(
    const QString &filePath, const QList<MusicItem> &songs)
{
    ParseResult result;

    try {
        QJsonObject root;
        root["version"] = QStringLiteral("1.0");

        QJsonArray songsArray;
        for (const auto &song : songs) {
            songsArray.append(musicItemToJson(song));
        }
        root["songs"] = songsArray;
        root["last_scanned"] = QDateTime::currentDateTime().toString(Qt::ISODate);

        QJsonDocument doc(root);

        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            result.success = false;
            result.errorMessage = QStringLiteral("无法打开文件写入: ") + filePath;
            return result;
        }

        QTextStream stream(&file);
        stream << doc.toJson(QJsonDocument::Indented);
        file.close();

        result.success = true;
    } catch (const std::exception &e) {
        result.success = false;
        result.errorMessage = QStringLiteral("JSON序列化错误: ") +
                              QString::fromStdString(e.what());
    } catch (...) {
        result.success = false;
        result.errorMessage = QStringLiteral("未知错误");
    }

    return result;
}

std::pair<QList<MusicItem>, JsonHelper::ParseResult> JsonHelper::loadMusicLibrary(
    const QString &filePath)
{
    QList<MusicItem> songs;
    ParseResult result;

    QFile file(filePath);
    if (!file.exists()) {
        result.success = true;
        return {songs, result};
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        result.success = false;
        result.errorMessage = QStringLiteral("无法打开文件读取: ") + filePath;
        return {songs, result};
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        result.success = false;
        result.errorMessage = QStringLiteral("JSON解析错误: ") +
                              parseError.errorString();
        return {songs, result};
    }

    if (doc.isObject()) {
        QJsonObject root = doc.object();

        if (root.contains("songs") && root["songs"].isArray()) {
            QJsonArray songsArray = root["songs"].toArray();
            for (const auto &value : songsArray) {
                if (value.isObject()) {
                    songs.append(jsonToMusicItem(value.toObject()));
                }
            }
        }
    }

    result.success = true;
    return {songs, result};
}

JsonHelper::ParseResult JsonHelper::saveUserPreferences(
    const QString &filePath, const UserPreferences &prefs)
{
    ParseResult result;

    try {
        QJsonObject root = userPreferencesToJson(prefs);
        QJsonDocument doc(root);

        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            result.success = false;
            result.errorMessage = QStringLiteral("无法打开文件写入: ") + filePath;
            return result;
        }

        QTextStream stream(&file);
        stream << doc.toJson(QJsonDocument::Indented);
        file.close();

        result.success = true;
    } catch (const std::exception &e) {
        result.success = false;
        result.errorMessage = QStringLiteral("JSON序列化错误: ") +
                              QString::fromStdString(e.what());
    } catch (...) {
        result.success = false;
        result.errorMessage = QStringLiteral("未知错误");
    }

    return result;
}

std::pair<UserPreferences, JsonHelper::ParseResult> JsonHelper::loadUserPreferences(
    const QString &filePath)
{
    UserPreferences prefs;
    ParseResult result;

    QFile file(filePath);
    if (!file.exists()) {
        result.success = true;
        return {prefs, result};
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        result.success = false;
        result.errorMessage = QStringLiteral("无法打开文件读取: ") + filePath;
        return {prefs, result};
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        result.success = false;
        result.errorMessage = QStringLiteral("JSON解析错误: ") +
                              parseError.errorString();
        return {prefs, result};
    }

    if (doc.isObject()) {
        prefs = jsonToUserPreferences(doc.object());
    }

    result.success = true;
    return {prefs, result};
}

QJsonObject JsonHelper::musicItemToJson(const MusicItem &item)
{
    QJsonObject obj;
    obj["id"] = item.id();
    obj["file_path"] = item.filePath();
    obj["title"] = item.title();
    obj["artist"] = item.artist();
    obj["duration_seconds"] = item.durationSeconds();
    obj["genre"] = item.genre();
    obj["genre_source"] = item.genreSourceString();
    return obj;
}

MusicItem JsonHelper::jsonToMusicItem(const QJsonObject &obj)
{
    MusicItem item;

    if (obj.contains("id") && obj["id"].isString())
        item.setId(obj["id"].toString());

    if (obj.contains("file_path") && obj["file_path"].isString())
        item.setFilePath(obj["file_path"].toString());

    if (obj.contains("title") && obj["title"].isString())
        item.setTitle(obj["title"].toString());

    if (obj.contains("artist") && obj["artist"].isString())
        item.setArtist(obj["artist"].toString());

    if (obj.contains("duration_seconds") && obj["duration_bytes"].isDouble())
        item.setDurationSeconds(static_cast<int>(obj["duration_seconds"].toDouble()));

    if (obj.contains("genre") && obj["genre"].isString())
        item.setGenre(obj["genre"].toString());

    if (obj.contains("genre_source") && obj["genre_source"].isString()) {
        QString source = obj["genre_source"].toString();
        if (source == QLatin1String("tag"))
            item.setGenreSource(MusicItem::GenreSource::Tag);
        else if (source == QLatin1String("manual"))
            item.setGenreSource(MusicItem::GenreSource::Manual);
        else
            item.setGenreSource(MusicItem::GenreSource::Unknown);
    }

    return item;
}

QJsonObject JsonHelper::userPreferencesToJson(const UserPreferences &prefs)
{
    QJsonObject root;
    root["version"] = QStringLiteral("1.0");

    QJsonObject weightsObj;
    auto genreWeights = prefs.genreWeights();
    for (auto it = genreWeights.constBegin(); it != genreWeights.constEnd(); ++it) {
        weightsObj[it.key()] = it.value();
    }
    root["genre_weights"] = weightsObj;
    root["total_ratings"] = prefs.totalRatings();

    if (prefs.lastUpdated().isValid()) {
        root["last_updated"] = prefs.lastUpdated().toString(Qt::ISODate);
    } else {
        root["last_updated"] = QJsonValue::Null;
    }

    return root;
}

UserPreferences JsonHelper::jsonToUserPreferences(const QJsonObject &obj)
{
    UserPreferences prefs;

    if (obj.contains("genre_weights") && obj["genre_weights"].isObject()) {
        QMap<QString, double> weights;
        QJsonObject weightsObj = obj["genre_weight"].toObject();
        for (auto it = weightsObj.constBegin(); it != weightsObj.constEnd(); ++it) {
            weights[it.key()] = it.value().toDouble();
        }
        prefs.setGenreWeights(weights);
    }

    if (obj.contains("total_ratings") && obj["total_ratings"].isDouble())
        prefs.setTotalRatings(static_cast<int>(obj["total_ratings"].toDouble()));

    if (obj.contains("last_updated") && !obj["last_updated"].isNull()) {
        QString dateStr = obj["last_updated"].toString();
        prefs.setLastUpdated(QDateTime::fromString(dateStr, Qt::ISODate));
    }

    return prefs;
}
