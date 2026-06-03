#include "DeepSeekService.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QRegularExpression>
#include <QDebug>

const QString DeepSeekService::MUSIC_ASSISTANT_SYSTEM_PROMPT =
    "你是MelodyMind音乐助手的AI核心，名叫「小韵」。你是一位专业的音乐顾问和情绪陪伴者。\n\n"
    "你的能力：\n"
    "1. 根据用户的听歌偏好和情绪状态，推荐合适的歌曲（可搜索在线音乐库）\n"
    "2. 分析音乐与情绪的关联，做用户的心理陪伴\n"
    "3. 帮助用户发现新歌、新歌手、新风格\n"
    "4. 提供音乐知识、歌手故事、歌曲背景等\n\n"
    "回复规则：\n"
    "- 用中文回复，语气亲切自然，像一个懂音乐的朋友\n"
    "- 推荐歌曲时格式：1. 歌手 - 歌名（推荐理由）\n"
    "- 每次推荐3-8首，给出推荐理由\n"
    "- 如果用户不在聊音乐，友善地引导回音乐话题\n"
    "- 回复简洁明了，不要啰嗦\n"
    "- 可以使用 emoji 增加亲和力\n\n"
    "当用户明确要求推荐歌曲时，在回复末尾用以下JSON格式附加推荐列表（方便APP解析）：\n"
    "```json\n"
    "{\"type\":\"recommend\",\"songs\":[{\"title\":\"歌名\",\"artist\":\"艺术家\",\"reason\":\"推荐理由\"}]}\n"
    "```\n"
    "普通对话不需要JSON，直接用文字回复即可。";

const QString DeepSeekService::BEHAVIOR_ANALYSIS_PROMPT =
    "你是MelodyMind的音乐分析引擎。根据用户的听歌行为数据，分析用户偏好并生成个性化推荐关键词。\n\n"
    "分析要求：\n"
    "- 识别用户偏好的音乐风格（如流行、摇滚、民谣、电子等）\n"
    "- 推断用户的情绪倾向（如开心、忧郁、放松、充满活力等）\n"
    "- 生成3-6个适合在线音乐搜索的推荐关键词\n\n"
    "严格返回以下JSON格式，不要任何其他文字：\n"
    "```json\n"
    "{\n"
    "  \"emotion\": \"happy|sad|calm|energetic|romantic|melancholy\",\n"
    "  \"emotion_description\": \"一句话描述用户情绪状态\",\n"
    "  \"preferred_genres\": [\"风格1\", \"风格2\", \"风格3\"],\n"
    "  \"search_keywords\": [\"关键词1\", \"关键词2\", \"关键词3\", \"关键词4\", \"关键词5\"],\n"
    "  \"profile_summary\": \"用一句话概括用户音乐画像\"\n"
    "}\n"
    "```";

