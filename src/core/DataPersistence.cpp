#include "DataPersistence.h"
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStandardPaths>
#include <QDateTime>

DataPersistence::DataPersistence(QObject *parent)
    : QObject(parent) {
}

DataPersistence::~DataPersistence() {
}

bool DataPersistence::initialize() {
    // 使用 D:\AI\music-cache 替代 C 盘 AppData
    m_dataDir = "D:/AI/music-cache/data";

    QDir dir(m_dataDir);
    if (!dir.exists()) {
        if (!dir.mkpath(".")) {
            emit dataLoadFailed("无法创建数据目录: " + m_dataDir);
            return false;
        }
    }

    // 迁移旧数据（如果存在）
    QString oldDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/MelodyMind";
    if (QDir(oldDir).exists() && !QDir(m_dataDir).exists()) {
        qDebug() << "[DataPersistence] 迁移旧数据从" << oldDir << "到" << m_dataDir;
        QDir().mkpath(m_dataDir);
        for (const QString &file : QDir(oldDir).entryList(QDir::Files)) {
            QFile::copy(oldDir + "/" + file, m_dataDir + "/" + file);
        }
    }

    qDebug() << "[DataPersistence] 数据目录:" << m_dataDir;
    return true;
}

QString DataPersistence::getDataDirectory() const {
    return m_dataDir;
}

bool DataPersistence::backupFile(const QString &filePath) {
    QFile file(filePath);
    if (file.exists()) {
        return file.copy(filePath + ".bak");
    }
    return true;
}

QString DataPersistence::readJsonFile(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return "{}";
    }
    
    QString content = file.readAll();
    file.close();
    return content;
}

bool DataPersistence::writeJsonFile(const QString &filePath, const QJsonDocument &doc) {
    backupFile(filePath);
    
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit dataLoadFailed("无法写入文件: " + filePath);
        return false;
    }
    
    file.write(doc.toJson());
    file.close();
    
    emit dataSaved(filePath.contains("history") ? "history" : "favorites");
    return true;
}

QVariantMap DataPersistence::jsonToVariantMap(const QJsonObject &obj) {
    QVariantMap map;
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        map[it.key()] = it.value().toVariant();
    }
    return map;
}

QJsonObject DataPersistence::variantMapToJson(const QVariantMap &map) {
    QJsonObject obj;
    for (auto it = map.begin(); it != map.end(); ++it) {
        obj[it.key()] = QJsonValue::fromVariant(it.value());
    }
    return obj;
}

QVariantList DataPersistence::loadHistory() {
    QString content = readJsonFile(m_dataDir + "/history.json");
    QJsonDocument doc = QJsonDocument::fromJson(content.toUtf8());
    
    if (!doc.isObject() || !doc.object().contains("records")) {
        return QVariantList();
    }
    
    QJsonArray records = doc.object()["records"].toArray();
    QVariantList result;
    
    for (const QJsonValue &val : records) {
        result.append(jsonToVariantMap(val.toObject()));
    }
    
    qDebug() << "[DataPersistence] 加载了" << result.size() << "条历史记录";
    return result;
}

bool DataPersistence::saveHistory(const QVariantList &historyList) {
    QJsonObject root;
    root["version"] = "1.0";
    root["lastUpdated"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    
    QJsonArray records;
    for (const QVariant &item : historyList) {
        records.append(variantMapToJson(item.toMap()));
    }
    root["records"] = records;
    
    return writeJsonFile(m_dataDir + "/history.json", QJsonDocument(root));
}

bool DataPersistence::appendHistoryItem(const QVariantMap &item) {
    QVariantList currentHistory = loadHistory();
    
    bool found = false;
    for (int i = 0; i < currentHistory.size(); ++i) {
        if (currentHistory[i].toMap()["title"].toString() == item["title"].toString() &&
            currentHistory[i].toMap()["artist"].toString() == item["artist"].toString()) {
            
            QVariantMap existing = currentHistory[i].toMap();
            existing["playCount"] = existing["playCount"].toInt() + 1;
            existing["lastPlayed"] = item["lastPlayed"];
            currentHistory[i] = existing;
            found = true;
            break;
        }
    }
    
    if (!found) {
        currentHistory.prepend(item);
    }
    
    while (currentHistory.size() > 500) {
        currentHistory.removeLast();
    }
    
    return saveHistory(currentHistory);
}

bool DataPersistence::removeHistoryItem(const QString &historyId) {
    QVariantList history = loadHistory();
    
    for (int i = 0; i < history.size(); ++i) {
        if (history[i].toMap()["historyId"].toString() == historyId ||
            history[i].toMap()["id"].toString() == historyId) {
            history.removeAt(i);
            return saveHistory(history);
        }
    }
    
    return false;
}

bool DataPersistence::clearHistory() {
    QJsonObject root;
    root["version"] = "1.0";
    root["records"] = QJsonArray();
    
    return writeJsonFile(m_dataDir + "/history.json", QJsonDocument(root));
}

QVariantList DataPersistence::loadFavorites() {
    return loadFavorites(-1);  // -1 = 未登录/默认
}

QVariantList DataPersistence::loadFavorites(int userId) {
    QString fileName = userId > 0
        ? QString("favorites_%1.json").arg(userId)
        : "favorites.json";
    QString content = readJsonFile(m_dataDir + "/" + fileName);
    QJsonDocument doc = QJsonDocument::fromJson(content.toUtf8());

    if (!doc.isObject() || !doc.object().contains("favorites")) {
        return QVariantList();
    }

    QJsonArray favorites = doc.object()["favorites"].toArray();
    QVariantList result;

    for (const QJsonValue &val : favorites) {
        result.append(jsonToVariantMap(val.toObject()));
    }

    qDebug() << "[DataPersistence] 加载了" << result.size() << "首收藏 (userId=" << userId << ")";
    return result;
}

bool DataPersistence::saveFavorites(const QVariantList &favoritesList) {
    return saveFavorites(favoritesList, -1);
}

bool DataPersistence::saveFavorites(const QVariantList &favoritesList, int userId) {
    QJsonObject root;
    root["version"] = "1.0";
    root["lastUpdated"] = QDateTime::currentDateTime().toString(Qt::ISODate);

    QJsonArray favorites;
    for (const QVariant &item : favoritesList) {
        favorites.append(variantMapToJson(item.toMap()));
    }
    root["favorites"] = favorites;

    QString fileName = userId > 0
        ? QString("favorites_%1.json").arg(userId)
        : "favorites.json";
    return writeJsonFile(m_dataDir + "/" + fileName, QJsonDocument(root));
}

bool DataPersistence::addFavorite(const QVariantMap &item) {
    QVariantList favorites = loadFavorites();
    
    for (int i = 0; i < favorites.size(); ++i) {
        if (favorites[i].toMap()["id"].toString() == item["id"].toString()) {
            return true;
        }
    }
    
    favorites.prepend(item);
    return saveFavorites(favorites);
}

bool DataPersistence::removeFavorite(const QString &songId) {
    QVariantList favorites = loadFavorites();
    
    for (int i = 0; i < favorites.size(); ++i) {
        if (favorites[i].toMap()["id"].toString() == songId) {
            favorites.removeAt(i);
            return saveFavorites(favorites);
        }
    }
    
    return false;
}

bool DataPersistence::clearAllFavorites() {
    QJsonObject root;
    root["version"] = "1.0";
    root["favorites"] = QJsonArray();
    
    return writeJsonFile(m_dataDir + "/favorites.json", QJsonDocument(root));
}
