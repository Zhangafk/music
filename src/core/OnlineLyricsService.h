#ifndef ONLELYRICSSERVICE_H
#define ONLELYRICSSERVICE_H

#include <QObject>
#include <QString>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrl>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QDir>
#include <QDebug>

class OnlineLyricsService : public QObject
{
    Q_OBJECT

public:
    explicit OnlineLyricsService(QObject *parent = nullptr);
    ~OnlineLyricsService();

    /**
     * @brief 搜索在线歌词（混合模式：本地优先 + 在线备用）
     * @param title 歌曲标题
     * @param artist 艺术家
     * @param duration 歌曲时长（秒），用于精确匹配
     */
    void searchLyrics(const QString &title, const QString &artist, int duration = 0);

    /**
     * @brief 从URL加载在线歌词
     * @param url 歌词文件URL
     */
    void loadFromUrl(const QUrl &url);

    /**
     * @brief 手动指定歌词文件路径
     * @param filePath 本地.lrc文件路径
     */
    void loadFromFile(const QString &filePath);

    /**
     * @brief 取消当前搜索/加载操作
     */
    void cancel();

signals:
    /**
     * @brief 歌词搜索完成信号
     * @param success 是否成功
     * @param lyrics LRC格式歌词内容
     * @param source 数据来源 ("local" 或 "online")
     */
    void searchFinished(bool success, const QString &lyrics, const QString &source);

    /**
     * @brief 发现多个候选歌词时的信号
     * @param candidates 候选歌词列表 [{title, artist, url}, ...]
     */
    void candidatesFound(const QVariantList &candidates);

    /**
     * @brief 进度更新信号
     * @param message 状态消息
     */
    void progressUpdated(const QString &message);

    /**
     * @brief 错误信号
     * @param errorMessage 错误信息
     */
    void errorOccurred(const QString &errorMessage);

private slots:
    void onNetworkReply(QNetworkReply *reply);
    void onSearchReply(QNetworkReply *reply);
    void onLyricsReply(QNetworkReply *reply);

private:
    // 本地歌词搜索
    bool searchLocalLyrics(const QString &title, const QString &artist);
    QStringList findLocalLrcFiles(const QString &title, const QString &artist);
    // 在线歌词搜索（网易云音乐API）
    void searchOnlineLyrics(const QString &title, const QString &artist);
    void fetchLyricsById(int songId, const QString &title, const QString &artist);
    QString decodeNeteaseLyrics(const QByteArray &data);
    QString mergeTranslationLyrics(const QString &original, const QString &translation);
    
    // 缓存管理
    QString getCachePath(const QString &title, const QString &artist);
    bool saveToCache(const QString &lyrics, const QString &title, const QString &artist);
    QString loadFromCache(const QString &title, const QString &artist);

    // 工具函数
    QString normalizeString(const QString &str) const;
    QStringList generateSearchKeywords(const QString &title, const QString &artist) const;

    // 成员变量
    QNetworkAccessManager *m_networkManager;
    QNetworkReply *m_currentReply;
    QString m_cacheDirectory;

    // 搜索结果临时存储（用于缓存）
    QString m_searchedTitle;
    QString m_searchedArtist;

    // 配置常量
    static constexpr int SEARCH_TIMEOUT_MS = 10000;  // 10秒超时
};

#endif // ONLELYRICSSERVICE_H