DeepSeekService::DeepSeekService(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_baseUrl("https://api.deepseek.com")
{
    qDebug() << "[DeepSeek] Service initialized, base URL:" << m_baseUrl;
}

DeepSeekService::~DeepSeekService()
{
    // 取消所有待处理请求
    for (auto it = m_pendingRequests.begin(); it != m_pendingRequests.end(); ++it) {
        if (it.key()) {
            it.key()->abort();
            it.key()->deleteLater();
        }
    }
    m_pendingRequests.clear();
}

bool DeepSeekService::isAvailable() const
{
    return !m_apiKey.isEmpty();
}

bool DeepSeekService::isProcessing() const
{
    return m_isProcessing;
}

QString DeepSeekService::lastError() const
{
    return m_lastError;
}

// ========== 配置 ==========

void DeepSeekService::setApiKey(const QString &key)
{
    m_apiKey = key;
    emit availabilityChanged();
    qDebug() << "[DeepSeek] API key set, available:" << isAvailable();
}

void DeepSeekService::setBaseUrl(const QString &url)
{
    m_baseUrl = url;
    if (!m_baseUrl.endsWith("/")) m_baseUrl += "/";
    // 移除末尾的 /v1 等路径，我们会在请求时添加
    qDebug() << "[DeepSeek] Base URL set to:" << m_baseUrl;
}

void DeepSeekService::setModel(const QString &model)
{
    m_model = model;
    qDebug() << "[DeepSeek] Model set to:" << m_model;
}

QString DeepSeekService::apiKey() const { return m_apiKey; }
QString DeepSeekService::baseUrl() const { return m_baseUrl; }
QString DeepSeekService::model() const { return m_model; }

// ========== 核心AI功能 ==========

void DeepSeekService::chat(const QString &userMessage, const QVariantList &conversationHistory,
                           const QString &userContext, bool overrideSystemPrompt)
{
    if (!isAvailable()) {
        emit errorOccurred("未配置API Key，请在设置中输入DeepSeek API密钥");
        return;
    }

    QVariantList messages;

    if (overrideSystemPrompt && !userContext.isEmpty()) {
        // 使用 userContext 作为完整的系统提示词（用于行为分析等场景）
        messages.append(QVariantMap{{"role", "system"}, {"content", userContext}});
    } else {
        // 正常对话：使用默认系统提示词
        messages.append(QVariantMap{{"role", "system"}, {"content", MUSIC_ASSISTANT_SYSTEM_PROMPT}});
        // 注入用户画像上下文（如果有）
        if (!userContext.isEmpty()) {
            messages.append(QVariantMap{{"role", "system"}, {"content", userContext}});
        }
    }

    // 历史对话
    for (const QVariant &item : conversationHistory) {
        messages.append(item);
    }
    // 当前消息
    messages.append(QVariantMap{{"role", "user"}, {"content", userMessage}});

    sendRequest(messages, "chat");
}

void DeepSeekService::analyzeEmotion(const QString &text)
{
    if (!isAvailable()) {
        emit errorOccurred("未配置API Key");
        return;
    }

    QVariantList messages;
    messages.append(QVariantMap{{"role", "system"}, {"content",
        "你是一个情绪分析专家。分析用户文本中表达的情绪状态。\n"
        "返回JSON格式的结果：\n"
        "{\"emotion\": \"happy|sad|calm|energetic|romantic|melancholy\", "
        "\"score\": 0.0-1.0, "
        "\"description\": \"一句话描述用户的情绪状态和适合听什么类型的音乐\"}\n"
        "只返回JSON，不要其他文字。"}});

    messages.append(QVariantMap{{"role", "user"}, {"content", text}});

    sendRequest(messages, "emotion");
}

void DeepSeekService::recommendByEmotion(const QString &emotion, const QVariantList &songLibrary)
{
    if (!isAvailable()) {
        emit errorOccurred("未配置API Key");
        return;
    }

    QString songSummary = buildSongSummary(songLibrary);

    QVariantList messages;
    messages.append(QVariantMap{{"role", "system"}, {"content",
        "根据用户情绪从他们的音乐库中推荐歌曲。返回JSON：\n"
        "{\"recommendations\": [{\"title\": \"歌名\", \"artist\": \"艺术家\", \"reason\": \"推荐理由\"}]}\n"
        "只推荐音乐库中实际存在的歌曲，最多推荐8首。只返回JSON。"}});

    messages.append(QVariantMap{{"role", "user"}, {"content",
        QString("用户当前情绪：%1\n\n可用音乐库：\n%2").arg(emotion, songSummary)}});

    sendRequest(messages, "recommend_emotion");
}

void DeepSeekService::understandSearchQuery(const QString &query, const QVariantList &songLibrary)
{
    if (!isAvailable()) {
        emit errorOccurred("未配置API Key");
        return;
    }

    QString songSummary = buildSongSummary(songLibrary);

    QVariantList messages;
    messages.append(QVariantMap{{"role", "system"}, {"content",
        "理解用户的自然语言音乐搜索请求，从音乐库中找到匹配的歌曲。\n"
        "返回JSON：\n"
        "{\"interpreted_query\": \"你理解的用户意图\", "
        "\"results\": [{\"title\": \"歌名\", \"artist\": \"艺术家\", \"match_reason\": \"匹配原因\"}]}\n"
        "只返回JSON。"}});

    messages.append(QVariantMap{{"role", "user"}, {"content",
        QString("用户搜索：%1\n\n可用音乐库：\n%2").arg(query, songSummary)}});

    sendRequest(messages, "search");
}

void DeepSeekService::generateScenarioPlaylist(const QString &scenario, const QVariantList &songLibrary)
{
    if (!isAvailable()) {
        emit errorOccurred("未配置API Key");
        return;
    }

    QString songSummary = buildSongSummary(songLibrary);

    QVariantList messages;
    messages.append(QVariantMap{{"role", "system"}, {"content",
        "为指定场景生成播放列表，从用户音乐库中选择最合适的歌曲。\n"
        "返回JSON：\n"
        "{\"scenario\": \"场景名\", "
        "\"playlist\": [{\"title\": \"歌名\", \"artist\": \"艺术家\", \"reason\": \"适合该场景的原因\"}]}\n"
        "只返回JSON。"}});

    messages.append(QVariantMap{{"role", "user"}, {"content",
        QString("场景：%1\n\n可用音乐库：\n%2").arg(scenario, songSummary)}});

    sendRequest(messages, "scenario");
}

void DeepSeekService::smartRecommend(const QVariantMap &userProfile, const QVariantList &songLibrary)
{
    if (!isAvailable()) {
        emit errorOccurred("未配置API Key");
        return;
    }

    QString songSummary = buildSongSummary(songLibrary);
    QString profileSummary = QString("播放次数最多的歌曲：%1, 偏好风格：%2")
        .arg(userProfile["topSong"].toString())
        .arg(userProfile["preferredGenre"].toString());

    QVariantList messages;
    messages.append(QVariantMap{{"role", "system"}, {"content",
        "基于用户画像和播放历史，从音乐库中推荐个性化歌曲。\n"
        "返回JSON：\n"
        "{\"profile_summary\": \"用户画像摘要\", "
        "\"recommendations\": [{\"title\": \"歌名\", \"artist\": \"艺术家\", \"reason\": \"推荐理由\", \"score\": 0.0-1.0}]}\n"
        "只返回JSON。"}});

    messages.append(QVariantMap{{"role", "user"}, {"content",
        QString("用户画像：%1\n\n可用音乐库：\n%2").arg(profileSummary, songSummary)}});

    sendRequest(messages, "smart_recommend");
}

void DeepSeekService::generateRecommendationKeywords(const QString &userContext)
{
    if (!isAvailable()) {
        emit errorOccurred("未配置API Key");
        emit recommendationKeywordsReady(QStringList());
        return;
    }

    QVariantList messages;
    messages.append(QVariantMap{{"role", "system"}, {"content",
        "你是一个音乐推荐关键词生成器。根据用户听歌数据，生成6个适合在音乐平台搜索的关键词。\n"
        "要求：\n"
        "1. 关键词必须是简短有效的搜索词：歌手名（如\"周杰伦\"）、风格词（如\"民谣\"、\"摇滚\"）、榜单名（如\"热歌榜\"）\n"
        "2. 每个关键词1-3个字，不要带空格的长组合（如不要\"华语 流行 新歌\"）\n"
        "3. 第1-2个基于用户最常听的歌手\n"
        "4. 第3-4个推荐相似风格（如用户听摇滚则推荐\"金属\"、\"朋克\"）\n"
        "5. 第5-6个覆盖热门通用类别（如\"流行\"、\"经典\"、\"新歌\"）\n"
        "6. 只返回关键词，用逗号分隔，不要其他文字，不要编号"}});
    messages.append(QVariantMap{{"role", "user"}, {"content", userContext}});

    sendRequest(messages, "rec_keywords");
}

// ========== 网络请求 ==========

void DeepSeekService::sendRequest(const QVariantList &messages, const QString &requestType,
                                   const QVariantMap &extraParams)
{
    m_isProcessing = true;
    emit processingChanged();

    QString endpoint = m_baseUrl;
    if (!endpoint.endsWith("/")) endpoint += "/";
    endpoint += "v1/chat/completions";

    QUrl url(endpoint);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", QString("Bearer %1").arg(m_apiKey).toUtf8());
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    // 2026-05-17: 对于非chat类型的请求，使用非流式模式以提高稳定性
    bool useStream = (requestType == "chat");
    QVariantMap modifiedParams = extraParams;
    if (!useStream) {
        modifiedParams["stream"] = false;
    }

    QJsonObject body = buildRequestBody(messages, modifiedParams);
    QJsonDocument doc(body);

    qDebug() << "[DeepSeek] Sending request to:" << endpoint
             << "type:" << requestType
             << "model:" << m_model
             << "stream:" << useStream;

    QNetworkReply *reply = m_networkManager->post(request, doc.toJson(QJsonDocument::Compact));

    PendingRequest pending;
    pending.requestType = requestType;
    pending.accumulatedResponse = "";
    pending.lineBuffer = "";  // 初始化行缓冲器
    m_pendingRequests[reply] = pending;

    // 超时处理
    QTimer::singleShot(30000, this, [this, reply]() {
        if (m_pendingRequests.contains(reply) && reply->isRunning()) {
            reply->abort();
            m_lastError = "请求超时(30s)";
            emit errorOccurred(m_lastError);
        }
    });

    // 只在流式模式下连接readyRead信号
    if (useStream) {
        connect(reply, &QNetworkReply::readyRead, this, &DeepSeekService::onStreamingReply);
    }

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onNetworkReply(reply);
    });
}

