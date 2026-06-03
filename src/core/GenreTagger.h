#ifndef GENRETAGGER_H
#define GENRETAGGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include "../models/MusicItem.h"
#include "../models/UserPreferences.h"

class GenreTagger : public QObject
{
    Q_OBJECT

public:
    explicit GenreTagger(QObject *parent = nullptr);

    static QStringList availableGenres();
    bool tagSong(MusicItem &song, const QString &genre);
    bool untagSong(MusicItem &song);

    void updatePreferencesForTag(UserPreferences &prefs,
                                  const QString &genre,
                                  bool isNewTag = true);

signals:
    void songTagged(const QString &songId, const QString &genre);
    void songUntagged(const QString &songId);
    void preferencesUpdated();
};

#endif // GENRETAGGER_H
