#ifndef EMOTIONANALYZER_H
#define EMOTIONANALYZER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QColor>
#include <QMap>
#include <QVariantMap>

class EmotionAnalyzer : public QObject {
    Q_OBJECT
    
public:
    enum Emotion {
        Happy = 0,      // 积极、快乐、兴奋
        Sad = 1,        // 悲伤、忧郁、思念
        Calm = 2,       // 平静、安详、治愈
        Energetic = 3,   // 激情、热血、励志
        Romantic = 4     // 浪漫、温柔、甜蜜
    };
    Q_ENUM(Emotion)
    
    explicit EmotionAnalyzer(QObject *parent = nullptr);
    ~EmotionAnalyzer();
    
    Q_INVOKABLE Emotion analyzeLyrics(const QString &lyrics);
    Q_INVOKABLE Emotion analyzeText(const QString &text);
    Q_INVOKABLE QString getEmotionName(Emotion emotion);
    Q_INVOKABLE QString getEmotionNameCN(Emotion emotion);
    Q_INVOKABLE QColor getEmotionColor(Emotion emotion);
    Q_INVOKABLE QString getEmotionEmoji(Emotion emotion);
    Q_INVOKABLE QStringList getEmotionKeywords(Emotion emotion);
    Q_INVOKABLE QVariantMap getEmotionDetails(Emotion emotion);
    Q_INVOKABLE int getConfidence() const;
    
    // Advanced analysis methods
    Q_INVOKABLE QVariantList analyzeEmotionCurve(const QString &lyrics);  // Emotion curve over time
    Q_INVOKABLE QVariantMap getDetailedEmotionReport(const QString &lyrics);  // Detailed report
    Q_INVOKABLE QString generateEmotionDescription(Emotion emotion, double intensity);
    
private:
    void initializeDictionaries();
    double calculateEmotionScore(const QString &text, Emotion emotion);
    Emotion findDominantEmotion(const QMap<Emotion, double> &scores);
    
    QMap<Emotion, QStringList> m_emotionKeywords;
    QMap<Emotion, QColor> m_emotionColors;
    QMap<Emotion, QString> m_emojis;
    QMap<Emotion, QString> m_namesCN;
    int m_confidence;
};

#endif // EMOTIONANALYZER_H