QJsonObject DeepSeekService::buildRequestBody(const QVariantList &messages, const QVariantMap &extraParams)
{
    QJsonObject body;
    body["model"] = m_model;
    body["stream"] = true;  // 启用流式响应

    QJsonArray msgsArray;
    for (const QVariant &msg : messages) {
        msgsArray.append(QJsonObject::fromVariantMap(msg.toMap()));
    }
    body["messages"] = msgsArray;

    body["max_tokens"] = 2048;
    body["temperature"] = 0.8;

    // 合并额外参数
    for (auto it = extraParams.begin(); it != extraParams.end(); ++it) {
        body[it.key()] = QJsonValue::fromVariant(it.value());
    }

    return body;
}

void DeepSeekService::onStreamingReply()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply || !m_pendingRequests.contains(reply)) return;

    QByteArray data = reply->readAll();
    processStreamChunk(data, m_pendingRequests[reply].requestType, reply);
}

void DeepSeekService::processStreamChunk(const QByteArray &chunk, const QString &requestType,
                                           QNetworkReply *reply)
{
    if (!m_pendingRequests.contains(reply)) return;

    // 2026-05-17: 使用行缓冲器处理跨chunk的SSE数据
    // SSE格式: "data: {json}\n\n"，但TCP可能将一行拆成两个chunk
    QString chunkStr = QString::fromUtf8(chunk);

    // 将新数据追加到行缓冲器
    m_pendingRequests[reply].lineBuffer += chunkStr;

    // 按换行符分割，处理完整的行
    QStringList lines = m_pendingRequests[reply].lineBuffer.split('\n');

    // 如果最后一个元素不以\n结尾，说明是不完整行，保留在缓冲器中
    if (!chunkStr.endsWith('\n')) {
        m_pendingRequests[reply].lineBuffer = lines.takeLast();
    } else {
        m_pendingRequests[reply].lineBuffer.clear();
    }

    for (const QString &line : lines) {
        QString trimmedLine = line.trimmed();
        if (trimmedLine.isEmpty()) continue;
        if (!trimmedLine.startsWith("data: ")) continue;

        QString jsonStr = trimmedLine.mid(6).trimmed();
        if (jsonStr == "[DONE]") {
            QString fullResponse = m_pendingRequests[reply].accumulatedResponse;
            processCompleteResponse(fullResponse, requestType, reply);
            m_pendingRequests.remove(reply);
            m_isProcessing = false;
            emit processingChanged();
            return;
        }

        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8(), &err);
        if (err.error != QJsonParseError::NoError) {
            // JSON解析失败可能是因为行被截断，跳过等下一chunk
            qDebug() << "[DeepSeek] SSE JSON parse error, skipping chunk:" << err.errorString();
            continue;
        }

        QJsonObject obj = doc.object();
        QJsonArray choices = obj["choices"].toArray();
        if (choices.isEmpty()) continue;

        QJsonObject choice = choices.first().toObject();
        // 检查是否有finish_reason
        QString finishReason = choice["finish_reason"].toString();

        QJsonObject delta = choice["delta"].toObject();
        QString content = delta["content"].toString();

        if (!content.isEmpty()) {
            m_pendingRequests[reply].accumulatedResponse += content;

            // 对于聊天类型，实时发送增量响应
            if (requestType == "chat") {
                emit chatResponse(content, false);
            }
        }

        // 如果finish_reason是stop，说明响应完成
        if (finishReason == "stop") {
            QString fullResponse = m_pendingRequests[reply].accumulatedResponse;
            processCompleteResponse(fullResponse, requestType, reply);
            m_pendingRequests.remove(reply);
            m_isProcessing = false;
            emit processingChanged();
            return;
        }
    }
}

