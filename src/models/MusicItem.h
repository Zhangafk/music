#ifndef MUSICITEM_H
#define MUSICITEM_H

#include <QString>
#include <QUuid>
#include <QMetaType>

class MusicItem
{
public:
    MusicItem();
    explicit MusicItem(const QString &filePath);

    bool isValid() const;

    QString id() const;
    void setId(const QString &id);

    QString filePath() const;
    void setFilePath(const QString &filePath);

    QString title() const;
    void setTitle(const QString &title);

    QString artist() const;
    void setArtist(const QString &artist);

    int durationSeconds() const;
    void setDurationSeconds(int seconds);

    QString genre() const;
    void setGenre(const QString &genre);

    enum class GenreSource { Tag, Manual, Unknown };
    GenreSource genreSource() const;
    void setGenreSource(GenreSource source);
    QString genreSourceString() const;

    static QString generateId();
    static QList<QString> supportedExtensions();

private:
    QString m_id;
    QString m_filePath;
    QString m_title;
    QString m_artist;
    int m_durationSeconds = 0;
    QString m_genre;
    GenreSource m_genreSource = GenreSource::Unknown;
};

Q_DECLARE_METATYPE(MusicItem)

#endif // MUSICITEM_H
