#include "RecommendationModel.h"

RecommendationModel::RecommendationModel(QObject *parent)
    : QAbstractListModel(parent) {}

int RecommendationModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : m_results.size();
}

QVariant RecommendationModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_results.size()) return QVariant();

    QVariantMap r = m_results[index.row()].toMap();
    switch (role) {
        case TitleRole: return r.value("title");
        case ArtistRole: return r.value("artist");
        case ScoreRole: return r.value("score");
        case ReasonRole: return r.value("reason");
        default: return QVariant();
    }
}

QHash<int, QByteArray> RecommendationModel::roleNames() const {
    QHash<int, QByteArray> roles;
    roles[TitleRole] = "title";
    roles[ArtistRole] = "artist";
    roles[ScoreRole] = "score";
    roles[ReasonRole] = "reason";
    return roles;
}

void RecommendationModel::setRecommendations(const QVariantList &results) {
    beginResetModel();
    m_results = results;
    endResetModel();
}
