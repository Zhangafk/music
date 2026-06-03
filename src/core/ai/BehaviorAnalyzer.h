#ifndef BEHAVIORANALYZER_H
#define BEHAVIORANALYZER_H

#include <QObject>
#include <QVariantMap>
#include <QStringList>
#include <QTimer>

class BehaviorTracker;
class DeepSeekService;
class OnlineMusicService;

class BehaviorAnalyzer : public QObject {
    Q_OBJECT

    Q_PROPERTY(QVariantMap userProfile READ userProfile NOTIFY userProfileChanged)
    Q_PROPERTY(QVariantList personalizedRecommendations READ personalizedRecommendations NOTIFY recommendationsChanged)
    Q_PROPERTY(QVariantList recommendationKeywords READ recommendationKeywords NOTIFY recommendationKeywordsChanged)
    Q_PROPERTY(bool isAnalyzing READ isAnalyzing NOTIFY analyzingChanged)
    Q_PROPERTY(bool hasData READ hasData NOTIFY hasDataChanged)

public:
    explicit BehaviorAnalyzer(QObject *parent = nullptr);

    void setTracker(BehaviorTracker *tracker);
    void setDeepSeek(DeepSeekService *ds);
    void setOnlineMusic(OnlineMusicService *om);

    Q_INVOKABLE void analyzeAndRecommend();
    Q_INVOKABLE QVariantMap userProfile() const;
    Q_INVOKABLE QVariantList personalizedRecommendations() const;
    Q_INVOKABLE QVariantList recommendationKeywords() const;
    Q_INVOKABLE bool isAnalyzing() const;
    Q_INVOKABLE bool hasData() const;
    Q_INVOKABLE void refreshProfile();

signals:
    void userProfileChanged();
    void recommendationsChanged();
    void recommendationsReady(const QVariantList &songs);
    void recommendationKeywordsChanged();
    void analysisComplete(const QString &summary);
    void analyzingChanged();
    void hasDataChanged();

private slots:
    void onRecommendationSearchDone(const QString &keyword, const QString &openStr);
    void onDeepSeekAnalysisComplete(const QString &analysis);

private:
    void searchForRecommendations();
    void searchForRecommendations(const QStringList &keywords);
    void doSearchWithKeywords();
    QString generateBehaviorSummary() const;
    QStringList generateSearchKeywords() const;
    QStringList parseAnalysisResult(const QString &analysis);

    BehaviorTracker *m_tracker = nullptr;
    DeepSeekService *m_deepSeek = nullptr;
    OnlineMusicService *m_onlineMusic = nullptr;
    QVariantMap m_userProfile;
    QVariantList m_recommendations;
    QVariantList m_searchKeywords;
    QVariantMap m_analysisResult;
    bool m_isAnalyzing = false;
    int m_pendingSearches = 0;
    QStringList m_searchQueue;
    bool m_analysisDone = false;      // DeepSeek分析是否已完成
    QStringList m_analysisKeywords;   // 从AI分析结果中提取的关键词
    QTimer *m_analysisTimer = nullptr; // 分析超时定时器
};

#endif // BEHAVIORANALYZER_H