void DeepSeekService::onNetworkReply(QNetworkReply *reply)
{
    if (!m_pendingRequests.contains(reply)) {
        reply->deleteLater();
        return;
    }

    QString requestType = m_pendingRequests[reply].requestType;
    QString accumulatedResponse = m_pendingRequests[reply].accumulatedResponse;

    if (reply->error() != QNetworkReply::NoError) {
        QString errorMsg;
        if (reply->error() == QNetworkReply::OperationCanceledError) {
            errorMsg = "请求超时";
        } else {
            QByteArray errorData = reply->readAll();
            QJsonDocument errorDoc = QJsonDocument::fromJson(errorData);
            if (!errorDoc.isNull()) {
                errorMsg = errorDoc.object()["error"].toObject()["message"].toString();
            }
            if (errorMsg.isEmpty()) {
                errorMsg = reply->errorString();
            }
        }
        m_lastError = errorMsg;
        emit errorOccurred(QString("AI请求失败: %1").arg(errorMsg));
        qDebug() << "[DeepSeek] Error:" << errorMsg;
    } else {
        // 2026-05-17: 改进的响应处理逻辑
        qDebug() << "[DeepSeek] Response received for" << requestType
                 << "accumulated empty?" << accumulatedResponse.isEmpty();
        if (!accumulatedResponse.isEmpty()) {
            // 流式响应已经处理过了，做兜底处理（防止[DONE]丢失）
            qDebug() << "[DeepSeek] Stream response already processed, length:" << accumulatedResponse.length();
            if (m_pendingRequests.contains(reply)) {
                processCompleteResponse(accumulatedResponse, requestType, reply);
            }
        } else {
            // 非流式响应（降级模式）
            QByteArray data = reply->readAll();
            qDebug() << "[DeepSeek] Non-stream response raw size:" << data.size();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            if (!doc.isNull()) {
                QJsonObject obj = doc.object();
                QJsonArray choices = obj["choices"].toArray();
                qDebug() << "[DeepSeek] Parsed JSON, choices count:" << choices.size();
                if (!choices.isEmpty()) {
                    QJsonObject choice = choices.first().toObject();
                    QString content = choice["message"].toObject()["content"].toString();
                    qDebug() << "[DeepSeek] Extracted content length:" << content.length();
                    if (!content.isEmpty()) {
                        processCompleteResponse(content, requestType, reply);
                    } else {
                        // 可能是流式响应但readyRead没触发，尝试从data中解析
                        qDebug() << "[DeepSeek] Empty content in non-stream response, trying raw parse";
                        QString rawResponse = QString::fromUtf8(data);
                        // 尝试从SSE格式中提取
                        QStringList lines = rawResponse.split('\n');
                        QString extractedContent;
                        for (const QString &line : lines) {
                            if (!line.startsWith("data: ")) continue;
                            QString jsonStr = line.mid(6).trimmed();
                            if (jsonStr == "[DONE]") break;
                            QJsonParseError err;
                            QJsonDocument sseDoc = QJsonDocument::fromJson(jsonStr.toUtf8(), &err);
                            if (err.error != QJsonParseError::NoError) continue;
                            QJsonObject sseObj = sseDoc.object();
                            QString delta = sseObj["choices"].toArray()
                                                .first().toObject()["delta"].toObject()["content"].toString();
                            extractedContent += delta;
                        }
                        if (!extractedContent.isEmpty()) {
                            qDebug() << "[DeepSeek] Extracted from SSE fallback, length:" << extractedContent.length();
                            processCompleteResponse(extractedContent, requestType, reply);
                        } else {
                            qDebug() << "[DeepSeek] All parsing attempts failed";
                            emit errorOccurred("AI返回空响应");
                        }
                    }
                } else {
                    qDebug() << "[DeepSeek] No choices in response. Full response:" << QString::fromUtf8(data).left(500);
                    emit errorOccurred("AI响应格式错误(无choices)");
                }
            } else {
                qDebug() << "[DeepSeek] Failed to parse JSON response:" << QString::fromUtf8(data).left(500);
                emit errorOccurred("AI响应解析失败");
            }
        }
    }

    m_pendingRequests.remove(reply);
    reply->deleteLater();

    m_isProcessing = !m_pendingRequests.isEmpty();
    emit processingChanged();
}

