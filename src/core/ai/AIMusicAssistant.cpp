#include "AIMusicAssistant.h"
#include <QDebug>
#include <QDateTime>

AIMusicAssistant::AIMusicAssistant(QObject *parent)
    : QObject(parent)
    , m_isActive(true)
    , m_currentEmotionIndex(-1)
{
    qDebug() << "[AI助手] 初始化AI音乐助手系统...";
    
    m_emotionAnalyzer = new EmotionAnalyzer(this);
    m_scenarioManager = new ScenarioManager(this);
    m_nlpEngine = new NLPEngine(this);
    m_personalizationEngine = new PersonalizationEngine(this);
    
    initializeConnections();
    
    qDebug() << "[AI助手] ✅ 所有AI模块初始化完成";
}

AIMusicAssistant::~AIMusicAssistant()
{
    qDebug() << "[AI助手] AI音乐助手系统已销毁";
}

void AIMusicAssistant::initializeConnections()
{
    connect(m_personalizationEngine, &PersonalizationEngine::profileUpdated,
            this, [this]() {
        m_userProfile = m_personalizationEngine->getUserProfile();
        emit profileUpdated();
    });
    
    connect(m_personalizationEngine, &PersonalizationEngine::preferenceLearned,
            this, [](const QString &genre, double score) {
        qDebug() << "[AI助手] 学习到新偏好:" << genre << "得分:" << score;
    });
}

bool AIMusicAssistant::isActive() const
{
    return m_isActive;
}

QString AIMusicAssistant::currentEmotion() const
{
    return m_currentEmotion;
}

int AIMusicAssistant::currentEmotionIndex() const
{
    return m_currentEmotionIndex;
}

QVariantList AIMusicAssistant::emotionPlaylist() const
{
    return m_emotionPlaylist;
}

QVariantList AIMusicAssistant::scenarioPlaylist() const
{
    return m_scenarioPlaylist;
}

QVariantList AIMusicAssistant::nlpResults() const
{
    return m_nlpResults;
}

QVariantMap AIMusicAssistant::lastResponse() const
{
    return m_lastResponse;
}

QVariantMap AIMusicAssistant::userProfile() const
{
    return m_userProfile;
}

void AIMusicAssistant::playMusicForEmotion(int emotionIndex)
{
    qDebug() << "[AI助手] 按情绪播放音乐，情绪索引:" << emotionIndex;
    
    if (emotionIndex < 0 || emotionIndex > 4) {
        emit errorOccurred("无效的情绪索引");
        return;
    }
    
    EmotionAnalyzer::Emotion emotion = static_cast<EmotionAnalyzer::Emotion>(emotionIndex);
    m_currentEmotion = m_emotionAnalyzer->getEmotionNameCN(emotion);
    m_currentEmotionIndex = emotionIndex;
    
    emit emotionChanged(emotionIndex, m_currentEmotion);
    emit statusChanged();
    
    qDebug() << "[AI助手] 已设置当前情绪为:" << m_currentEmotion;
}

QVariantList AIMusicAssistant::getEmotionPlaylist(int emotionIndex, const QVariantList &allSongs)
{
    qDebug() << "[AI助手] 生成情绪播放列表，情绪索引:" << emotionIndex;
    
    if (emotionIndex < 0 || emotionIndex > 4) {
        emit errorOccurred("无效的情绪索引");
        return QVariantList();
    }
    
    EmotionAnalyzer::Emotion emotion = static_cast<EmotionAnalyzer::Emotion>(emotionIndex);
    m_emotionPlaylist = filterSongsByEmotion(emotion, allSongs);
    
    QString playlistTitle = QString("%1风格歌曲").arg(m_emotionAnalyzer->getEmotionNameCN(emotion));
    emit playlistGenerated(playlistTitle, m_emotionPlaylist.size());
    
    return m_emotionPlaylist;
}

