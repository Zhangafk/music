#include "BehaviorAnalyzer.h"
#include "BehaviorTracker.h"
#include "DeepSeekService.h"
#include "OnlineMusicService.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTimer>

BehaviorAnalyzer::BehaviorAnalyzer(QObject *parent)
    : QObject(parent)
    , m_analysisTimer(new QTimer(this))
{
    m_analysisTimer->setSingleShot(true);
    connect(m_analysisTimer, &QTimer::timeout, this, [this]() {
        if (!m_analysisDone) {
            qDebug() << "[Analyzer] DeepSeek analysis timeout, using local keywords";
            m_analysisDone = true;
            doSearchWithKeywords();
        }
    });
}

void BehaviorAnalyzer::setTracker(BehaviorTracker *tracker)
{
    m_tracker = tracker;
    if (m_tracker) {
        connect(m_tracker, &BehaviorTracker::statsUpdated, this, [this]() {
            refreshProfile();
            emit hasDataChanged();
        });

        connect(m_tracker, &BehaviorTracker::milestoneReached, this, [this](int total) {
            Q_UNUSED(total)
            QTimer::singleShot(2000, this, &BehaviorAnalyzer::analyzeAndRecommend);
        });
    }
}

void BehaviorAnalyzer::setDeepSeek(DeepSeekService *ds)
{
    m_deepSeek = ds;
}

void BehaviorAnalyzer::setOnlineMusic(OnlineMusicService *om)
{
    m_onlineMusic = om;
    if (m_onlineMusic) {
        connect(m_onlineMusic, &OnlineMusicService::searchWithDetailsCompleted,
                this, [this](const QVariantList &songs) {
            for (const QVariant &s : songs) {
                QVariantMap song = s.toMap();
                if (!song["title"].toString().isEmpty()) {
                    m_recommendations.append(song);
                }
            }
            m_pendingSearches--;
            if (m_pendingSearches <= 0) {
                m_pendingSearches = 0;
                emit recommendationsChanged();
                emit recommendationsReady(m_recommendations);
                m_isAnalyzing = false;
                emit analyzingChanged();
            }
        });
        connect(m_onlineMusic, &OnlineMusicService::searchFailed, this, [this](const QString &) {
            m_pendingSearches--;
            if (m_pendingSearches <= 0) {
                m_pendingSearches = 0;
                emit recommendationsChanged();
                emit recommendationsReady(m_recommendations);
                m_isAnalyzing = false;
                emit analyzingChanged();
            }
        });
    }
}

void BehaviorAnalyzer::analyzeAndRecommend()
{
    if (m_isAnalyzing) return;

    m_isAnalyzing = true;
    emit analyzingChanged();
    m_recommendations.clear();
    m_searchKeywords.clear();
    m_analysisDone = false;
    m_analysisKeywords.clear();

    QVariantMap stats;
    if (m_tracker) stats = m_tracker->getStats();

    if (!m_tracker || stats["totalPlays"].toInt() < 3) {
        qDebug() << "[Analyzer] Insufficient data, using default music search";
        m_userProfile = stats;
        emit userProfileChanged();
        searchForRecommendations();
        return;
    }

    m_userProfile = stats;
    emit userProfileChanged();

    if (m_deepSeek && m_deepSeek->isAvailable()) {
        QString summary = generateBehaviorSummary();
        // 使用行为分析专用提示词覆盖默认系统提示词
        m_deepSeek->chat(summary, QVariantList(), DeepSeekService::BEHAVIOR_ANALYSIS_PROMPT, true);
        connect(m_deepSeek, &DeepSeekService::chatResponse,
                this, &BehaviorAnalyzer::onDeepSeekAnalysisComplete,
                Qt::UniqueConnection);

        // 5秒超时，超时后使用本地关键词
        m_analysisTimer->start(5000);
    } else {
        searchForRecommendations();
    }
}

void BehaviorAnalyzer::onDeepSeekAnalysisComplete(const QString &analysis)
{
    disconnect(m_deepSeek, &DeepSeekService::chatResponse,
               this, &BehaviorAnalyzer::onDeepSeekAnalysisComplete);
    m_analysisTimer->stop();

    qDebug() << "[Analyzer] DeepSeek analysis received:" << analysis.left(300);

    // 解析AI分析结果，提取关键词
    m_analysisKeywords = parseAnalysisResult(analysis);
    m_analysisDone = true;

    emit analysisComplete(analysis);

    // 用AI分析的关键词进行搜索
    doSearchWithKeywords();
}

// onRecommendationSearchDone - kept for moc compatibility, actual logic handled by lambda in setOnlineMusic
void BehaviorAnalyzer::onRecommendationSearchDone(const QString &keyword, const QString &openStr)
{
    Q_UNUSED(keyword)
    Q_UNUSED(openStr)
    // This slot is no longer connected - lambda in setOnlineMusic handles search completion
}

void BehaviorAnalyzer::doSearchWithKeywords()
{
    QStringList keywords;
    if (!m_analysisKeywords.isEmpty()) {
        keywords = m_analysisKeywords;
        qDebug() << "[Analyzer] Using AI-generated keywords:" << keywords;
    } else {
        keywords = generateSearchKeywords();
        qDebug() << "[Analyzer] Using local keywords:" << keywords;
    }
    searchForRecommendations(keywords);
}

