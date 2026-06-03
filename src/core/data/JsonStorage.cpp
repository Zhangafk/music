#include "JsonStorage.h"
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QVariantMap>
#include <QDateTime>
#include <QDebug>

JsonStorage::JsonStorage(QObject *parent)
    : QObject(parent) {
}

bool JsonStorage::save(const QString &filePath, const nlohmann::json &data) {
    try {
        std::string jsonString = data.dump(2);
        QFile file(filePath);
        
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            emit errorOccurred("Cannot open file for writing: " + filePath);
            return false;
        }
        
        file.write(QByteArray::fromStdString(jsonString));
        file.close();
        emit fileSaved(filePath);
        return true;
    } catch (const std::exception &e) {
        emit errorOccurred(QString("JSON serialization error: %1").arg(e.what()));
        return false;
    }
}

bool JsonStorage::atomicWrite(const QString &filePath, const nlohmann::json &data) {
    try {
        std::string jsonString = data.dump(2);
        QByteArray jsonData = QByteArray::fromStdString(jsonString);
        return atomicWrite(filePath, jsonData);
    } catch (const std::exception &e) {
        emit errorOccurred(QString("JSON serialization error: %1").arg(e.what()));
        return false;
    }
}

bool JsonStorage::atomicWrite(const QString &filePath, const QByteArray &data) {
    QFileInfo fileInfo(filePath);
    QDir().mkpath(fileInfo.absolutePath());
    
    QString tempPath = filePath + ".tmp_" + QDateTime::currentDateTime().toString("yyyyMMddHHmmsszzz");
    
    {
        QFile tempFile(tempPath);
        if (!tempFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            emit errorOccurred("Cannot create temp file: " + tempPath);
            return false;
        }
        
        if (tempFile.write(data) == -1) {
            tempFile.close();
            tempFile.remove();
            emit errorOccurred("Failed to write to temp file");
            return false;
        }
        
        tempFile.flush();
        tempFile.close();
    }
    
    if (QFile::exists(filePath)) {
        if (!createBackup(filePath, 5)) {
            qWarning() << "[JsonStorage] Backup creation failed, continuing anyway";
        }
    }
    
    if (!QFile::rename(tempPath, filePath)) {
        QFile::remove(tempPath);
        emit errorOccurred("Atomic rename failed from " + tempPath + " to " + filePath);
        return false;
    }
    
    emit fileSaved(filePath);
    qDebug() << "[JsonStorage] Atomic write completed:" << filePath;
    return true;
}

nlohmann::json JsonStorage::load(const QString &filePath) {
    if (!exists(filePath)) {
        return nlohmann::json::object();
    }
    
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit errorOccurred("Cannot open file for reading: " + filePath);
        return nlohmann::json::object();
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    try {
        return nlohmann::json::parse(data.toStdString());
    } catch (const std::exception &e) {
        emit errorOccurred(QString("JSON parse error in %1: %2").arg(filePath, e.what()));
        
        QStringList backups = getBackupFiles(filePath);
        if (!backups.isEmpty()) {
            qWarning() << "[JsonStorage] Attempting to restore from latest backup";
            if (restoreFromBackup(filePath, 0)) {
                return load(filePath);
            }
        }
        
        return nlohmann::json::object();
    }
}

bool JsonStorage::exists(const QString &filePath) const {
    return QFile::exists(filePath);
}

QVariantMap JsonStorage::loadAsVariantMap(const QString &filePath) {
    auto json = load(filePath);
    QJsonDocument doc = QJsonDocument::fromJson(QString::fromStdString(json.dump()).toUtf8());
    return doc.object().toVariantMap();
}

bool JsonStorage::saveFromVariantMap(const QString &filePath, const QVariantMap &data) {
    QJsonObject obj = QJsonObject::fromVariantMap(data);
    QJsonDocument doc(obj);
    
    std::string jsonStr = doc.toJson(QJsonDocument::Indented).toStdString();
    return atomicWrite(filePath, QByteArray::fromStdString(jsonStr));
}

