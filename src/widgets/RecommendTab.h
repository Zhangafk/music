#ifndef RECOMMENDTAB_H
#define RECOMMENDTAB_H

#include <QWidget>
#include <QListWidget>
#include <QPushButton>
#include <QLabel>
#include "../models/MusicItem.h"
#include "core/DataManager.h"
#include "core/Recommender.h"

class RecommendTab : public QWidget
{
    Q_OBJECT

public:
    explicit RecommendTab(QWidget *parent = nullptr);

    void setDataManager(DataManager *manager);
    void setRecommender(Recommender *recommender);
    void refreshRecommendations();

signals:
    void songSelected(const MusicItem &song);

private slots:
    void onRefreshClicked();
    void onItemDoubleClicked(QListWidgetItem *item);
    void onRecommendationsReady(const QList<RecommendationResult> &results);
    void onNoRecommendations();

private:
    void setupUI();
    void displayRecommendations(const QList<RecommendationResult> &results);

    DataManager *m_dataManager = nullptr;
    Recommender *m_recommender = nullptr;

    QListWidget *m_recommendList = nullptr;
    QPushButton *m_refreshBtn = nullptr;
    QLabel *m_emptyLabel = nullptr;
    QLabel *m_statsLabel = nullptr;
};

#endif // RECOMMENDTAB_H
