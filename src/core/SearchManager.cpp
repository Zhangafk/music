#include "SearchManager.h"
#include <QDebug>
#include <algorithm>

const QStringList SearchManager::HOT_KEYWORDS = {
    "Blinding Lights", "Shape of You", "Dance Monkey",
    "周杰伦", "林俊杰", "陈奕迅",
    "摇滚", "流行", "古典", "爵士",
    "最近播放", "我的收藏"
};

SearchManager::SearchManager(QObject *parent)
    : QObject(parent) {
}

QList<SearchManager::SearchResult> SearchManager::search(
    const QString &query, const QVariantList &dataSource) {
    
    QList<SearchResult> results;
    
    if (query.trimmed().isEmpty()) return results;
    
    QString lowerQuery = query.toLower().trimmed();
    
    for (const QVariant &item : dataSource) {
        QVariantMap map = item.toMap();
        
        QString title = map["title"].toString().toLower();
        QString artist = map["artist"].toString().toLower();
        QString album = map.value("album", "").toString().toLower();
        
        int titleScore = calculateRelevance(lowerQuery, title) * 3;
        int artistScore = calculateRelevance(lowerQuery, artist) * 2;
        int albumScore = calculateRelevance(lowerQuery, album);
        
        int totalScore = titleScore + artistScore + albumScore;
        
        if (totalScore > 0) {
            SearchResult result;
            result.title = map["title"].toString();
            result.artist = map["artist"].toString();
            result.album = map.value("album", "").toString();
            result.relevanceScore = totalScore;
            result.originalData = map;
            results.append(result);
        }
    }
    
    std::sort(results.begin(), results.end(),
              [](const SearchResult &a, const SearchResult &b) {
                  return a.relevanceScore > b.relevanceScore;
              });
    
    while (results.size() > 100) {
        results.removeLast();
    }
    
    qDebug() << "[SearchManager] 搜索:" << query << "- 找到" << results.size() << "条结果";
    return results;
}

int SearchManager::calculateRelevance(const QString &query, const QString &field) {
    if (field.isEmpty()) return 0;
    
    if (field == query) return 100;
    
    if (field.contains(query)) return 80;
    
    if (field.startsWith(query)) return 70;
    
    QStringList queryWords = query.split(" ", QString::SkipEmptyParts);
    int matchCount = 0;
    for (const QString &word : queryWords) {
        if (field.contains(word)) matchCount++;
    }
    
    if (matchCount > 0) return 30 + (matchCount * 10);
    
    return 0;
}

QStringList SearchManager::getSuggestions(const QString &partialQuery, 
                                          const QStringList &recentSearches) {
    QStringList suggestions;
    QString lowerPartial = partialQuery.toLower().trimmed();
    
    if (lowerPartial.isEmpty()) return recentSearches.mid(0, 8);
    
    for (const QString &recent : recentSearches) {
        if (recent.toLower().contains(lowerPartial)) {
            suggestions.append(recent);
            if (suggestions.size() >= 8) break;
        }
    }
    
    for (const QString &hot : HOT_KEYWORDS) {
        if (hot.toLower().contains(lowerPartial) && !suggestions.contains(hot)) {
            suggestions.append(hot);
            if (suggestions.size() >= 10) break;
        }
    }
    
    return suggestions;
}

QStringList SearchManager::getRecentSearches(int maxCount) {
    return m_recentSearches.mid(0, maxCount);
}

void SearchManager::addSearchHistory(const QString &query) {
    if (query.trimmed().isEmpty()) return;
    
    m_recentSearches.removeAll(query.trimmed());
    
    m_recentSearches.prepend(query.trimmed());
    
    while (m_recentSearches.size() > 20) {
        m_recentSearches.removeLast();
    }
    
    qDebug() << "[SearchManager] 添加搜索历史:" << query;
}

void SearchManager::clearSearchHistory() {
    m_recentSearches.clear();
    qDebug() << "[SearchManager] 搜索历史已清空";
}

QStringList SearchManager::getHotKeywords() {
    return HOT_KEYWORDS;
}
