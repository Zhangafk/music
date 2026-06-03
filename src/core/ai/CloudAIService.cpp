#include "CloudAIService.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>

CloudAIService::CloudAIService(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_config(AIConfig::instance())
{
    qDebug() << "[CloudAI] Service initialized";
    
    if (m_config.isCloudEnabled() && !m_config.openaiApiKey().isEmpty()) {
        m_currentProvider = OpenAI;
        qDebug() << "[CloudAI] Using OpenAI provider";
    } else {
        m_currentProvider = LocalOnly;
        qDebug() << "[CloudAI] Cloud disabled or no API key, using local only";
    }
}

CloudAIService::~CloudAIService()
{
}

void CloudAIService::setProvider(Provider provider)
{
    m_currentProvider = provider;
}

CloudAIService::Provider CloudAIService::currentProvider() const
{
    return m_currentProvider;
}

bool CloudAIService::isAvailable() const
{
    return m_currentProvider != LocalOnly && 
           (m_currentProvider == OpenAI ? !m_config.openaiApiKey().isEmpty() : true);
}

QVariantMap CloudAIService::analyzeIntent(const QString &query)
{
    if (!isAvailable()) {
        return {{"error", "Cloud service not available"}, {"fallback", true}};
    }
    
    emit requestStarted("intent_analysis");
    qDebug() << "[CloudAI] Analyzing intent for:" << query;
    
    QVariantMap payload;
    payload["model"] = "gpt-3.5-turbo";
    payload["messages"] = QVariantList({
        QVariantMap{{"role", "system"}, {"content", 
            "You are a music assistant. Analyze user intent from their query about music. "
            "Return JSON with: intent (play_music, play_emotion, play_scenario, play_artist, "
            "search, recommend, control_player), entities (artist, genre, emotion, scenario), "
            "confidence (0-1). Only return valid JSON."}},
        QVariantMap{{"role", "user"}, {"content", query}}
    });
    payload["max_tokens"] = 150;
    payload["temperature"] = 0.7;
    
    QVariantMap result = callOpenAI("/chat/completions", payload);
    
    emit requestCompleted("intent_analysis", result);
    return result;
}

QVariantMap CloudAIService::analyzeSentiment(const QString &text)
{
    if (!isAvailable()) {
        return {{"error", "Service unavailable"}, {"use_local", true}};
    }
    
    emit requestStarted("sentiment_analysis");
    qDebug() << "[CloudAI] Analyzing sentiment...";
    
    QVariantMap payload;
    payload["model"] = "gpt-3.5-turbo";
    payload["messages"] = QVariantList({
        QVariantMap{{"role", "system"}, {"content", 
            "Analyze the emotional sentiment of this text (lyrics or user message). "
            "Return JSON with: emotion (happy/sad/calm/energetic/romantic), "
            "score (0-1 intensity), keywords (list of emotion words found)."}},
        QVariantMap{{"role", "user"}, {"content", text}}
    });
    payload["max_tokens"] = 100;
    payload["temperature"] = 0.3;  // Lower temperature for more consistent results
    
    QVariantMap result = callOpenAI("/chat/completions", payload);
    
    emit requestCompleted("sentiment_analysis", result);
    return result;
}

QVariantMap CloudAIService::analyzeEmotionAdvanced(const QString &lyrics)
{
    if (!isAvailable()) {
        return {{"error", "Service unavailable"}, {"use_local", true}};
    }
    
    emit requestStarted("emotion_advanced");
    qDebug() << "[CloudAI] Advanced emotion analysis...";
    
    QVariantMap payload;
    payload["model"] = "gpt-3.5-turbo";
    payload["messages"] = QVariantList({
        QVariantMap{{"role", "system"}, {"content", 
            "You are an expert in music emotion analysis. Analyze these lyrics and provide: "
            "1) dominant_emotion (happy/sad/calm/energetic/romantic) "
            "2) emotion_curve (array of {timestamp, emotion, intensity} for each section) "
            "3) confidence (0-1) "
            "4) description (2-3 sentence summary of emotional journey). "
            "Return valid JSON only."}},
        QVariantMap{{"role", "user"}, {"content", lyrics.length() > 2000 ? lyrics.left(2000) + "..." : lyrics}}
    });
    payload["max_tokens"] = 300;
    payload["temperature"] = 0.4;
    
    QVariantMap result = callOpenAI("/chat/completions", payload);
    
    emit requestCompleted("emotion_advanced", result);
    return result;
}

QVariantList CloudAIService::getSmartRecommendations(const QVariantList &userHistory, int limit)
{
    Q_UNUSED(userHistory);
    Q_UNUSED(limit);
    
    // Placeholder - would implement collaborative filtering + content-based hybrid
    qDebug() << "[CloudAI] Smart recommendations (not yet implemented)";
    return QVariantList();
}

QVariantMap CloudAIService::extractEntities(const QString &text)
{
    Q_UNUSED(text);
    return QVariantMap();
}

QVariantMap CloudAIService::callOpenAI(const QString &endpoint, const QVariantMap &payload)
{
    if (!isAvailable() || m_currentProvider != OpenAI) {
        return {{"error", "OpenAI not configured"}};
    }
    
    QUrl url(m_config.openaiBaseUrl() + endpoint);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", 
                         QString("Bearer %1").arg(m_config.openaiApiKey()).toUtf8());
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    
    QJsonDocument jsonDoc(QJsonObject::fromVariantMap(payload));
    QNetworkReply *reply = m_networkManager->post(request, jsonDoc.toJson(QJsonDocument::Compact));
    m_pendingRequests[reply] = endpoint;
    
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onOpenAIResponse(reply);
    });
    
    // Set timeout
    QTimer::singleShot(m_config.openaiTimeout(), this, [this, reply]() {
        if (reply->isRunning()) {
            reply->abort();
            emit requestFailed(m_pendingRequests.value(reply, ""), "Request timeout");
        }
    });
    
    return {};  // Async response via signal
}