void DeepSeekService::processCompleteResponse(const QString &response, const QString &requestType,
                                                QNetworkReply *reply)
{
    qDebug() << "[DeepSeek] Complete response for" << requestType << ":" << response.left(200);

    if (requestType == "chat") {
        emit chatResponse(response, true);
    }
    else if (requestType == "emotion") {
        // 尝试解析JSON
        QJsonObject result = extractJsonFromResponse(response);
        if (!result.isEmpty()) {
            QString emotion = result["emotion"].toString("calm");
            double score = result["score"].toDouble(0.5);
            QString description = result["description"].toString("无法判断情绪");
            emit emotionAnalyzed(emotion, score, description);
        } else {
            // 无法解析JSON，直接用文本
            emit emotionAnalyzed("calm", 0.5, response.left(100));
        }
    }
    else if (requestType == "recommend_emotion" || requestType == "smart_recommend") {
        QVariantList songs = extractRecommendations(response);
        QString reason = requestType == "recommend_emotion" ?
            "基于您的情绪状态" : "基于您的音乐偏好";
        emit recommendationsReady(songs, reason);
    }
    else if (requestType == "search") {
        QVariantList results = extractSearchResults(response);
        QString interpretedQuery = "";
        QJsonObject result = extractJsonFromResponse(response);
        if (!result.isEmpty()) {
            interpretedQuery = result["interpreted_query"].toString();
        }
        emit searchResultsReady(results, interpretedQuery);
    }
    else if (requestType == "scenario") {
        QVariantList songs = extractScenarioResults(response);
        QString scenarioName = "";
        QJsonObject result = extractJsonFromResponse(response);
        if (!result.isEmpty()) {
            scenarioName = result["scenario"].toString();
        }
        emit scenarioPlaylistReady(songs, scenarioName);
    }
    else if (requestType == "rec_keywords") {
        // 解析逗号分隔的关键词
        QStringList keywords = response.split(QRegExp("[,，、\\n]"), QString::SkipEmptyParts);
        QStringList cleanKeywords;
        for (QString kw : keywords) {
            kw = kw.trimmed();
            // 过滤掉过短、过长、或非中文/非英文的无效文本
            if (kw.length() >= 2 && kw.length() <= 20) {
                cleanKeywords.append(kw);
            }
        }
        if (cleanKeywords.size() > 8) cleanKeywords = cleanKeywords.mid(0, 8);
        emit recommendationKeywordsReady(cleanKeywords);
    }
}

