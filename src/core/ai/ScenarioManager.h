#ifndef SCENARIOMANAGER_H
#define SCENARIOMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QMap>

class ScenarioManager : public QObject {
    Q_OBJECT
    
public:
    enum Scenario {
        Work = 0,        // 工作/学习 - 专注、无歌词
        Study = 1,       // 深度学习 - 纯音乐、Alpha波
        Exercise = 2,    // 运动 - 高BPM、节奏感强
        Sleep = 3,       // 睡眠 - 低BPM、白噪音
        Drive = 4,       // 驾驶 - 中等BPM、不催眠
        Party = 5,       // 聚会 - 流行、欢快
        Relax = 6,       // 放松 - 轻音乐、自然音
        Motivate = 7     // 励志 - 热血、正能量
    };
    Q_ENUM(Scenario)
    
    explicit ScenarioManager(QObject *parent = nullptr);
    ~ScenarioManager();
    
    Q_INVOKABLE QVariantList generatePlaylist(Scenario scenario, const QVariantList &allSongs);
    Q_INVOKABLE QVariantList generatePlaylistByName(const QString &scenarioName, const QVariantList &allSongs);
    Q_INVOKABLE QString getScenarioName(Scenario scenario);
    Q_INVOKABLE QString getScenarioNameCN(Scenario scenario);
    Q_INVOKABLE QString getScenarioEmoji(Scenario scenario);
    Q_INVOKABLE QString getScenarioDescription(Scenario scenario);
    Q_INVOKABLE int getTargetBPM(Scenario scenario);
    Q_INVOKABLE QStringList getPreferredGenres(Scenario scenario);
    Q_INVOKABLE QVariantMap getScenarioDetails(Scenario scenario);
    Q_INVOKABLE QVariantList getAllScenarios();
    
private:
    void initializeScenarios();
    double calculateSongMatchScore(const QVariantMap &song, Scenario scenario);
    bool matchesGenre(const QVariantMap &song, const QStringList &preferredGenres);
    bool matchesBPM(const QVariantMap &song, int targetBPM, int tolerance = 20);
    
    QMap<Scenario, QVariantMap> m_scenarioConfigs;
};

#endif // SCENARIOMANAGER_H
