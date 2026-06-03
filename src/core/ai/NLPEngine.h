#ifndef NLPENGINE_H
#define NLPENGINE_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QMap>
#include "CloudAIService.h"

class NLPEngine : public QObject {
    Q_OBJECT
    
    // Hybrid mode properties
    Q_PROPERTY(bool useCloudEnhancement READ useCloudEnhancement WRITE setUseCloudEnhancement NOTIFY configChanged)
    Q_PROPERTY(double localConfidenceThreshold READ localConfidenceThreshold WRITE setLocalConfidenceThreshold)
    
public:
    enum Intent {
        Unknown = 0,
        PlayMusic,          // 播放音乐
        PlayEmotion,        // 按情绪播放
        PlayScenario,       // 按场景播放
        PlayArtist,         // 播放某位歌手的歌
        PlayGenre,          // 播放某种风格
        SearchMusic,        // 搜索音乐
        RecommendMusic,     // 推荐音乐
        ControlPlayer,      // 控制播放器（暂停、下一首等）
        Greeting            // 问候
    };
    Q_ENUM(Intent)
    
    explicit NLPEngine(QObject *parent = nullptr);
    ~NLPEngine();
    
    Q_INVOKABLE QVariantMap parseQuery(const QString &query);
    Q_INVOKABLE QVariantMap parseQueryHybrid(const QString &query);  // Hybrid mode
    Q_INVOKABLE QString getIntentName(Intent intent);
    Q_INVOKABLE QString getIntentDescription(Intent intent);
    Q_INVOKABLE bool isMusicRequest(const QString &query);
    Q_INVOKABLE QString extractArtistName(const QString &query);
    Q_INVOKABLE QString extractSongTitle(const QString &query);
    Q_INVOKABLE QString extractGenre(const QString &query);
    Q_INVOKABLE int extractEmotionFromQuery(const QString &query);
    Q_INVOKABLE QString extractScenario(const QString &query);
    Q_INVOKABLE QVariantMap generateResponse(const QVariantMap &parsedResult);
    
    // Hybrid mode methods
    bool useCloudEnhancement() const;
    void setUseCloudEnhancement(bool enabled);
    double localConfidenceThreshold() const;
    void setLocalConfidenceThreshold(double threshold);
    void setCloudService(CloudAIService *service);
    
signals:
    void configChanged();  // Emitted when hybrid mode settings change
    
private:
    void initializePatterns();
    Intent detectIntent(const QString &query);
    QStringList extractKeywords(const QString &query);
    QString preprocessText(const QString &text);
    bool containsKeyword(const QString &text, const QStringList &keywords);
    double calculateLocalConfidence(const QVariantMap &result);
    
    QMap<Intent, QStringList> m_intentPatterns;
    QMap<Intent, QString> m_intentDescriptions;
    
    // Hybrid mode members
    CloudAIService *m_cloudService = nullptr;
    bool m_useCloudEnhancement = true;
    double m_localConfidenceThreshold = 0.75;
};

#endif // NLPENGINE_H
