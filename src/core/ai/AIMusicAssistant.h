#ifndef AIMUSICASSISTANT_H
#define AIMUSICASSISTANT_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include "EmotionAnalyzer.h"
#include "ScenarioManager.h"
#include "NLPEngine.h"
#include "PersonalizationEngine.h"

class AIMusicAssistant : public QObject {
    Q_OBJECT
    
    Q_PROPERTY(bool isActive READ isActive NOTIFY statusChanged)
    Q_PROPERTY(QString currentEmotion READ currentEmotion NOTIFY emotionChanged)
    Q_PROPERTY(int currentEmotionIndex READ currentEmotionIndex NOTIFY emotionChanged)
    Q_PROPERTY(QVariantList emotionPlaylist READ emotionPlaylist NOTIFY playlistGenerated)
    Q_PROPERTY(QVariantList scenarioPlaylist READ scenarioPlaylist NOTIFY playlistGenerated)
    Q_PROPERTY(QVariantList nlpResults READ nlpResults NOTIFY searchResultsReady)
    Q_PROPERTY(QVariantMap lastResponse READ lastResponse NOTIFY responseReady)
    Q_PROPERTY(QVariantMap userProfile READ userProfile NOTIFY profileUpdated)
    
public:
    explicit AIMusicAssistant(QObject *parent = nullptr);
    ~AIMusicAssistant();
    
    bool isActive() const;
    QString currentEmotion() const;
    int currentEmotionIndex() const;
    QVariantList emotionPlaylist() const;
    QVariantList scenarioPlaylist() const;
    QVariantList nlpResults() const;
    QVariantMap lastResponse() const;
    QVariantMap userProfile() const;
    
public slots:
    Q_INVOKABLE void playMusicForEmotion(int emotionIndex);
    Q_INVOKABLE QVariantList getEmotionPlaylist(int emotionIndex, const QVariantList &allSongs = QVariantList());
    Q_INVOKABLE void analyzeCurrentSongEmotion(const QString &lyrics);
    
    Q_INVOKABLE QVariantList generateScenarioPlaylist(const QString &scenarioName, const QVariantList &allSongs = QVariantList());
    Q_INVOKABLE QVariantList getAllScenarios();
    Q_INVOKABLE QVariantMap getScenarioDetails(const QString &scenarioName);
    
    Q_INVOKABLE QVariantMap processNaturalLanguageQuery(const QString &query);
    Q_INVOKABLE QVariantList searchByNaturalLanguage(const QString &query, const QVariantList &allSongs = QVariantList());
    
    Q_INVOKABLE QVariantList getPersonalizedRecommendations(const QVariantList &allSongs, int limit = 20);
    Q_INVOKABLE void recordUserAction(const QString &actionType, const QVariantMap &data);
    
    Q_INVOKABLE QVariantMap getEmotionDetails(int emotionIndex);
    Q_INVOKABLE QVariantList getAllEmotions();
    Q_INVOKABLE QString getAIResponse(const QString &userMessage);
    
signals:
    void statusChanged();
    void emotionChanged(int emotion, const QString &emotionName);
    void emotionAnalysisComplete(int emotion, const QString &emotionName, int confidence);
    void playlistGenerated(const QString &title, int count);
    void searchResultsReady(const QVariantList &results);
    void responseReady(const QVariantMap &response);
    void profileUpdated();
    void errorOccurred(const QString &errorMsg);
    
private:
    EmotionAnalyzer *m_emotionAnalyzer;
    ScenarioManager *m_scenarioManager;
    NLPEngine *m_nlpEngine;
    PersonalizationEngine *m_personalizationEngine;
    
    bool m_isActive;
    QString m_currentEmotion;
    int m_currentEmotionIndex;
    QVariantList m_emotionPlaylist;
    QVariantList m_scenarioPlaylist;
    QVariantList m_nlpResults;
    QVariantMap m_lastResponse;
    QVariantMap m_userProfile;
    
    void initializeConnections();
    QVariantList filterSongsByEmotion(EmotionAnalyzer::Emotion emotion, const QVariantList &allSongs);
};

#endif // AIMUSICASSISTANT_H
