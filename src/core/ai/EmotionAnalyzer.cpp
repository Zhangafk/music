#include "EmotionAnalyzer.h"
#include <QDebug>
#include <QRegularExpression>
#include <QDateTime>

EmotionAnalyzer::EmotionAnalyzer(QObject *parent) 
    : QObject(parent)
    , m_confidence(0)
{
    initializeDictionaries();
}

EmotionAnalyzer::~EmotionAnalyzer()
{
}

void EmotionAnalyzer::initializeDictionaries()
{
    m_emotionKeywords[Happy] = QStringList {
        "快乐", "开心", "幸福", "欢笑", "阳光", "美好", "希望", "梦想", "自由",
        "飞翔", "舞蹈", "歌唱", "庆祝", "胜利", "成功", "love", "happy", "joy",
        "smile", "sunshine", "bright", "wonderful", "amazing", "fantastic",
        "甜蜜", "温暖", "感动", "精彩", "辉煌", "灿烂", "喜悦", "欢乐",
        "fun", "party", "celebrate", "dance", "laugh", "cheer"
    };
    
    m_emotionKeywords[Sad] = QStringList {
        "悲伤", "难过", "哭泣", "眼泪", "孤独", "寂寞", "思念", "离别",
        "失去", "痛苦", "伤心", "忧郁", "绝望", "黑暗", "cold", "sad",
        "cry", "tears", "lonely", "miss", "goodbye", "pain", "hurt",
        "心碎", "惆怅", "遗憾", "伤感", "凄美", "落寞", "哀伤", "悲凉"
    };
    
    m_emotionKeywords[Calm] = QStringList {
        "平静", "安静", "安宁", "治愈", "放松", "舒缓", "宁静", "祥和",
        "冥想", "自然", "星空", "月光", "海洋", "calm", "peace", "quiet",
        "serene", "gentle", "soft", "relax", "meditation", "nature",
        "安详", "恬静", "悠然", "淡然", "清幽", "空灵", "禅意", "舒适"
    };
    
    m_emotionKeywords[Energetic] = QStringList {
        "激情", "热血", "励志", "奋斗", "战斗", "力量", "燃烧", "奔跑",
        "突破", "挑战", "energy", "power", "fight", "strong", "fire",
        "storm", "thunder", "rock", "intense", "epic", "revolution",
        "沸腾", "昂扬", "振奋", "激昂", "澎湃", "狂野", "不屈", "坚韧"
    };
    
    m_emotionKeywords[Romantic] = QStringList {
        "浪漫", "爱情", "温柔", "甜蜜", "心动", "眷恋", "深情", "挚爱",
        "romantic", "love", "kiss", "hug", "heart", "forever", "together",
        "温柔乡", "缠绵", "缱绻", "依偎", "相守", "誓言", "唯一",
        "唯美", "柔情", "蜜意", "钟情", "倾心", "迷恋", "痴情"
    };
    
    m_emotionColors[Happy] = QColor("#FFD700");
    m_emotionColors[Sad] = QColor("#4A90E2");
    m_emotionColors[Calm] = QColor("#7B68EE");
    m_emotionColors[Energetic] = QColor("#FF4500");
    m_emotionColors[Romantic] = QColor("#FF69B4");
    
    m_emojis[Happy] = QString("😊");
    m_emojis[Sad] = QString("😢");
    m_emojis[Calm] = QString("😌");
    m_emojis[Energetic] = QString("🔥");
    m_emojis[Romantic] = QString("💕");
    
    m_namesCN[Happy] = QString("开心");
    m_namesCN[Sad] = QString("悲伤");
    m_namesCN[Calm] = QString("平静");
    m_namesCN[Energetic] = QString("激情");
    m_namesCN[Romantic] = QString("浪漫");
}

double EmotionAnalyzer::calculateEmotionScore(const QString &text, Emotion emotion)
{
    QString lowerText = text.toLower();
    double score = 0.0;
    int totalKeywords = m_emotionKeywords[emotion].size();
    
    for (const QString &keyword : m_emotionKeywords[emotion]) {
        if (lowerText.contains(keyword, Qt::CaseInsensitive)) {
            score += 1.0;
        }
    }
    
    return (totalKeywords > 0) ? (score / totalKeywords) : 0.0;
}

