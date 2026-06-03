#ifndef ONLINEMUSICSERVICE_H
#define ONLINEMUSICSERVICE_H

#include <QObject>
#include <QVariantMap>
#include <QVariantList>
#include <QNetworkAccessManager>
#include <QNetworkReply>

/**
 * 在线音乐搜索服务
 * 使用公开的音乐搜索API获取歌曲信息、封面和试听URL
 * 当前实现：网易云音乐搜索API（非官方）
 */
class OnlineMusicService : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool isAvailable READ isAvailable NOTIFY availabilityChanged)
    Q_PROPERTY(bool isSearching READ isSearching NOTIFY searchingChanged)

public:
    explicit OnlineMusicService(QObject *parent = nullptr);
    ~OnlineMusicService();

    bool isAvailable() const;
    bool isSearching() const;

    /**
     * 搜索歌曲
     * @param keyword 搜索关键词
     * @param limit 返回数量（默认20）
     */
    Q_INVOKABLE void searchSongs(const QString &keyword, int limit = 20);

    /**
     * 获取歌曲详情（包含封面URL）
     * @param songId 歌曲ID
     */
    Q_INVOKABLE void getSongDetail(const QString &songId);

    /**
     * 获取歌曲播放URL
     * @param songId 歌曲ID
     */
    Q_INVOKABLE void getSongUrl(const QString &songId);

    /**
     * 搜索并获取带封面的推荐歌曲
     * @param keyword 搜索关键词
     * @param limit 返回数量
     */
    Q_INVOKABLE void searchWithDetails(const QString &keyword, int limit = 10);

    /**
     * 根据情绪关键词搜索音乐
     * @param emotion 情绪 (happy/sad/calm/energetic/romantic)
     * @param limit 返回数量
     */
    Q_INVOKABLE void searchByEmotion(const QString &emotion, int limit = 10);

    Q_INVOKABLE void getLyric(const QString &songId);

    Q_INVOKABLE void searchAndGetUrl(const QString &keyword);
    Q_INVOKABLE void getUrlById(int songId, const QString &title = "", const QString &artist = "", int duration = 0, const QString &albumArt = "");

    Q_INVOKABLE void setApiServer(const QString &serverUrl);
    Q_INVOKABLE void tryNextApiServer();
    Q_INVOKABLE QString apiServer() const;

signals:
    void searchCompleted(const QVariantList &songs);
    void songDetailReady(const QVariantMap &detail);
    void songUrlReady(const QString &songId, const QString &url);
    void searchWithDetailsCompleted(const QVariantList &songs);
    void searchAndGetUrlCompleted(const QString &url, const QString &title, const QString &artist, int duration, const QString &albumArt, const QString &songId = "");
    void lyricReady(const QString &songId, const QString &lyric);
    void lyricFailed(const QString &errorMsg);
    void searchFailed(const QString &errorMsg);
    void availabilityChanged();
    void searchingChanged();

private slots:
    void onSearchReply(QNetworkReply *reply);
    void onDetailReply(QNetworkReply *reply);
    void onUrlReply(QNetworkReply *reply);
    void onLyricReply(QNetworkReply *reply);
    void onFetchUrlReply(QNetworkReply *reply);

private:
    QVariantMap parseNeteaseSong(const QJsonObject &obj);
    QString emotionToKeyword(const QString &emotion);
    void fetchUrlById(int songId, const QString &title, const QString &artist, int duration, const QString &albumArt);

    QNetworkAccessManager *m_networkManager;
    QString m_apiServer = "https://music163.xuanmou.com.cn";
    bool m_isSearching = false;
    QStringList m_fallbackServers;
    int m_currentServerIndex = 0;
    int m_currentRequestId = 0;

    // 缓存搜索结果
    QVariantList m_lastSearchResults;
    QMap<QNetworkReply*, QString> m_pendingRequests;  // reply -> requestType/keyword
    QMap<QNetworkReply*, QString> m_searchKeywords;    // reply -> 原始搜索keyword (用于缓存)

    // 搜索结果内存缓存 (keyword -> results + timestamp)
    QMap<QString, QPair<QVariantList, qint64>> m_searchCache;
    static const int SEARCH_CACHE_TTL_MS = 30 * 60 * 1000; // 30分钟

    // 歌曲URL内存缓存 (songId -> url + timestamp)
    QMap<QString, QPair<QString, qint64>> m_urlCache;
    static const int URL_CACHE_TTL_MS = 30 * 60 * 1000; // 30分钟

    // 2026-05-20: fetchUrlById/getUrlById 异步请求时暂存的歌曲信息
    QMap<QNetworkReply*, QVariantMap> m_pendingFetchUrlData;
};

#endif // ONLINEMUSICSERVICE_H