QVariantList AIMusicAssistant::filterSongsByEmotion(EmotionAnalyzer::Emotion emotion, const QVariantList &allSongs)
{
    if (allSongs.isEmpty()) {
        qDebug() << "[AI助手] ⚠️ 歌曲列表为空，返回空列表";
        return QVariantList();
    }
    
    QStringList emotionKeywords = m_emotionAnalyzer->getEmotionKeywords(emotion);
    QVariantList filteredSongs;
    
    for (const QVariant &songVar : allSongs) {
        QVariantMap song = songVar.toMap();
        
        QString title = song["title"].toString().toLower();
        QString artist = song["artist"].toString().toLower();
        QString album = song["album"].toString().toLower();
        
        double matchScore = 0.0;
        for (const QString &keyword : emotionKeywords) {
            if (title.contains(keyword, Qt::CaseInsensitive)) {
                matchScore += 2.0;
            }
            if (artist.contains(keyword, Qt::CaseInsensitive)) {
                matchScore += 1.5;
            }
            if (album.contains(keyword, Qt::CaseInsensitive)) {
                matchScore += 1.0;
            }
        }
        
        if (matchScore > 2.0) {
            song["emotionMatchScore"] = matchScore;
            song["matchedEmotion"] = m_emotionAnalyzer->getEmotionNameCN(emotion);
            filteredSongs.append(song);
        }
    }
    
    if (filteredSongs.isEmpty()) {
        qDebug() << "[AI助手] 未找到完全匹配的歌曲，使用混合推荐";
        int count = qMin(15, allSongs.size());
        for (int i = 0; i < count; ++i) {
            QVariantMap song = allSongs[i].toMap();
            song["emotionMatchScore"] = 50.0 + (qrand() % 30);
            song["matchedEmotion"] = m_emotionAnalyzer->getEmotionNameCN(emotion);
            filteredSongs.append(song);
        }
    } else {
        std::sort(filteredSongs.begin(), filteredSongs.end(),
                  [](const QVariant &a, const QVariant &b) {
                      return a.toMap()["emotionMatchScore"].toDouble() > 
                             b.toMap()["emotionMatchScore"].toDouble();
                  });
    }
    
    qDebug() << "[AI助手] 筛选出" << filteredSongs.size() << "首匹配" 
             << m_emotionAnalyzer->getEmotionNameCN(emotion) << "情绪的歌曲";
    
    return filteredSongs;
}

void AIMusicAssistant::analyzeCurrentSongEmotion(const QString &lyrics)
{
    qDebug() << "[AI助手] 分析当前歌曲情绪...";
    
    EmotionAnalyzer::Emotion emotion = m_emotionAnalyzer->analyzeLyrics(lyrics);
    int confidence = m_emotionAnalyzer->getConfidence();
    
    m_currentEmotion = m_emotionAnalyzer->getEmotionNameCN(emotion);
    m_currentEmotionIndex = static_cast<int>(emotion);
    
    emit emotionAnalysisComplete(m_currentEmotionIndex, m_currentEmotion, confidence);
    emit emotionChanged(m_currentEmotionIndex, m_currentEmotion);
    
    qDebug() << "[AI助手] 情绪分析完成:" << m_currentEmotion << "置信度:" << confidence << "%";
}

QVariantList AIMusicAssistant::generateScenarioPlaylist(const QString &scenarioName, const QVariantList &allSongs)
{
    qDebug() << "[AI助手] 生成场景播放列表:" << scenarioName;
    
    m_scenarioPlaylist = m_scenarioManager->generatePlaylistByName(scenarioName, allSongs);
    
    emit playlistGenerated(scenarioName, m_scenarioPlaylist.size());
    
    return m_scenarioPlaylist;
}

QVariantList AIMusicAssistant::getAllScenarios()
{
    return m_scenarioManager->getAllScenarios();
}

QVariantMap AIMusicAssistant::getScenarioDetails(const QString &scenarioName)
{
    Q_UNUSED(scenarioName);
    return QVariantMap();
}

QVariantMap AIMusicAssistant::processNaturalLanguageQuery(const QString &query)
{
    qDebug() << "[AI助手] 处理自然语言查询:" << query;
    
    QVariantMap parsedResult = m_nlpEngine->parseQuery(query);
    m_lastResponse = m_nlpEngine->generateResponse(parsedResult);
    
    emit responseReady(m_lastResponse);
    
    return m_lastResponse;
}