EmotionAnalyzer::Emotion EmotionAnalyzer::findDominantEmotion(const QMap<Emotion, double> &scores)
{
    Emotion dominant = Happy;
    double maxScore = 0.0;
    
    QMapIterator<Emotion, double> it(scores);
    while (it.hasNext()) {
        it.next();
        if (it.value() > maxScore) {
            maxScore = it.value();
            dominant = it.key();
        }
    }
    
    m_confidence = static_cast<int>(maxScore * 100);
    return dominant;
}

EmotionAnalyzer::Emotion EmotionAnalyzer::analyzeLyrics(const QString &lyrics)
{
    qDebug() << "[EmotionAnalyzer] 开始分析歌词，长度:" << lyrics.length();
    
    if (lyrics.isEmpty()) {
        qDebug() << "[EmotionAnalyzer] 歌词为空，返回默认情绪(Happy)";
        return Happy;
    }
    
    QMap<Emotion, double> scores;
    
    scores[Happy] = calculateEmotionScore(lyrics, Happy);
    scores[Sad] = calculateEmotionScore(lyrics, Sad);
    scores[Calm] = calculateEmotionScore(lyrics, Calm);
    scores[Energetic] = calculateEmotionScore(lyrics, Energetic);
    scores[Romantic] = calculateEmotionScore(lyrics, Romantic);
    
    qDebug() << "[EmotionAnalyzer] 情绪得分:";
    qDebug() << "  - 开心:" << scores[Happy];
    qDebug() << "  - 悲伤:" << scores[Sad];
    qDebug() << "  - 平静:" << scores[Calm];
    qDebug() << "  - 激情:" << scores[Energetic];
    qDebug() << "  - 浪漫:" << scores[Romantic];
    
    Emotion dominant = findDominantEmotion(scores);
    
    qDebug() << "[EmotionAnalyzer] 主导情绪:" << getEmotionNameCN(dominant)
             << "置信度:" << m_confidence << "%";
    
    return dominant;
}

EmotionAnalyzer::Emotion EmotionAnalyzer::analyzeText(const QString &text)
{
    return analyzeLyrics(text);
}

QString EmotionAnalyzer::getEmotionName(Emotion emotion)
{
    switch (emotion) {
        case Happy: return "Happy";
        case Sad: return "Sad";
        case Calm: return "Calm";
        case Energetic: return "Energetic";
        case Romantic: return "Romantic";
        default: return "Unknown";
    }
}

QString EmotionAnalyzer::getEmotionNameCN(Emotion emotion)
{
    return m_namesCN.value(emotion, "未知");
}

QColor EmotionAnalyzer::getEmotionColor(Emotion emotion)
{
    return m_emotionColors.value(emotion, QColor("#808080"));
}

QString EmotionAnalyzer::getEmotionEmoji(Emotion emotion)
{
    return m_emojis.value(emotion, "❓");
}

QStringList EmotionAnalyzer::getEmotionKeywords(Emotion emotion)
{
    return m_emotionKeywords.value(emotion);
}

QVariantMap EmotionAnalyzer::getEmotionDetails(Emotion emotion)
{
    QVariantMap details;
    details["emotion"] = emotion;
    details["name"] = getEmotionName(emotion);
    details["nameCN"] = getEmotionNameCN(emotion);
    details["emoji"] = getEmotionEmoji(emotion);
    details["color"] = getEmotionColor(emotion).name();
    details["keywords"] = getEmotionKeywords(emotion);
    return details;
}

int EmotionAnalyzer::getConfidence() const
{
    return m_confidence;
}

// ========== Advanced Analysis Implementation ==========

QVariantList EmotionAnalyzer::analyzeEmotionCurve(const QString &lyrics)
{
    qDebug() << "[EmotionAnalyzer] Analyzing emotion curve, lyrics length:" << lyrics.length();
    
    QStringList lines = lyrics.split('\n', QString::SkipEmptyParts);
    QVariantList curve;
    
    if (lines.isEmpty()) {
        return curve;
    }
    
    double totalTime = lines.size() * 10;  // Assume ~10 seconds per line
    double currentTime = 0;
    
    for (const QString &line : lines) {
        if (line.trimmed().isEmpty()) continue;
        
        QVariantMap point;
        Emotion lineEmotion = analyzeLyrics(line);
        
        point["timestamp"] = currentTime;
        point["emotion"] = static_cast<int>(lineEmotion);
        point["emotionName"] = getEmotionNameCN(lineEmotion);
        point["intensity"] = m_confidence / 100.0;  // Normalize to 0.0-1.0
        
        curve.append(point);
        
        currentTime += (totalTime / lines.size());
    }
    
    qDebug() << "[EmotionAnalyzer] Generated emotion curve with" << curve.size() << "data points";
    return curve;
}

