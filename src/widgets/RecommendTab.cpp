#include "RecommendTab.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

RecommendTab::RecommendTab(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void RecommendTab::setDataManager(DataManager *manager)
{
    m_dataManager = manager;
}

void RecommendTab::setRecommender(Recommender *recommender)
{
    m_recommender = recommender;
    if (m_recommender) {
        connect(m_recommender, &Recommender::recommendationsReady,
                this, &RecommendTab::onRecommendationsReady);
        connect(m_recommender, &Recommender::noRecommendationsAvailable,
                this, &RecommendTab::onNoRecommendations);
    }
}

void RecommendTab::refreshRecommendations()
{
    if (!m_dataManager || !m_recommender) {
        return;
    }

    if (m_dataManager->musicLibrary().isEmpty()) {
        onNoRecommendations();
        return;
    }

    if (m_recommendList) {
        m_recommendList->clear();
    }
    if (m_emptyLabel) {
        m_emptyLabel->hide();
    }
    if (m_statsLabel) {
        m_statsLabel->setText(QStringLiteral("正在生成推荐..."));
    }

    QList<RecommendationResult> results = m_recommender->generateRecommendations(
        m_dataManager->musicLibrary(),
        m_dataManager->userPreferences(),
        20
    );

    displayRecommendations(results);
}

void RecommendTab::onRefreshClicked()
{
    refreshRecommendations();
}

void RecommendTab::onItemDoubleClicked(QListWidgetItem *item)
{
    if (!item || !m_dataManager) return;

    QVariant data = item->data(Qt::UserRole);
    if (data.canConvert<MusicItem>()) {
        MusicItem song = data.value<MusicItem>();
        emit songSelected(song);
    }
}

void RecommendTab::onRecommendationsReady(const QList<RecommendationResult> &results)
{
    displayRecommendations(results);
}

void RecommendTab::onNoRecommendations()
{
    if (m_recommendList) {
        m_recommendList->hide();
    }
    if (m_emptyLabel) {
        m_emptyLabel->show();
    }
    if (m_statsLabel) {
        m_statsLabel->setText(QStringLiteral(""));
    }
}

void RecommendTab::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(12);

    QWidget *headerWidget = new QWidget(this);
    QHBoxLayout *headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *titleLabel = new QLabel(QStringLiteral("\xE2\xAD\x90 智能推荐"), headerWidget);
    titleLabel->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 600; color: #2C2C2C;"));
    headerLayout->addWidget(titleLabel);

    headerLayout->addStretch();

    m_refreshBtn = new QPushButton(QStringLiteral("刷新推荐"), headerWidget);
    connect(m_refreshBtn, &QPushButton::clicked,
            this, &RecommendTab::onRefreshClicked);
    headerLayout->addWidget(m_refreshBtn);

    mainLayout->addWidget(headerWidget);

    m_emptyLabel = new QLabel(
        QStringLiteral("暂无推荐\n\n")
        + QStringLiteral("请先在「音乐库」中扫描歌曲，\n")
        + QStringLiteral("并标记一些音乐风格以建立偏好。"),
        this
    );
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(
        QStringLiteral("color: #888888; font-size: 14px; padding: 40px;")
    );
    m_emptyLabel->hide();
    mainLayout->addWidget(m_emptyLabel, 1);

    m_recommendList = new QListWidget(this);
    m_recommendList->setAlternatingRowColors(true);
    connect(m_recommendList, &QListWidget::itemDoubleClicked,
            this, &RecommendTab::onItemDoubleClicked);
    mainLayout->addWidget(m_recommendList, 1);

    m_statsLabel = new QLabel(this);
    m_statsLabel->setStyleSheet(QStringLiteral("color: #888888; font-size: 12px;"));
    mainLayout->addWidget(m_statsLabel);
}

void RecommendTab::displayRecommendations(const QList<RecommendationResult> &results)
{
    if (m_emptyLabel) m_emptyLabel->hide();
    if (m_recommendList) m_recommendList->show();

    m_recommendList->clear();

    for (const auto &result : results) {
        QString displayText = QString("%1 - %2")
            .arg(result.song.title())
            .arg(result.song.artist());

        if (!result.song.genre().isEmpty()) {
            displayText += QString(" [%1]").arg(result.song.genre());
        }

        displayText += QString("\n%1").arg(result.reason);

        QListWidgetItem *item = new QListWidgetItem(displayText);
        item->setData(Qt::UserRole, QVariant::fromValue(result.song));

        int scorePercent = static_cast<int>(result.score * 100);
        if (scorePercent > 50) {
            item->setForeground(QColor("#B8956A"));
        } else if (scorePercent > 25) {
            item->setForeground(QColor("#666666"));
        } else {
            item->setForeground(QColor("#999999"));
        }

        m_recommendList->addItem(item);
    }

    if (m_statsLabel) {
        m_statsLabel->setText(QStringLiteral("共 %1 条推荐").arg(results.size()));
    }
}
