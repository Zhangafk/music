#include "NLPEngine.h"
#include "EmotionAnalyzer.h"
#include <QDebug>
#include <QRegularExpression>
#include <QDateTime>

NLPEngine::NLPEngine(QObject *parent)
    : QObject(parent)
{
    initializePatterns();
}

NLPEngine::~NLPEngine()
{
}

void NLPEngine::initializePatterns()
{
    m_intentPatterns[PlayMusic] = QStringList {
        "播放", "放一首", "我想听", "来一首", "播放音乐", "play", "放歌"
    };
    
    m_intentPatterns[PlayEmotion] = QStringList {
        "心情", "情绪", "感觉", "难过时", "开心时", "伤心时",
        "适合.*心情", "符合.*心情", "匹配.*情绪"
    };
    
    m_intentPatterns[PlayScenario] = QStringList {
        "工作", "学习", "运动", "健身", "睡眠", "睡觉", "驾驶", "开车",
        "聚会", "派对", "放松", "休闲", "励志", "激励",
        "下雨天", "晴天", "夜晚", "早晨"
    };
    
    m_intentPatterns[PlayArtist] = QStringList {
        ".*的歌", "唱的", "歌手", "乐队", "artist"
    };
    
    m_intentPatterns[PlayGenre] = QStringList {
        "流行", "摇滚", "古典", "爵士", "电子", "民谣", "说唱",
        "嘻哈", "金属", "蓝调", "乡村", "R&B", "风格"
    };
    
    m_intentPatterns[SearchMusic] = QStringList {
        "搜索", "查找", "找一找", "有没有", "search", "find"
    };
    
    m_intentPatterns[RecommendMusic] = QStringList {
        "推荐", "建议", "有什么好听的", "推荐几首", "recommend",
        "给我推荐", "随便放", "不知道听什么"
    };
    
    m_intentPatterns[ControlPlayer] = QStringList {
        "暂停", "停止", "下一首", "上一首", "切歌", "调大音量",
        "调小音量", "静音", "pause", "stop", "next", "previous"
    };
    
    m_intentPatterns[Greeting] = QStringList {
        "你好", "嗨", "hello", "hi", "早上好", "晚上好", "在吗"
    };
    
    m_intentDescriptions[Unknown] = "无法识别的意图";
    m_intentDescriptions[PlayMusic] = "播放音乐";
    m_intentDescriptions[PlayEmotion] = "按情绪播放";
    m_intentDescriptions[PlayScenario] = "按场景播放";
    m_intentDescriptions[PlayArtist] = "按歌手播放";
    m_intentDescriptions[PlayGenre] = "按风格播放";
    m_intentDescriptions[SearchMusic] = "搜索音乐";
    m_intentDescriptions[RecommendMusic] = "推荐音乐";
    m_intentDescriptions[ControlPlayer] = "控制播放器";
    m_intentDescriptions[Greeting] = "问候";
}

QString NLPEngine::preprocessText(const QString &text)
{
    QString result = text.trimmed();
    result = result.simplified();
    
    result.remove(QRegularExpression("[\\?\\!\\.,;:\\\"\\'\\(\\)\\[\\]\\{\\}]"));
    
    return result.toLower();
}

bool NLPEngine::containsKeyword(const QString &text, const QStringList &keywords)
{
    for (const QString &keyword : keywords) {
        QRegularExpression regex(keyword, QRegularExpression::CaseInsensitiveOption);
        if (regex.match(text).hasMatch()) {
            return true;
        }
    }
    return false;
}

NLPEngine::Intent NLPEngine::detectIntent(const QString &query)
{
    QString processedQuery = preprocessText(query);
    
    if (containsKeyword(processedQuery, m_intentPatterns[Greeting])) {
        return Greeting;
    }
    
    if (containsKeyword(processedQuery, m_intentPatterns[ControlPlayer])) {
        return ControlPlayer;
    }
    
    if (containsKeyword(processedQuery, m_intentPatterns[RecommendMusic])) {
        return RecommendMusic;
    }
    
    if (containsKeyword(processedQuery, m_intentPatterns[SearchMusic])) {
        return SearchMusic;
    }
    
    if (containsKeyword(processedQuery, m_intentPatterns[PlayEmotion])) {
        return PlayEmotion;
    }
    
    if (containsKeyword(processedQuery, m_intentPatterns[PlayScenario])) {
        return PlayScenario;
    }
    
    if (containsKeyword(processedQuery, m_intentPatterns[PlayGenre])) {
        return PlayGenre;
    }
    
    if (containsKeyword(processedQuery, m_intentPatterns[PlayArtist])) {
        return PlayArtist;
    }
    
    if (containsKeyword(processedQuery, m_intentPatterns[PlayMusic])) {
        return PlayMusic;
    }
    
    return Unknown;
}

