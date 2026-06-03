#include "GenreTagger.h"
#include <QDebug>

GenreTagger::GenreTagger(QObject *parent)
    : QObject(parent)
{
}

QStringList GenreTagger::availableGenres()
{
    return UserPreferences::predefinedGenres();
}

bool GenreTagger::tagSong(MusicItem &song, const QString &genre)
{
    QStringList genres = availableGenres();
    if (!genres.contains(genre)) {
        qWarning() << "GenreTagger: 无效的风格标签" << genre;
        return false;
    }

    song.setGenre(genre);
    song.setGenreSource(MusicItem::GenreSource::Manual);

    emit songTagged(song.id(), genre);
    qDebug() << "GenreTagger: 歌曲" << song.title() << "已标记为" << genre;
    return true;
}

bool GenreTagger::untagSong(MusicItem &song)
{
    song.setGenre(QString());
    song.setGenreSource(MusicItem::GenreSource::Unknown);

    emit songUntagged(song.id());
    qDebug() << "GenreTagger: 歌曲" << song.title() << "已移除风格标记";
    return true;
}

void GenreTagger::updatePreferencesForTag(UserPreferences &prefs,
                                            const QString &genre,
                                            bool isNewTag)
{
    if (isNewTag) {
        prefs.incrementTotalRatings();
    }

    double currentWeight = prefs.genreWeight(genre);
    int totalRatings = prefs.totalRatings();

    if (totalRatings > 0) {
        double newWeight = (currentWeight * (totalRatings - 1) + 1.0) / totalRatings;
        prefs.setGenreWeight(genre, newWeight);

        double remainingWeight = 1.0 - newWeight;
        int otherGenresCount = availableGenres().size() - 1;

        if (otherGenresCount > 0) {
            double distributeAmount = remainingWeight / otherGenresCount;
            for (const auto &g : availableGenres()) {
                if (g != genre) {
                    double gWeight = prefs.genreWeight(g);
                    double adjustedWeight = (gWeight * (totalRatings - 1) + distributeAmount) / totalRatings;
                    prefs.setGenreWeight(g, adjustedWeight);
                }
            }
        }
    }

    prefs.touchLastUpdated();
    emit preferencesUpdated();
}
