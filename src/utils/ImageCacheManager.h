#ifndef IMAGECACHEMANAGER_H
#define IMAGECACHEMANAGER_H

#include <QObject>
#include <QUrl>
#include <QPixmap>
#include <QCache>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class ImageCacheManager : public QObject {
    Q_OBJECT
    
public:
    explicit ImageCacheManager(QObject *parent = nullptr, int maxCost = 50);
    ~ImageCacheManager();
    
    Q_INVOKABLE QPixmap getImage(const QString &url, const QSize &size = QSize());
    Q_INVOKABLE void prefetchImages(const QStringList &urls);
    Q_INVOKABLE void clearCache();
    int cacheSize() const;
    int maxCacheSize() const;
    
signals:
    void imageReady(const QString &url, const QPixmap &pixmap);
    void cacheCleared();
    
private slots:
    void onImageDownloaded(QNetworkReply *reply);
    
private:
    void downloadImage(const QString &url);
    QPixmap scaleImage(const QPixmap &original, const QSize &size);
    
    QCache<QString, QPixmap> m_cache;
    QNetworkAccessManager *m_networkManager;
    QMap<QNetworkReply*, QString> m_pendingDownloads;
    int m_maxCost;
};

#endif // IMAGECACHEMANAGER_H
