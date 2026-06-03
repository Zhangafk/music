#include "MusicItem.h"
#include <QFileInfo>
#include <QRegularExpression>

MusicItem::MusicItem()
    : m_id(generateId())
{
}

MusicItem::MusicItem(const QString &filePath)
    : m_id(generateId())
    , m_filePath(filePath)
{
    QFileInfo fileInfo(filePath);
    if (fileInfo.exists()) {
        // 使用 completeBaseName() 而非 baseName() 以正确处理 "01.歌曲名.mp3" 等文件名
        // baseName() 只取第一个 '.' 前的部分（如 "01"），completeBaseName() 取到最后一个 '.' 前（如 "01.歌曲名"）
        QString baseName = fileInfo.completeBaseName();
        m_title = baseName;
        
        // 尝试从文件名模式中提取艺术家 "Artist - Song Title"
        if (baseName.contains(" - ")) {
            QStringList parts = baseName.split(" - ");
            if (parts.size() >= 2) {
                m_artist = parts[0].trimmed();
                m_title = parts.mid(1).join(" - ").trimmed();  // 支持多个 " - " 的情况
            }
        }
        
        // 尝试去除开头的序号前缀 (如 "01. " 或 "01 " 或 "1 - ")
        QRegularExpression trackNumberRegex("^(\\d{1,2})[.\\s]\\s*");
        QRegularExpressionMatch match = trackNumberRegex.match(m_title);
        if (match.hasMatch()) {
            QString cleanedTitle = m_title.mid(match.capturedLength()).trimmed();
            if (!cleanedTitle.isEmpty()) {
                m_title = cleanedTitle;
            }
        }
        
        // If still no artist, use "Local Music" as default
        if (m_artist.isEmpty()) {
            m_artist = "Local Music";
        }
    }
}

bool MusicItem::isValid() const
{
    return !m_filePath.isEmpty() && !m_id.isEmpty();
}

QString MusicItem::id() const { return m_id; }
void MusicItem::setId(const QString &id) { m_id = id; }

QString MusicItem::filePath() const { return m_filePath; }
void MusicItem::setFilePath(const QString &filePath) { m_filePath = filePath; }

QString MusicItem::title() const { return m_title; }
void MusicItem::setTitle(const QString &title) { m_title = title; }

QString MusicItem::artist() const { return m_artist; }
void MusicItem::setArtist(const QString &artist) { m_artist = artist; }

int MusicItem::durationSeconds() const { return m_durationSeconds; }
void MusicItem::setDurationSeconds(int seconds) { m_durationSeconds = seconds; }

QString MusicItem::genre() const { return m_genre; }
void MusicItem::setGenre(const QString &genre) { m_genre = genre; }

MusicItem::GenreSource MusicItem::genreSource() const { return m_genreSource; }
void MusicItem::setGenreSource(GenreSource source) { m_genreSource = source; }

QString MusicItem::genreSourceString() const
{
    switch (m_genreSource) {
        case GenreSource::Tag: return QStringLiteral("tag");
        case GenreSource::Manual: return QStringLiteral("manual");
        case GenreSource::Unknown: return QStringLiteral("unknown");
    }
    return QStringLiteral("unknown");
}

QString MusicItem::generateId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QList<QString> MusicItem::supportedExtensions()
{
    // miniaudio + stb_vorbis 支持的格式
    // MP3: miniaudio 内置 minimp3 解码器
    // WAV: miniaudio 内置 WAV 解码器
    // FLAC: miniaudio 内置 FLAC 解码器
    // OGG: miniaudio + stb_vorbis 解码器 (已启用)
    // 注意: M4A/AAC/WMA 仍需外部解码器，暂不支持
    return {
        QStringLiteral(".mp3"),
        QStringLiteral(".wav"),
        QStringLiteral(".flac"),
        QStringLiteral(".ogg")
    };
}
