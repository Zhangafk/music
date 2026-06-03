#ifndef SEARCHMANAGER_H
#define SEARCHMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QDateTime>

class SearchManager : public QObject {
    Q_OBJECT
    
public:
    explicit SearchManager(QObject *parent = nullptr);
    
    struct SearchResult {
        QString title;
        QString artist;
        QString album;
        int relevanceScore;
        QVariantMap originalData;
    };
    
    QList<SearchResult> search(const QString &query, const QVariantList &dataSource);
    QStringList getSuggestions(const QString &partialQuery, const QStringList &recentSearches);
    QStringList getRecentSearches(int maxCount = 20);
    void addSearchHistory(const QString &query);
    void clearSearchHistory();
    QStringList getHotKeywords();
    
private:
    int calculateRelevance(const QString &query, const QString &field);
    QStringList m_recentSearches;
    static const QStringList HOT_KEYWORDS;
};

#endif