// onRecommendationSearchDone is no longer used - lambda in setOnlineMusic handles it directly

QStringList BehaviorAnalyzer::parseAnalysisResult(const QString &analysis)
{
    QStringList keywords;

    // 尝试从分析结果中提取JSON
    // 方法1: 尝试直接解析
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(analysis.trimmed().toUtf8(), &err);
    if (err.error == QJsonParseError::NoError && doc.isObject()) {
        QJsonObject obj = doc.object();
        // 提取情绪
        QString emotion = obj["emotion"].toString();
        if (!emotion.isEmpty()) {
            m_userProfile["emotion"] = emotion;
            m_userProfile["emotionDescription"] = obj["emotion_description"].toString();
            m_userProfile["profileSummary"] = obj["profile_summary"].toString();
        }
        // 提取搜索关键词
        QJsonArray kwArray = obj["search_keywords"].toArray();
        if (!kwArray.isEmpty()) {
            for (const QJsonValue &v : kwArray) {
                QString kw = v.toString().trimmed();
                if (!kw.isEmpty()) keywords.append(kw);
            }
        }
        // 提取偏好风格
        QJsonArray genres = obj["preferred_genres"].toArray();
        if (!genres.isEmpty()) {
            QStringList genreList;
            for (const QJsonValue &v : genres) {
                genreList.append(v.toString());
            }
            m_userProfile["preferredGenres"] = genreList;
        }
        if (!keywords.isEmpty()) {
            emit userProfileChanged();
            return keywords;
        }
    }

    // 方法2: 尝试从Markdown代码块中提取JSON
    QRegularExpression jsonBlockRegex("```(?:json)?\\s*\\n([\\s\\S]*?)\\n```");
    QRegularExpressionMatch match = jsonBlockRegex.match(analysis);
    if (match.hasMatch()) {
        doc = QJsonDocument::fromJson(match.captured(1).trimmed().toUtf8(), &err);
        if (err.error == QJsonParseError::NoError && doc.isObject()) {
            QJsonObject obj = doc.object();
            QJsonArray kwArray = obj["search_keywords"].toArray();
            for (const QJsonValue &v : kwArray) {
                QString kw = v.toString().trimmed();
                if (!kw.isEmpty()) keywords.append(kw);
            }
            if (!keywords.isEmpty()) return keywords;
        }
    }

    // 方法3: 尝试从正文中提取 "关键词：" 后的内容
    QRegularExpression kwRegex("(?:搜索关键词|关键词|推荐关键词)[：:]\\s*(.+?)(?:\n|$)");
    match = kwRegex.match(analysis);
    if (match.hasMatch()) {
        QString kwStr = match.captured(1);
        // 支持中文逗号、英文逗号、顿号分隔
        QStringList parts = kwStr.split(QRegularExpression("[,，、;；]"));
        for (const QString &p : parts) {
            QString kw = p.trimmed().remove(QRegularExpression("^\\d+[.、)）]"));
            if (!kw.isEmpty() && kw.length() <= 20) keywords.append(kw);
        }
    }

    qDebug() << "[Analyzer] Parsed keywords from analysis:" << keywords;
    return keywords;
}

void BehaviorAnalyzer::searchForRecommendations()
{
    QStringList keywords = generateSearchKeywords();
    searchForRecommendations(keywords);
}

void BehaviorAnalyzer::searchForRecommendations(const QStringList &keywords)
{
    m_pendingSearches = keywords.size();

    m_searchKeywords.clear();
    for (const QString &kw : keywords) {
        QVariantMap item;
        item["keyword"] = kw;
        item["displayName"] = kw;
        m_searchKeywords.append(item);
    }
    emit recommendationKeywordsChanged();

    if (!m_onlineMusic || !m_onlineMusic->isAvailable()) {
        qDebug() << "[Analyzer] No online service, keywords generated without search";
        m_isAnalyzing = false;
        emit analyzingChanged();
        emit recommendationsChanged();
        emit recommendationsReady(m_recommendations);
        return;
    }

    for (const QString &kw : keywords) {
        m_onlineMusic->searchWithDetails(kw, 2);
    }

    QTimer::singleShot(5000, this, [this]() {
        if (m_pendingSearches > 0) {
            m_pendingSearches = 0;
            emit recommendationsChanged();
            emit recommendationsReady(m_recommendations);
            m_isAnalyzing = false;
            emit analyzingChanged();
        }
    });
}