QStringList NLPEngine::extractKeywords(const QString &query)
{
    QStringList keywords;
    QRegularExpression wordRegex("\\S+");
    QRegularExpressionMatchIterator it = wordRegex.globalMatch(query);
    
    while (it.hasNext()) {
        keywords.append(it.next().captured());
    }
    
    return keywords;
}

QVariantMap NLPEngine::parseQuery(const QString &query)
{
    qDebug() << "[NLP] 解析查询:" << query;
    
    QVariantMap result;
    Intent intent = detectIntent(query);
    
    result["originalQuery"] = query;
    result["intent"] = intent;
    result["intentName"] = getIntentName(intent);
    result["intentDescription"] = getIntentDescription(intent);
    result["timestamp"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    
    switch (intent) {
        case Greeting:
            result["response"] = "你好！我是你的AI音乐助手，可以帮你：\n• 按心情推荐音乐\n• 生成场景播放列表\n• 搜索歌曲和歌手\n• 控制播放器\n\n试试说：\"放一首适合工作时的音乐\"";
            break;
            
        case PlayMusic:
            result["songTitle"] = extractSongTitle(query);
            result["artistName"] = extractArtistName(query);
            result["response"] = QString("正在为你播放: %1").arg(
                result["songTitle"].toString().isEmpty() ? "音乐" : result["songTitle"].toString()
            );
            break;
            
        case PlayEmotion:
            result["emotionIndex"] = extractEmotionFromQuery(query);
            result["response"] = "正在分析你的情绪，为你匹配合适的音乐...";
            break;
            
        case PlayScenario:
            result["scenario"] = extractScenario(query);
            result["response"] = QString("正在生成%1场景播放列表...").arg(result["scenario"].toString());
            break;
            
        case PlayArtist:
            result["artistName"] = extractArtistName(query);
            result["response"] = QString("正在搜索%1的音乐...").arg(result["artistName"].toString());
            break;
            
        case PlayGenre:
            result["genre"] = extractGenre(query);
            result["response"] = QString("正在为你播放%1风格的音乐...").arg(result["genre"].toString());
            break;
            
        case RecommendMusic:
            result["response"] = "正在根据你的喜好生成个性化推荐...";
            break;
            
        case ControlPlayer:
            result["command"] = preprocessText(query);
            result["response"] = "已执行控制命令";
            break;
            
        default:
            result["response"] = "抱歉，我没有理解你的意思。可以试试：\n• \"推荐一些好听的歌\"\n• \"放一首适合运动的歌\"\n• \"搜索周杰伦的歌\"";
            break;
    }
    
    qDebug() << "[NLP] 识别意图:" << result["intentName"].toString();
    return result;
}

QString NLPEngine::extractArtistName(const QString &query)
{
    QRegularExpression artistPattern("(?:听|播放|放|搜索|找).*?([\\u4e00-\\u9fa5a-zA-Z]{2,10})(?:的歌|唱的|演唱)");
    QRegularExpressionMatch match = artistPattern.match(query);
    
    if (match.hasMatch()) {
        return match.captured(1);
    }
    
    QStringList commonArtists = {"周杰伦", "林俊杰", "陈奕迅", "邓紫棋", "薛之谦", 
                                  "Taylor Swift", "Ed Sheeran", "Adele"};
    for (const QString &artist : commonArtists) {
        if (query.contains(artist, Qt::CaseInsensitive)) {
            return artist;
        }
    }
    
    return "";
}

QString NLPEngine::extractSongTitle(const QString &query)
{
    QRegularExpression songPattern("(?:播放|放|想听|来一首)(.*?)(?:的|吧|$)");
    QRegularExpressionMatch match = songPattern.match(query);
    
    if (match.hasMatch()) {
        QString title = match.captured(1).trimmed();
        if (!title.isEmpty() && title.length() <= 30) {
            return title;
        }
    }
    
    return "";
}

QString NLPEngine::extractGenre(const QString &query)
{
    QMap<QString, QStringList> genreMap;
    genreMap["流行"] = QStringList {"流行", "pop"};
    genreMap["摇滚"] = QStringList {"摇滚", "rock"};
    genreMap["古典"] = QStringList {"古典", "classical"};
    genreMap["爵士"] = QStringList {"爵士", "jazz"};
    genreMap["电子"] = QStringList {"电子", "electronic", "EDM"};
    genreMap["民谣"] = QStringList {"民谣", "folk"};
    genreMap["说唱"] = QStringList {"说唱", "rap", "嘻哈", "hiphop"};
    genreMap["重金属"] = QStringList {"重金属", "metal"};
    genreMap["蓝调"] = QStringList {"蓝调", "blues"};
    genreMap["乡村"] = QStringList {"乡村", "country"};
    
    QMapIterator<QString, QStringList> it(genreMap);
    while (it.hasNext()) {
        it.next();
        for (const QString &keyword : it.value()) {
            if (query.contains(keyword, Qt::CaseInsensitive)) {
                return it.key();
            }
        }
    }
    
    return "";
}

int NLPEngine::extractEmotionFromQuery(const QString &query)
{
    QString lowerQuery = query.toLower();
    
    if (lowerQuery.contains("开心") || lowerQuery.contains("快乐") || 
        lowerQuery.contains("高兴") || lowerQuery.contains("happy")) {
        return EmotionAnalyzer::Happy;
    } else if (lowerQuery.contains("悲伤") || lowerQuery.contains("难过") || 
               lowerQuery.contains("伤心") || lowerQuery.contains("sad")) {
        return EmotionAnalyzer::Sad;
    } else if (lowerQuery.contains("平静") || lowerQuery.contains("安静") || 
               lowerQuery.contains("relax") || lowerQuery.contains("calm")) {
        return EmotionAnalyzer::Calm;
    } else if (lowerQuery.contains("激情") || lowerQuery.contains("热血") || 
               lowerQuery.contains("励志") || lowerQuery.contains("energetic")) {
        return EmotionAnalyzer::Energetic;
    } else if (lowerQuery.contains("浪漫") || lowerQuery.contains("温柔") || 
               lowerQuery.contains("爱情") || lowerQuery.contains("romantic")) {
        return EmotionAnalyzer::Romantic;
    }
    
    return -1;
}

QString NLPEngine::extractScenario(const QString &query)
{
    QString lowerQuery = query.toLower();
    
    if (lowerQuery.contains("工作") || lowerQuery.contains("学习") || lowerQuery.contains("办公")) {
        return "专注工作";
    } else if (lowerQuery.contains("运动") || lowerQuery.contains("健身") || lowerQuery.contains("跑步")) {
        return "运动健身";
    } else if (lowerQuery.contains("睡眠") || lowerQuery.contains("睡觉") || lowerQuery.contains("失眠")) {
        return "助眠放松";
    } else if (lowerQuery.contains("驾驶") || lowerQuery.contains("开车") || lowerQuery.contains("开车")) {
        return "驾驶出行";
    } else if (lowerQuery.contains("聚会") || lowerQuery.contains("派对") || lowerQuery.contains("party")) {
        return "聚会派对";
    } else if (lowerQuery.contains("放松") || lowerQuery.contains("休息") || lowerQuery.contains("休闲")) {
        return "休闲放松";
    } else if (lowerQuery.contains("励志") || lowerQuery.contains("激励") || lowerQuery.contains("奋斗")) {
        return "励志激昂";
    } else if (lowerQuery.contains("下雨天") || lowerQuery.contains("雨天") || lowerQuery.contains("阴天")) {
        return "助眠放松";
    } else if (lowerQuery.contains("晴天") || lowerQuery.contains("阳光")) {
        return "运动健身";
    } else if (lowerQuery.contains("深夜") || lowerQuery.contains("夜晚")) {
        return "助眠放松";
    } else if (lowerQuery.contains("早晨") || lowerQuery.contains("早上")) {
        return "励志激昂";
    }
    
    return "休闲放松";
}

bool NLPEngine::isMusicRequest(const QString &query)
{
    Intent intent = detectIntent(query);
    return intent != Unknown && intent != Greeting;
}

QString NLPEngine::getIntentName(Intent intent)
{
    switch (intent) {
        case Unknown: return "Unknown";
        case PlayMusic: return "PlayMusic";
        case PlayEmotion: return "PlayEmotion";
        case PlayScenario: return "PlayScenario";
        case PlayArtist: return "PlayArtist";
        case PlayGenre: return "PlayGenre";
        case SearchMusic: return "SearchMusic";
        case RecommendMusic: return "RecommendMusic";
        case ControlPlayer: return "ControlPlayer";
        case Greeting: return "Greeting";
        default: return "Unknown";
    }
}

QString NLPEngine::getIntentDescription(Intent intent)
{
    return m_intentDescriptions.value(intent, "未知意图");
}

QVariantMap NLPEngine::generateResponse(const QVariantMap &parsedResult)
{
    QVariantMap response;
    response["success"] = parsedResult["intent"].toInt() != NLPEngine::Unknown;
    response["message"] = parsedResult["response"].toString();
    response["parsedData"] = parsedResult;
    response["suggestions"] = QStringList {
        "Try saying: \"Recommend some motivational songs\"",
        "Or: \"Play a song suitable for rainy days\"",
        "Or: \"Search for Jay Chou's latest songs\""
    };
    return response;
}

// ========== Hybrid Mode Implementation ==========

bool NLPEngine::useCloudEnhancement() const
{
    return m_useCloudEnhancement;
}

void NLPEngine::setUseCloudEnhancement(bool enabled)
{
    m_useCloudEnhancement = enabled;
    emit configChanged();
}

double NLPEngine::localConfidenceThreshold() const
{
    return m_localConfidenceThreshold;
}

void NLPEngine::setLocalConfidenceThreshold(double threshold)
{
    m_localConfidenceThreshold = qBound(0.0, threshold, 1.0);
    emit configChanged();
}

void NLPEngine::setCloudService(CloudAIService *service)
{
    m_cloudService = service;
}

double NLPEngine::calculateLocalConfidence(const QVariantMap &result)
{
    Intent intent = static_cast<Intent>(result["intent"].toInt());
    
    switch (intent) {
        case PlayMusic: return 0.85;  // High confidence intent
        case Greeting: return 0.95;
        case ControlPlayer: return 0.90;
        case RecommendMusic: return 0.70;  // Lower, may need cloud clarification
        case PlayEmotion: return 0.75;
        case PlayScenario: return 0.78;
        case PlayArtist: return 0.82;
        case PlayGenre: return 0.80;
        case SearchMusic: return 0.77;
        default: return 0.65;
    }
}

QVariantMap NLPEngine::parseQueryHybrid(const QString &query)
{
    qDebug() << "[NLP-Hybrid] Processing query:" << query;
    
    // Step 1: Use local engine first (<10ms)
    QVariantMap localResult = parseQuery(query);
    Intent localIntent = static_cast<Intent>(localResult["intent"].toInt());
    double localConfidence = calculateLocalConfidence(localResult);
    
    localResult["confidence"] = localConfidence;
    localResult["source"] = "local";
    
    // Step 2: Determine if cloud enhancement is needed
    bool needsCloud = m_useCloudEnhancement && 
                      m_cloudService && 
                      m_cloudService->isAvailable() &&
                      localConfidence < m_localConfidenceThreshold;
    
    if (needsCloud) {
        qDebug() << "[NLP-Hybrid] Local confidence low (" 
                 << QString::number(localConfidence, 'f', 2) 
                 << "), calling cloud API...";
        
        // Step 3: Call cloud API (async, <2s)
        QVariantMap cloudResult = m_cloudService->analyzeIntent(query);
        
        if (!cloudResult.contains("error") && !cloudResult.contains("fallback")) {
            // Merge local and cloud results
            localResult["cloudIntent"] = cloudResult.value("intent");
            localResult["cloudEntities"] = cloudResult.value("entities");
            localResult["source"] = "hybrid";
            
            double cloudConfidence = cloudResult.value("confidence", 0.8).toDouble();
            localResult["confidence"] = qMax(localConfidence, cloudConfidence);
            
            qDebug() << "[NLP-Hybrid] Cloud result merged, final confidence:" 
                     << QString::number(localResult["confidence"].toDouble(), 'f', 2);
        } else {
            qDebug() << "[NLP-Hybrid] Cloud request failed, using local result only";
        }
    } else {
        if (!m_useCloudEnhancement) {
            qDebug() << "[NLP-Hybrid] Cloud enhancement disabled";
        } else if (!m_cloudService || !m_cloudService->isAvailable()) {
            qDebug() << "[NLP-Hybrid] Cloud service unavailable";
        } else {
            QString thresholdStatus = (localConfidence >= m_localConfidenceThreshold) ? 
                                     ">=" : "<";
            qDebug() << "[NLP-Hybrid] Local confidence sufficient (" 
                     << QString::number(localConfidence, 'f', 2) 
                     << thresholdStatus << " threshold)";
        }
    }
    
    return localResult;
}
