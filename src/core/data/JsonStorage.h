#ifndef JSONSTORAGE_H
#define JSONSTORAGE_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QDateTime>
#include <nlohmann/json.hpp>

class JsonStorage : public QObject {
    Q_OBJECT
public:
    explicit JsonStorage(QObject *parent = nullptr);
    
    bool save(const QString &filePath, const nlohmann::json &data);
    nlohmann::json load(const QString &filePath);
    bool exists(const QString &filePath) const;
    
    bool atomicWrite(const QString &filePath, const nlohmann::json &data);
    bool atomicWrite(const QString &filePath, const QByteArray &data);
    
    QVariantMap loadAsVariantMap(const QString &filePath);
    bool saveFromVariantMap(const QString &filePath, const QVariantMap &data);
    
    bool createBackup(const QString &filePath, int maxBackups = 5);
    QStringList getBackupFiles(const QString &filePath) const;
    bool restoreFromBackup(const QString &filePath, int backupIndex = 0);
    
    static QString defaultMusicLibraryPath();
    static QString defaultPlaylistsPath();
    static QString defaultEqPresetsPath();
    static QString defaultAppSettingsPath();

signals:
    void fileSaved(const QString &filePath);
    void fileLoaded(const QString &filePath);
    void backupCreated(const QString &backupPath);
    void errorOccurred(const QString &error);

private:
    QString generateBackupPath(const QString &originalPath, int index) const;
    bool rotateBackups(const QString &filePath, int maxBackups);
};

#endif // JSONSTORAGE_H
