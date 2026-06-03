#include "ScenarioManager.h"
#include <QDebug>
#include <QDateTime>
#include <algorithm>
#include <cmath>

ScenarioManager::ScenarioManager(QObject *parent)
    : QObject(parent)
{
    initializeScenarios();
}

ScenarioManager::~ScenarioManager()
{
}

void ScenarioManager::initializeScenarios()
{
    QVariantMap workConfig;
    workConfig["name"] = "Work";
    workConfig["nameCN"] = "专注工作";
    workConfig["emoji"] = "💼";
    workConfig["description"] = "适合工作和学习的音乐，帮助提升专注力";
    workConfig["targetBPM"] = 90;
    workConfig["preferredGenres"] = QStringList {"古典", "轻音乐", "Lo-fi", "环境音乐", "爵士"};
    workConfig["avoidGenres"] = QStringList {"重金属", "摇滚", "电子舞曲"};
    m_scenarioConfigs[Work] = workConfig;
    
    QVariantMap studyConfig;
    studyConfig["name"] = "Study";
    studyConfig["nameCN"] = "深度学习";
    studyConfig["emoji"] = "📚";
    studyConfig["description"] = "纯音乐为主，适合阅读和思考";
    studyConfig["targetBPM"] = 70;
    studyConfig["preferredGenres"] = QStringList {"古典", "钢琴", "新世纪", "冥想"};
    studyConfig["avoidGenres"] = QStringList {"流行", "摇滚", "说唱"};
    m_scenarioConfigs[Study] = studyConfig;
    
    QVariantMap exerciseConfig;
    exerciseConfig["name"] = "Exercise";
    exerciseConfig["nameCN"] = "运动健身";
    exerciseConfig["emoji"] = "💪";
    exerciseConfig["description"] = "高能量音乐，激发运动激情";
    exerciseConfig["targetBPM"] = 140;
    exerciseConfig["preferredGenres"] = QStringList {"电子", "摇滚", "说唱", "流行舞曲", "嘻哈"};
    exerciseConfig["avoidGenres"] = QStringList {"古典", "慢歌", "民谣"};
    m_scenarioConfigs[Exercise] = exerciseConfig;
    
    QVariantMap sleepConfig;
    sleepConfig["name"] = "Sleep";
    sleepConfig["nameCN"] = "助眠放松";
    sleepConfig["emoji"] = "😴";
    sleepConfig["description"] = "舒缓音乐，帮助你安然入睡";
    sleepConfig["targetBPM"] = 60;
    sleepConfig["preferredGenres"] = QStringList {"新世纪", "环境音乐", "白噪音", "钢琴", "轻音乐"};
    sleepConfig["avoidGenres"] = QStringList {"金属", "电子舞曲", "朋克"};
    m_scenarioConfigs[Sleep] = sleepConfig;
    
    QVariantMap driveConfig;
    driveConfig["name"] = "Drive";
    driveConfig["nameCN"] = "驾驶出行";
    driveConfig["emoji"] = "🚗";
    driveConfig["description"] = "适合驾驶时听的音乐，保持清醒不疲劳";
    driveConfig["targetBPM"] = 110;
    driveConfig["preferredGenres"] = QStringList {"流行", "摇滚", "乡村", "流行摇滚"};
    driveConfig["avoidGenres"] = QStringList {"冥想", "环境音乐", "慢歌"};
    m_scenarioConfigs[Drive] = driveConfig;
    
    QVariantMap partyConfig;
    partyConfig["name"] = "Party";
    partyConfig["nameCN"] = "聚会派对";
    partyConfig["emoji"] = "🎉";
    partyConfig["description"] = "热闹欢快的音乐，营造派对氛围";
    partyConfig["targetBPM"] = 130;
    partyConfig["preferredGenres"] = QStringList {"流行", "电子舞曲", "拉丁", "迪士高", "流行摇滚"};
    partyConfig["avoidGenres"] = QStringList {"古典", "悲伤情歌", "慢歌"};
    m_scenarioConfigs[Party] = partyConfig;
    
    QVariantMap relaxConfig;
    relaxConfig["name"] = "Relax";
    relaxConfig["nameCN"] = "休闲放松";
    relaxConfig["emoji"] = "☕";
    relaxConfig["description"] = "轻松愉快的音乐，缓解压力";
    relaxConfig["targetBPM"] = 80;
    relaxConfig["preferredGenres"] = QStringList {"爵士", "蓝调", "民谣", "轻音乐", "波萨诺瓦"};
    relaxConfig["avoidGenres"] = QStringList {"重金属", "硬核说唱", "工业音乐"};
    m_scenarioConfigs[Relax] = relaxConfig;
    
    QVariantMap motivateConfig;
    motivateConfig["name"] = "Motivate";
    motivateConfig["nameCN"] = "励志激昂";
    motivateConfig["emoji"] = "🔥";
    motivateConfig["description"] = "热血励志音乐，激发斗志和正能量";
    motivateConfig["targetBPM"] = 120;
    motivateConfig["preferredGenres"] = QStringList {"摇滚", "说唱", "流行摇滚", "交响乐", "史诗音乐"};
    motivateConfig["avoidGenres"] = QStringList {"悲伤情歌", "慢歌", "忧郁"};
    m_scenarioConfigs[Motivate] = motivateConfig;
}