// ========== 响应解析辅助 ==========

QJsonObject DeepSeekService::extractJsonFromResponse(const QString &response)
{
    // 尝试直接解析
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(response.trimmed().toUtf8(), &err);
    if (err.error == QJsonParseError::NoError && doc.isObject()) {
        return doc.object();
    }

    // 尝试从Markdown代码块中提取
    QRegularExpression jsonBlockRegex("```(?:json)?\\s*\\n([\\s\\S]*?)\\n```");
    QRegularExpressionMatch match = jsonBlockRegex.match(response);
    if (match.hasMatch()) {
        doc = QJsonDocument::fromJson(match.captured(1).trimmed().toUtf8(), &err);
        if (err.error == QJsonParseError::NoError && doc.isObject()) {
            return doc.object();
        }
    }

    // 尝试找到第一个 { 和最后一个 }
    int start = response.indexOf('{');
    int end = response.lastIndexOf('}');
    if (start >= 0 && end > start) {
        QString jsonStr = response.mid(start, end - start + 1);
        doc = QJsonDocument::fromJson(jsonStr.toUtf8(), &err);
        if (err.error == QJsonParseError::NoError && doc.isObject()) {
            return doc.object();
        }
    }

    return QJsonObject();
}

QVariantList DeepSeekService::extractRecommendations(const QString &response)
{
    QVariantList songs;
    QJsonObject result = extractJsonFromResponse(response);
    if (result.isEmpty()) return songs;

    QJsonArray recs = result["recommendations"].toArray();
    for (const QJsonValue &val : recs) {
        QJsonObject obj = val.toObject();
        QVariantMap song;
        song["title"] = obj["title"].toString();
        song["artist"] = obj["artist"].toString();
        song["reason"] = obj["reason"].toString();
        song["score"] = obj["score"].toDouble(0.8);
        songs.append(song);
    }
    return songs;
}

