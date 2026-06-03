#ifndef CLOUDAISERVICE_H
#define CLOUDAISERVICE_H

#include <QObject>
#include <QVariantMap>
#include <QVariantList>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include "AIConfig.h"

class CloudAIService : public QObject {
    Q_OBJECT
    
public:
    enum Provider {
        OpenAI,
        BaiduNLP,
        LocalOnly
    };
    Q_ENUM(Provider)
    
    explicit CloudAIService(QObject *parent = nullptr);
    ~CloudAIService();
    
    // NLP related
    Q_INVOKABLE QVariantMap analyzeIntent(const QString &query);
    Q_INVOKABLE QVariantMap extractEntities(const QString &text);
    
    // Sentiment analysis
    Q_INVOKABLE QVariantMap analyzeSentiment(const QString &text);
    Q_INVOKABLE QVariantMap analyzeEmotionAdvanced(const QString &lyrics);
    
    // Music recommendation (advanced)
    Q_INVOKABLE QVariantList getSmartRecommendations(
        const QVariantList &userHistory, 
        int limit = 20
    );
    
    // Configuration
    void setProvider(Provider provider);
    Provider currentProvider() const;
    bool isAvailable() const;
    
signals:
    void requestStarted(const QString &type);
    void requestCompleted(const QString &type, const QVariantMap &result);
    void requestFailed(const QString &type, const QString &error);
    void networkError(const QString &errorMsg);
    
private slots:
    void onOpenAIResponse(QNetworkReply *reply);
    void onBaiduResponse(QNetworkReply *reply);
    
private:
    QVariantMap callOpenAI(const QString &endpoint, const QVariantMap &payload);
    QVariantMap callBaiduNLP(const QString &endpoint, const QVariantMap &params);
    QVariantMap parseOpenAIResponse(const QByteArray &data);
    QVariantMap parseBaiduResponse(const QByteArray &data);
    
    QNetworkAccessManager *m_networkManager;
    Provider m_currentProvider = LocalOnly;
    AIConfig &m_config;
    
    QMap<QNetworkReply*, QString> m_pendingRequests;
};

#endif // CLOUDAISERVICE_H