QString BehaviorAnalyzer::generateBehaviorSummary() const
{
    if (!m_tracker) return {};

    QVariantMap stats = m_tracker->getStats();
    QStringList topArtists = m_tracker->getTopArtists(5);
    QString activeSlot = m_tracker->getActiveTimeSlot();
    int totalPlays = stats["totalPlays"].toInt();
    int totalSkips = stats["totalSkips"].toInt();

    QString summary;
    summary += "用户偏好分析：\n";
    summary += "- 总播放次数：" + QString::number(totalPlays) + "\n";
    summary += "- 活跃时段：" + activeSlot + "\n";

    if (!topArtists.isEmpty()) {
        summary += "- 最爱歌手：" + topArtists.join("、") + "\n";
    }

    if (totalSkips > 0) {
        double skipRate = (double)totalSkips / (totalPlays + totalSkips);
        summary += "- 跳过率：" + QString::number(skipRate * 100, 'f', 1) + "%\n";
    }

    summary += "\n请根据以上数据，用中文推荐3-5首风格相似的歌曲，每首给一句推荐理由。格式：\n";
    summary += "1. 歌手 - 歌名 [推荐理由]\n";

    return summary;
}

QStringList BehaviorAnalyzer::generateSearchKeywords() const
{
    QStringList keywords;

    if (m_tracker) {
        QStringList artists = m_tracker->getTopArtists(3);
        for (const QString &artist : artists) {
            keywords.append(artist + " 热门");
        }
    }

    // Diverse genre-based keywords with rotation
    struct KeywordSet {
        QString primary;
        QString secondary;
    };

    QList<KeywordSet> morningPicks = {
        {"清新 早晨 活力", "流行 华语 热门"},
        {"轻快 阳光 好心情", "民谣 温暖 吉他"},
        {"钢琴 纯音乐 学习", "爵士 咖啡 慵懒"},
        {"欧美 流行 热门", "电子 节奏 活力"},
    };

    QList<KeywordSet> eveningPicks = {
        {"安静 放松 舒缓", "轻音乐 钢琴 纯音乐"},
        {"柔软 温暖 治愈", "民谣 抒情 华语"},
        {"爵士 萨克斯 夜晚", "蓝调 灵魂 经典"},
        {"古典 小提琴 交响乐", "氛围 环境 冥想"},
        {"怀旧 经典 老歌", "粤语 经典 金曲"},
        {"古风 国风 中国风", "OST 影视 原声"},
    };

    QList<KeywordSet> afternoonPicks = {
        {"流行 华语 热门", "摇滚 力量 经典"},
        {"电子 舞曲 能量", "说唱 嘻哈 节奏"},
        {"R&B 节奏 蓝调", "K-pop 韩国 流行"},
        {"独立 小众 宝藏", "清新 民谣 吉他"},
        {"欧美 流行 榜单", "拉丁 热情 节奏"},
        {"运动 燃 健身", "电音 DJ 派对"},
    };

    QList<KeywordSet>* picks = &afternoonPicks;
    QString activeSlot = m_tracker ? m_tracker->getActiveTimeSlot() : "";

    if (activeSlot == "晚间" || activeSlot == "深夜") {
        picks = &eveningPicks;
    } else if (activeSlot == "上午") {
        picks = &morningPicks;
    } else if (activeSlot == "下午") {
        picks = &afternoonPicks;
    } else {
        picks = &afternoonPicks;
    }

    static int rotationCounter = 0;
    int idx = (rotationCounter++) % picks->size();
    KeywordSet pick = picks->at(idx);

    keywords.append(pick.primary);
    keywords.append(pick.secondary);

    // Add general diverse picks
    QList<QString> generalPicks = {
        "热门 新歌 推荐",
        "华语 流行 好听",
        "欧美 流行 热门",
        "独立 小众 宝藏",
        "全球 热门 排行",
    };

    int genIdx = rotationCounter % generalPicks.size();
    keywords.append(generalPicks[genIdx]);

    // Always include one more diverse pick
    keywords.append("好听的歌 推荐 精选");

    return keywords.mid(0, 6);
}

QVariantMap BehaviorAnalyzer::userProfile() const
{
    if (!m_tracker) return QVariantMap();

    QVariantMap profile;
    QVariantMap stats = m_tracker->getStats();

    profile["totalPlays"] = stats["totalPlays"];
    profile["totalHours"] = stats["totalHours"];
    profile["topArtists"] = m_tracker->getTopArtists(5);
    profile["activeSlot"] = m_tracker->getActiveTimeSlot();
    profile["sessionPlays"] = m_tracker->getSessionInfo()["sessionPlays"];

    QVariantList topSongs = stats["topSongs"].toList();
    QStringList topSongNames;
    for (int i = 0; i < qMin(3, topSongs.size()); i++) {
        QVariantMap song = topSongs[i].toMap();
        topSongNames.append(song["title"].toString() + " - " + song["artist"].toString());
    }
    profile["topSongs"] = topSongNames;

    return profile;
}

QVariantList BehaviorAnalyzer::personalizedRecommendations() const
{
    return m_recommendations;
}

QVariantList BehaviorAnalyzer::recommendationKeywords() const
{
    return m_searchKeywords;
}

bool BehaviorAnalyzer::isAnalyzing() const
{
    return m_isAnalyzing;
}

bool BehaviorAnalyzer::hasData() const
{
    return m_tracker ? m_tracker->getTotalPlays() >= 3 : false;
}

void BehaviorAnalyzer::refreshProfile()
{
    if (m_tracker) {
        m_userProfile = m_tracker->getStats();
        emit userProfileChanged();
    }
}