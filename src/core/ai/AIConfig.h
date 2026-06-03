#ifndef AICONFIG_H
#define AICONFIG_H

#include <QString>
#include <QSettings>

class AIConfig {
public:
    static AIConfig& instance();
    
    // OpenAI configuration
    QString openaiApiKey() const;
    void setOpenaiApiKey(const QString &key);
    QString openaiBaseUrl() const;
    int openaiTimeout() const;
    
    // Baidu NLP configuration
    QString baiduApiKey() const;
    QString baiduSecretKey() const;
    
    // General configuration
    bool isCloudEnabled() const;
    double cloudFallbackThreshold();
    
    void loadFromSettings();
    void saveToSettings();
    
private:
    AIConfig();
    QSettings m_settings;
    
    QString m_openaiApiKey;
    QString m_openaiBaseUrl = "https://api.openai.com/v1";
    int m_openaiTimeout = 5000;  // 5 second timeout
    
    QString m_baiduApiKey;
    QString m_baiduSecretKey;
    
    bool m_cloudEnabled = true;
    double m_fallbackThreshold = 0.7;
};

#endif // AICONFIG_H