void CloudAIService::onOpenAIResponse(QNetworkReply *reply)
{
    QString endpoint = m_pendingRequests.take(reply);
    
    if (reply->error() == QNetworkReply::NoError) {
        QByteArray data = reply->readAll();
        QVariantMap result = parseOpenAIResponse(data);
        
        if (!result.contains("error")) {
            qDebug() << "[CloudAI] OpenAI response received for:" << endpoint;
        } else {
            qWarning() << "[CloudAI] Parse error:" << result["error"].toString();
        }
    } else {
        qWarning() << "[CloudAI] Network error:" << reply->errorString();
        emit networkError(reply->errorString());
    }
    
    reply->deleteLater();
}

QVariantMap CloudAIService::parseOpenAIResponse(const QByteArray &data)
{
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    
    if (parseError.error != QJsonParseError::NoError) {
        return {{"error", "JSON parse failed: " + parseError.errorString()}};
    }
    
    QJsonObject root = doc.object();
    
    if (root.contains("choices") && root["choices"].isArray()) {
        QJsonArray choices = root["choices"].toArray();
        if (!choices.isEmpty()) {
            QJsonObject choice = choices.first().toObject();
            if (choice.contains("message")) {
                QString content = choice["message"].toObject()["content"].toString();
                
                // Try to parse as JSON
                QJsonDocument contentDoc = QJsonDocument::fromJson(content.toUtf8(), &parseError);
                if (parseError.error == QJsonParseError::NoError) {
                    return contentDoc.object().toVariantMap();
                } else {
                    // Return raw text if not valid JSON
                    return {{"raw_response", content}};
                }
            }
        }
    }
    
    if (root.contains("error")) {
        return {{"error", root["error"].toObject()["message"].toString()}};
    }
    
    return {};
}

QVariantMap CloudAIService::callBaiduNLP(const QString &endpoint, const QVariantMap &params)
{
    Q_UNUSED(endpoint);
    Q_UNUSED(params);
    // TODO: Implement Baidu NLP integration
    return {};
}

QVariantMap CloudAIService::parseBaiduResponse(const QByteArray &data)
{
    Q_UNUSED(data);
    // TODO: Implement Baidu NLP response parsing
    return {};
}

void CloudAIService::onBaiduResponse(QNetworkReply *reply)
{
    Q_UNUSED(reply);
    // TODO: Implement Baidu NLP response handling
}
