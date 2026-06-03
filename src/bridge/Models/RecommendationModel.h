#ifndef RECOMMENDATIONMODEL_H
#define RECOMMENDATIONMODEL_H

#include <QAbstractListModel>
#include <QVariantList>

class RecommendationModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles { TitleRole = Qt::UserRole + 1, ArtistRole, ScoreRole, ReasonRole };

    explicit RecommendationModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setRecommendations(const QVariantList &results);

private:
    QVariantList m_results;
};

#endif