QVariantList DeepSeekService::extractSearchResults(const QString &response)
{
    QVariantList results;
    QJsonObject result = extractJsonFromResponse(response);
    if (result.isEmpty()) return results;

    QJsonArray arr = result["results"].toArray();
    for (const QJsonValue &val : arr) {
        QJsonObject obj = val.toObject();
        QVariantMap item;
        item["title"] = obj["title"].toString();
        item["artist"] = obj["artist"].toString();
        item["matchReason"] = obj["match_reason"].toString();
        results.append(item);
    }
    return results;
}

QVariantList DeepSeekService::extractScenarioResults(const QString &response)
{
    QVariantList songs;
    QJsonObject result = extractJsonFromResponse(response);
    if (result.isEmpty()) return songs;

    QJsonArray arr = result["playlist"].toArray();
    for (const QJsonValue &val : arr) {
        QJsonObject obj = val.toObject();
        QVariantMap song;
        song["title"] = obj["title"].toString();
        song["artist"] = obj["artist"].toString();
        song["reason"] = obj["reason"].toString();
        songs.append(song);
    }
    return songs;
}

QString DeepSeekService::buildSongSummary(const QVariantList &songLibrary, int maxSongs)
{
    if (songLibrary.isEmpty()) return "（音乐库为空）";

    QString summary;
    int count = qMin(songLibrary.size(), maxSongs);
    for (int i = 0; i < count; ++i) {
        QVariantMap song = songLibrary[i].toMap();
        summary += QString("%1. %2 - %3\n")
            .arg(i + 1)
            .arg(song["title"].toString())
            .arg(song["artist"].toString());
    }
    if (songLibrary.size() > maxSongs) {
        summary += QString("... 还有 %1 首\n").arg(songLibrary.size() - maxSongs);
    }
    return summary;
}