QVariantList AIMusicAssistant::searchByNaturalLanguage(const QString &query, const QVariantList &allSongs)
{
    qDebug() << "[AI助手] NLP搜索:" << query;
    
    QVariantMap parsedResult = m_nlpEngine->parseQuery(query);
    int intent = parsedResult["intent"].toInt();
    
    m_nlpResults.clear();
    
    switch (intent) {
        case NLPEngine::PlayScenario: {
            QString scenario = parsedResult["scenario"].toString();
            m_nlpResults = generateScenarioPlaylist(scenario, allSongs);
            break;
        }
        case NLPEngine::PlayEmotion: {
            int emotionIdx = parsedResult["emotionIndex"].toInt();
            if (emotionIdx >= 0) {
                m_nlpResults = getEmotionPlaylist(emotionIdx, allSongs);
            }
            break;
        }
        case NLPEngine::RecommendMusic: {
            m_nlpResults = getPersonalizedRecommendations(allSongs);
            break;
        }
        case NLPEngine::PlayArtist: {
            QString artist = parsedResult["artistName"].toString();
            for (const QVariant &songVar : allSongs) {
                QVariantMap song = songVar.toMap();
                if (song["artist"].toString().contains(artist, Qt::CaseInsensitive)) {
                    m_nlpResults.append(song);
                }
            }
            break;
        }
        default:
            qDebug() << "[AI助手] 未处理的意图类型:" << intent;
            break;
    }
    
    m_lastResponse = parsedResult;
    emit searchResultsReady(m_nlpResults);
    emit responseReady(m_lastResponse);
    
    return m_nlpResults;
}

QVariantList AIMusicAssistant::getPersonalizedRecommendations(const QVariantList &allSongs, int limit)
{
    qDebug() << "[AI助手] 生成个性化推荐...";
    
    QVariantList recommendations = m_personalizationEngine->getPersonalizedRecommendations(allSongs, limit);
    
    emit playlistGenerated("个性化推荐", recommendations.size());
    
    return recommendations;
}

void AIMusicAssistant::recordUserAction(const QString &actionType, const QVariantMap &data)
{
    qDebug() << "[AI助手] 记录用户行为:" << actionType;
    
    if (actionType == "play") {
        m_personalizationEngine->recordPlayEvent(data);
    } else if (actionType == "favorite") {
        bool isFavorited = data.value("isFavorited", true).toBool();
        m_personalizationEngine->recordFavoriteEvent(data, isFavorited);
    } else if (actionType == "skip") {
        m_personalizationEngine->recordSkipEvent(data);
    } else if (actionType == "search") {
        QString query = data["query"].toString();
        QVariantList results = data["results"].toList();
        m_personalizationEngine->recordSearchEvent(query, results);
    }
}

QVariantMap AIMusicAssistant::getEmotionDetails(int emotionIndex)
{
    if (emotionIndex < 0 || emotionIndex > 4) {
        return QVariantMap();
    }
    
    EmotionAnalyzer::Emotion emotion = static_cast<EmotionAnalyzer::Emotion>(emotionIndex);
    return m_emotionAnalyzer->getEmotionDetails(emotion);
}

QVariantList AIMusicAssistant::getAllEmotions()
{
    QVariantList emotions;
    
    for (int i = EmotionAnalyzer::Happy; i <= EmotionAnalyzer::Romantic; ++i) {
        EmotionAnalyzer::Emotion e = static_cast<EmotionAnalyzer::Emotion>(i);
        emotions.append(m_emotionAnalyzer->getEmotionDetails(e));
    }
    
    return emotions;
}

QString AIMusicAssistant::getAIResponse(const QString &userMessage)
{
    qDebug() << "[AI助手] 用户消息:" << userMessage;
    
    QVariantMap response = processNaturalLanguageQuery(userMessage);
    
    return response["message"].toString();
}
