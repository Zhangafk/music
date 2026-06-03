#ifndef DATAPERSISTENCE_H
#define DATAPERSISTENCE_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QString>

class DataPersistence : public QObject {
    Q_OBJECT
    
public:
    explicit DataPersistence(QObject *parent = nullptr);
    ~DataPersistence();
    
    bool initialize();
    
    QVariantList loadHistory();
    bool saveHistory(const QVariantList &historyList);
    bool appendHistoryItem(const QVariantMap &item);
    bool removeHistoryItem(const QString &historyId);
    bool clearHistory();
    
    QVariantList loadFavorites();
    QVariantList loadFavorites(int userId);
    bool saveFavorites(const QVariantList &favoritesList);
    bool saveFavorites(const QVariantList &favoritesList, int userId);
    bool addFavorite(const QVariantMap &item);
    bool removeFavorite(const QString &songId);
    bool clearAllFavorites();
    
    QString getDataDirectory() const;
    bool backupFile(const QString &filePath);
    
signals:
    void dataSaved(const QString &dataType);
    void dataLoadFailed(const QString &error);
    
private:
    QString readJsonFile(const QString &filePath);
    bool writeJsonFile(const QString &filePath, const QJsonDocument &doc);
    QVariantMap jsonToVariantMap(const QJsonObject &obj);
    QJsonObject variantMapToJson(const QVariantMap &map);
    
    QString m_dataDir;
};

#endif