QVariantMap EmotionAnalyzer::getDetailedEmotionReport(const QString &lyrics)
{
    qDebug() << "[EmotionAnalyzer] Generating detailed emotion report...";
    
    QVariantMap report;
    
    // Basic emotion analysis
    Emotion dominantEmotion = analyzeLyrics(lyrics);
    report["dominantEmotion"] = getEmotionNameCN(dominantEmotion);
    report["dominantEmotionId"] = static_cast<int>(dominantEmotion);
    report["confidence"] = m_confidence;
    
    // Emotion distribution scores
    QVariantMap distribution;
    distribution["happy"] = calculateEmotionScore(lyrics, Happy);
    distribution["sad"] = calculateEmotionScore(lyrics, Sad);
    distribution["calm"] = calculateEmotionScore(lyrics, Calm);
    distribution["energetic"] = calculateEmotionScore(lyrics, Energetic);
    distribution["romantic"] = calculateEmotionScore(lyrics, Romantic);
    report["emotionDistribution"] = distribution;
    
    // Emotion curve data
    report["emotionCurve"] = analyzeEmotionCurve(lyrics);
    
    // Generate human-readable description
    QString description = generateEmotionDescription(dominantEmotion, m_confidence / 100.0);
    report["description"] = description;
    
    // Metadata
    report["analyzedAt"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    report["totalLines"] = lyrics.split('\n').size();
    report["analyzerVersion"] = "2.0-Hybrid";
    
    qDebug() << "[EmotionAnalyzer] Report generated - Dominant:" 
             << getEmotionNameCN(dominantEmotion) 
             << "Confidence:" << m_confidence << "%";
    
    return report;
}

QString EmotionAnalyzer::generateEmotionDescription(Emotion emotion, double intensity)
{
    QStringList descriptions;
    
    // Base description based on dominant emotion
    switch (emotion) {
        case Happy:
            descriptions << "This song radiates positivity and joy";
            if (intensity > 0.8) descriptions << "with an overwhelmingly uplifting energy.";
            else if (intensity > 0.6) descriptions << "carrying a consistently cheerful tone.";
            else descriptions << "with moments of brightness and optimism.";
            break;
            
        case Sad:
            descriptions << "This piece conveys deep melancholy and introspection";
            if (intensity > 0.8) descriptions << "immersing the listener in profound sorrow.";
            else if (intensity > 0.6) descriptions << "with a lingering sense of wistfulness.";
            else descriptions << "tinged with gentle nostalgia and reflection.";
            break;
            
        case Calm:
            descriptions << "This composition embodies tranquility and peace";
            if (intensity > 0.8) descriptions << "creating a deeply meditative atmosphere.";
            else if (intensity > 0.6) descriptions << "offering a soothing and restful experience.";
            else descriptions << "with subtle undertones of serenity and comfort.";
            break;
            
        case Energetic:
            descriptions << "This track bursts with passion and vitality";
            if (intensity > 0.8) descriptions << "delivering an explosive surge of motivation.";
            else if (intensity > 0.6) descriptions << "maintaining an invigorating rhythm throughout.";
            else descriptions << "with sparks of determination and drive.";
            break;
            
        case Romantic:
            descriptions << "This melody expresses tender affection and warmth";
            if (intensity > 0.8) descriptions << "overflowing with deep romantic sentiment.";
            else if (intensity > 0.6) descriptions << "weaving a gentle narrative of love and longing.";
            else descriptions << "with soft whispers of intimacy and devotion.";
            break;
            
        default:
            descriptions << "The emotional character of this piece is complex and nuanced";
            descriptions << "inviting personal interpretation from each listener.";
            break;
    }
    
    return descriptions.join(" ");
}
