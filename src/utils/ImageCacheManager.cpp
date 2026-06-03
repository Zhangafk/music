#include "ImageCacheManager.h"
#include <QDebug>

ImageCacheManager::ImageCacheManager(QObject *parent, int maxCost)
    : QObject(parent)
    , m_maxCost(maxCost)
{
    m_cache.setMaxCost(m_maxCost);
    m_networkManager = new QNetworkAccessManager(this);
    
    qDebug() << "[ImageCache] Initialized with max cache size:" << maxCost;
}

ImageCacheManager::~ImageCacheManager()
{
    clearCache();
}

QPixmap ImageCacheManager::getImage(const QString &url, const QSize &size)
{
    if (url.isEmpty()) return QPixmap();
    
    if (m_cache.contains(url)) {
        QPixmap *cached = m_cache.object(url);
        if (cached && !cached->isNull()) {
            qDebug() << "[ImageCache] Cache hit:" << url;
            return size.isValid() ? scaleImage(*cached, size) : *cached;
        }
    }
    
    if (m_pendingDownloads.values().contains(url)) {
        return QPixmap();  // 正在下载中
    }
    
    downloadImage(url);
    return QPixmap();  // 返回空，异步加载
}

void ImageCacheManager::downloadImage(const QString &url)
{
    QUrl imageUrl(url);
    QNetworkRequest request(imageUrl);
    QNetworkReply *reply = m_networkManager->get(request);
    m_pendingDownloads[reply] = url;
    
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onImageDownloaded(reply);
    });
}

void ImageCacheManager::onImageDownloaded(QNetworkReply *reply)
{
    QString url = m_pendingDownloads.take(reply);
    
    if (reply->error() == QNetworkReply::NoError) {
        QByteArray data = reply->readAll();
        QPixmap pixmap;
        pixmap.loadFromData(data);
        
        if (!pixmap.isNull()) {
            QPixmap *cached = new QPixmap(pixmap);
            m_cache.insert(url, cached, 1);
            
            emit imageReady(url, pixmap);
            qDebug() << "[ImageCache] Downloaded and cached:" << url 
                     << "Size:" << pixmap.size();
        }
    } else {
        qWarning() << "[ImageCache] Download failed:" << url 
                   << "Error:" << reply->errorString();
    }
    
    reply->deleteLater();
}

QPixmap ImageCacheManager::scaleImage(const QPixmap &original, const QSize &size)
{
    return original.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

void ImageCacheManager::prefetchImages(const QStringList &urls)
{
    for (const QString &url : urls) {
        if (!m_cache.contains(url)) {
            downloadImage(url);
        }
    }
}

void ImageCacheManager::clearCache()
{
    m_cache.clear();
    emit cacheCleared();
    qDebug() << "[ImageCache] Cache cleared";
}