bool JsonStorage::createBackup(const QString &filePath, int maxBackups) {
    if (!QFile::exists(filePath)) {
        emit errorOccurred("Source file does not exist: " + filePath);
        return false;
    }
    
    rotateBackups(filePath, maxBackups);
    
    QString backupPath = generateBackupPath(filePath, 0);
    
    if (QFile::copy(filePath, backupPath)) {
        emit backupCreated(backupPath);
        qDebug() << "[JsonStorage] Backup created:" << backupPath;
        return true;
    } else {
        emit errorOccurred("Failed to create backup: " + backupPath);
        return false;
    }
}

QStringList JsonStorage::getBackupFiles(const QString &filePath) const {
    QStringList backups;
    QFileInfo fileInfo(filePath);
    QDir dir(fileInfo.absolutePath());
    QString baseName = fileInfo.completeBaseName();
    QString suffix = fileInfo.suffix();
    
    QStringList filters;
    if (suffix.isEmpty()) {
        filters << baseName + ".bak_*.json";
    } else {
        filters << baseName + ".bak_*." + suffix;
    }
    
    QFileInfoList files = dir.entryInfoList(filters, QDir::Files, QDir::Time | QDir::Reversed);
    
    for (const auto &file : files) {
        backups.append(file.absoluteFilePath());
    }
    
    return backups;
}

bool JsonStorage::restoreFromBackup(const QString &filePath, int backupIndex) {
    QStringList backups = getBackupFiles(filePath);
    
    if (backupIndex < 0 || backupIndex >= backups.size()) {
        emit errorOccurred("Invalid backup index");
        return false;
    }
    
    QString backupPath = backups[backupIndex];
    
    if (!QFile::exists(backupPath)) {
        emit errorOccurred("Backup file not found: " + backupPath);
        return false;
    }
    
    if (QFile::exists(filePath)) {
        QFile::remove(filePath);
    }
    
    if (QFile::copy(backupPath, filePath)) {
        qDebug() << "[JsonStorage] Restored from backup:" << backupPath;
        emit fileLoaded(filePath);
        return true;
    } else {
        emit errorOccurred("Failed to restore from backup");
        return false;
    }
}

QString JsonStorage::defaultMusicLibraryPath() { return "data/music_library.json"; }
QString JsonStorage::defaultPlaylistsPath() { return "data/playlists.json"; }
QString JsonStorage::defaultEqPresetsPath() { return "data/eq_presets.json"; }
QString JsonStorage::defaultAppSettingsPath() { return "data/app_settings.json"; }

QString JsonStorage::generateBackupPath(const QString &originalPath, int index) const {
    QFileInfo fileInfo(originalPath);
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString baseName = fileInfo.completeBaseName();
    QString suffix = fileInfo.suffix();
    
    if (suffix.isEmpty()) {
        return fileInfo.absolutePath() + "/" + baseName + 
               QString(".bak_%1_%2.json").arg(index).arg(timestamp);
    } else {
        return fileInfo.absolutePath() + "/" + baseName + 
               QString(".bak_%1_%2.").arg(index).arg(timestamp) + suffix;
    }
}

bool JsonStorage::rotateBackups(const QString &filePath, int maxBackups) {
    QStringList existingBackups = getBackupFiles(filePath);
    
    while (existingBackups.size() >= maxBackups) {
        QString oldest = existingBackups.takeFirst();
        if (!QFile::remove(oldest)) {
            qWarning() << "[JsonStorage] Failed to remove old backup:" << oldest;
        }
    }
    
    for (int i = existingBackups.size() - 1; i >= 0; --i) {
        QString newPath = generateBackupPath(filePath, i + 1);
        if (!QFile::rename(existingBackups[i], newPath)) {
            qWarning() << "[JsonStorage] Failed to rotate backup:" << existingBackups[i];
        }
    }
    
    return true;
}
