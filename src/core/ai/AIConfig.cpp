#include "AIConfig.h"
#include <QDebug>

AIConfig& AIConfig::instance()
{
    static AIConfig instance;
    return instance;
}

AIConfig::AIConfig()
    : m_settings("MelodyMind", "AIConfig")
{
    loadFromSettings();
}

QString AIConfig::openaiApiKey() const
{
    return m_openaiApiKey;
}

void AIConfig::setOpenaiApiKey(const QString &key)
{
    m_openaiApiKey = key;
}

QString AIConfig::openaiBaseUrl() const
{
    return m_openaiBaseUrl;
}

int AIConfig::openaiTimeout() const
{
    return m_openaiTimeout;
}

QString AIConfig::baiduApiKey() const
{
    return m_baiduApiKey;
}

QString AIConfig::baiduSecretKey() const
{
    return m_baiduSecretKey;
}

bool AIConfig::isCloudEnabled() const
{
    return m_cloudEnabled;
}

double AIConfig::cloudFallbackThreshold()
{
    return m_fallbackThreshold;
}

void AIConfig::loadFromSettings()
{
    m_openaiApiKey = m_settings.value("openai_api_key").toString();
    m_openaiBaseUrl = m_settings.value("openai_base_url", "https://api.openai.com/v1").toString();
    m_openaiTimeout = m_settings.value("openai_timeout", 5000).toInt();
    
    m_baiduApiKey = m_settings.value("baidu_api_key").toString();
    m_baiduSecretKey = m_settings.value("baidu_secret_key").toString();
    
    m_cloudEnabled = m_settings.value("cloud_enabled", true).toBool();
    m_fallbackThreshold = m_settings.value("fallback_threshold", 0.7).toDouble();
    
    qDebug() << "[AIConfig] Loaded config - Cloud enabled:" << m_cloudEnabled;
}

void AIConfig::saveToSettings()
{
    m_settings.setValue("openai_api_key", m_openaiApiKey);
    m_settings.setValue("openai_base_url", m_openaiBaseUrl);
    m_settings.setValue("openai_timeout", m_openaiTimeout);
    
    m_settings.setValue("baidu_api_key", m_baiduApiKey);
    m_settings.setValue("baidu_secret_key", m_baiduSecretKey);
    
    m_settings.setValue("cloud_enabled", m_cloudEnabled);
    m_settings.setValue("fallback_threshold", m_fallbackThreshold);
    
    m_settings.sync();
    
    qDebug() << "[AIConfig] Config saved";
}