double ScenarioManager::calculateSongMatchScore(const QVariantMap &song, Scenario scenario)
{
    double score = 0.0;
    QVariantMap config = m_scenarioConfigs[scenario];
    
    QStringList preferredGenres = config["preferredGenres"].toStringList();
    if (matchesGenre(song, preferredGenres)) {
        score += 40.0;
    }
    
    int targetBPM = config["targetBPM"].toInt();
    if (matchesBPM(song, targetBPM, 25)) {
        score += 30.0;
    }
    
    QStringList avoidGenres = config["avoidGenres"].toStringList();
    if (!matchesGenre(song, avoidGenres)) {
        score += 20.0;
    }
    
    QString title = song["title"].toString().toLower();
    QString artist = song["artist"].toString().toLower();
    
    QStringList positiveKeywords = {"阳光", "快乐", "希望", "梦想", "力量", "飞翔", "光"};
    for (const QString &keyword : positiveKeywords) {
        if (title.contains(keyword) || artist.contains(keyword)) {
            score += 5.0;
            break;
        }
    }
    
    return score;
}

bool ScenarioManager::matchesGenre(const QVariantMap &song, const QStringList &genres)
{
    QString songGenre = song["genre"].toString();
    if (songGenre.isEmpty()) return false;
    
    for (const QString &genre : genres) {
        if (songGenre.contains(genre, Qt::CaseInsensitive) || 
            genre.contains(songGenre, Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}

bool ScenarioManager::matchesBPM(const QVariantMap &song, int targetBPM, int tolerance)
{
    bool ok;
    int bpm = song["bpm"].toInt(&ok);
    if (!ok || bpm == 0) return true;
    
    return std::abs(bpm - targetBPM) <= tolerance;
}

QVariantList ScenarioManager::generatePlaylist(Scenario scenario, const QVariantList &allSongs)
{
    qDebug() << "[ScenarioManager] 生成场景播放列表:" << getScenarioNameCN(scenario)
             << "总歌曲数:" << allSongs.size();
    
    QVariantList playlist;
    QList<QPair<double, QVariantMap>> scoredSongs;
    
    for (const QVariant &songVar : allSongs) {
        QVariantMap song = songVar.toMap();
        double score = calculateSongMatchScore(song, scenario);
        
        if (score > 30.0) {
            scoredSongs.append(qMakePair(score, song));
        }
    }
    
    std::sort(scoredSongs.begin(), scoredSongs.end(), 
              [](const QPair<double, QVariantMap> &a, const QPair<double, QVariantMap> &b) {
                  return a.first > b.first;
              });
    
    int maxSongs = qMin(20, scoredSongs.size());
    for (int i = 0; i < maxSongs; ++i) {
        QVariantMap song = scoredSongs[i].second;
        song["matchScore"] = scoredSongs[i].first;
        song["scenario"] = getScenarioNameCN(scenario);
        playlist.append(song);
    }
    
    qDebug() << "[ScenarioManager] 匹配到" << playlist.size() << "首歌曲";
    return playlist;
}

QVariantList ScenarioManager::generatePlaylistByName(const QString &scenarioName, const QVariantList &allSongs)
{
    QString nameLower = scenarioName.toLower().trimmed();
    
    if (nameLower.contains("工作") || nameLower.contains("work") || nameLower.contains("学习")) {
        return generatePlaylist(Work, allSongs);
    } else if (nameLower.contains("运动") || nameLower.contains("exercise") || nameLower.contains("健身")) {
        return generatePlaylist(Exercise, allSongs);
    } else if (nameLower.contains("睡眠") || nameLower.contains("sleep") || nameLower.contains("睡觉")) {
        return generatePlaylist(Sleep, allSongs);
    } else if (nameLower.contains("驾驶") || nameLower.contains("drive") || nameLower.contains("开车")) {
        return generatePlaylist(Drive, allSongs);
    } else if (nameLower.contains("聚会") || nameLower.contains("party") || nameLower.contains("派对")) {
        return generatePlaylist(Party, allSongs);
    } else if (nameLower.contains("放松") || nameLower.contains("relax") || nameLower.contains("休闲")) {
        return generatePlaylist(Relax, allSongs);
    } else if (nameLower.contains("励志") || nameLower.contains("motivate") || nameLower.contains("激励")) {
        return generatePlaylist(Motivate, allSongs);
    } else if (nameLower.contains("学习") || nameLower.contains("study") || nameLower.contains("阅读")) {
        return generatePlaylist(Study, allSongs);
    } else {
        qDebug() << "[ScenarioManager] 未识别的场景名称:" << scenarioName << "，默认使用Relax";
        return generatePlaylist(Relax, allSongs);
    }
}

QString ScenarioManager::getScenarioName(Scenario scenario)
{
    return m_scenarioConfigs[scenario]["name"].toString();
}

QString ScenarioManager::getScenarioNameCN(Scenario scenario)
{
    return m_scenarioConfigs[scenario]["nameCN"].toString();
}

QString ScenarioManager::getScenarioEmoji(Scenario scenario)
{
    return m_scenarioConfigs[scenario]["emoji"].toString();
}

QString ScenarioManager::getScenarioDescription(Scenario scenario)
{
    return m_scenarioConfigs[scenario]["description"].toString();
}

int ScenarioManager::getTargetBPM(Scenario scenario)
{
    return m_scenarioConfigs[scenario]["targetBPM"].toInt();
}

QStringList ScenarioManager::getPreferredGenres(Scenario scenario)
{
    return m_scenarioConfigs[scenario]["preferredGenres"].toStringList();
}

QVariantMap ScenarioManager::getScenarioDetails(Scenario scenario)
{
    QVariantMap details = m_scenarioConfigs[scenario];
    details["scenarioId"] = scenario;
    return details;
}

QVariantList ScenarioManager::getAllScenarios()
{
    QVariantList scenarios;
    
    for (int i = Work; i <= Motivate; ++i) {
        Scenario s = static_cast<Scenario>(i);
        scenarios.append(getScenarioDetails(s));
    }
    
    return scenarios;
}
