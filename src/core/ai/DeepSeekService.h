#ifndef DEEPSEEKSERVICE_H
#define DEEPSEEKSERVICE_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QVariantList>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QQueue>

/**
 * DeepSeek AI 服务
 * 兼容OpenAI API格式，支持DeepSeek和所有OpenAI兼容端点
 * 功能：智能对话、情绪分析、音乐推荐、自然语言理解
 */
class DeepSeekService : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool isAvailable READ isAvailable NOTIFY availabilityChanged)
    Q_PROPERTY(bool isProcessing READ isProcessing NOTIFY processingChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY errorOccurred)

public:
    explicit DeepSeekService(QObject *parent = nullptr);
    ~DeepSeekService();

    // 系统提示词（public 供 BehaviorAnalyzer 使用）
    static const QString MUSIC_ASSISTANT_SYSTEM_PROMPT;
    static const QString BEHAVIOR_ANALYSIS_PROMPT;

    bool isAvailable() const;
    bool isProcessing() const;
    QString lastError() const;

    // ========== 核心AI功能 ==========

    /**
     * 智能对话 - 音乐助手
     * @param userMessage 用户消息
     * @param conversationHistory 对话历史
     */
    Q_INVOKABLE void chat(const QString &userMessage,
                          const QVariantList &conversationHistory = QVariantList(),
                          const QString &userContext = "",
                          bool overrideSystemPrompt = false);

    /**
     * 分析用户情绪（基于文本输入）
     * @param text 用户输入的文本
     */
    Q_INVOKABLE void analyzeEmotion(const QString &text);

    /**
     * 根据情绪推荐音乐
     * @param emotion 情绪类型 (happy/sad/calm/energetic/romantic/melancholy)
     * @param songLibrary 用户本地歌曲列表（JSON格式摘要）
     */
    Q_INVOKABLE void recommendByEmotion(const QString &emotion,
                                         const QVariantList &songLibrary = QVariantList());

    /**
     * 自然语言搜索理解
     * @param query 用户自然语言查询
     * @param songLibrary 可搜索的歌曲列表
     */
    Q_INVOKABLE void understandSearchQuery(const QString &query,
                                            const QVariantList &songLibrary = QVariantList());

    /**
     * 场景播放列表生成
     * @param scenario 场景名称（学习/运动/放松/通勤/派对/睡眠）
     * @param songLibrary 用户本地歌曲列表
     */
    Q_INVOKABLE void generateScenarioPlaylist(const QString &scenario,
                                                const QVariantList &songLibrary = QVariantList());

    /**
     * 智能推荐（基于用户画像）
     * @param userProfile 用户播放历史和偏好
     * @param songLibrary 用户本地歌曲列表
     */
    Q_INVOKABLE void smartRecommend(const QVariantMap &userProfile,
                                     const QVariantList &songLibrary = QVariantList());

    /**
     * 生成推荐关键词（非流式，用于推荐管线）
     * @param userContext 用户行为数据摘要
     */
    Q_INVOKABLE void generateRecommendationKeywords(const QString &userContext);

    // ========== 配置 ==========

    Q_INVOKABLE void setApiKey(const QString &key);
    Q_INVOKABLE void setBaseUrl(const QString &url);
    Q_INVOKABLE void setModel(const QString &model);
    Q_INVOKABLE QString apiKey() const;
    Q_INVOKABLE QString baseUrl() const;
    Q_INVOKABLE QString model() const;

signals:
    void chatResponse(const QString &response, bool isComplete);
    void emotionAnalyzed(const QString &emotion, double score, const QString &description);
    void recommendationsReady(const QVariantList &songs, const QString &reason);
    void searchResultsReady(const QVariantList &results, const QString &interpretedQuery);
    void scenarioPlaylistReady(const QVariantList &songs, const QString &scenarioName);
    void smartRecommendationsReady(const QVariantList &songs, const QString &profileSummary);
    void recommendationKeywordsReady(const QStringList &keywords);
    void availabilityChanged();
    void processingChanged();
    void errorOccurred(const QString &errorMsg);

private slots:
    void onNetworkReply(QNetworkReply *reply);
    void onStreamingReply();

private:
    void sendRequest(const QVariantList &messages, const QString &requestType,
                     const QVariantMap &extraParams = QVariantMap());
    void processStreamChunk(const QByteArray &chunk, const QString &requestType, QNetworkReply *reply);
    void processCompleteResponse(const QString &response, const QString &requestType, QNetworkReply *reply);
    QJsonObject buildRequestBody(const QVariantList &messages, const QVariantMap &extraParams = QVariantMap());
    QString buildSongSummary(const QVariantList &songLibrary, int maxSongs = 30);

    // Response parsing helpers
    QJsonObject extractJsonFromResponse(const QString &response);
    QVariantList extractRecommendations(const QString &response);
    QVariantList extractSearchResults(const QString &response);
    QVariantList extractScenarioResults(const QString &response);

    QNetworkAccessManager *m_networkManager;
    QString m_apiKey;
    QString m_baseUrl = "https://api.deepseek.com";
    QString m_model = "deepseek-chat";

    bool m_isProcessing = false;
    QString m_lastError;

    // 流式响应缓冲
    struct PendingRequest {
        QString requestType;
        QString accumulatedResponse;
        QString lineBuffer;  // 2026-05-17: SSE行缓冲器（处理跨chunk的不完整行）
        QVariantMap context;
    };
    QMap<QNetworkReply*, PendingRequest> m_pendingRequests;
};

#endif // DEEPSEEKSERVICE_H
