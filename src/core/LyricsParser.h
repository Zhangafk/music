#ifndef LYRICSPARSER_H
#define LYRICSPARSER_H

#include <QObject>
#include <QString>
#include <QList>
#include <QMap>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>

struct LyricLine {
    double time;  // 时间（秒）
    QString text; // 歌词文本
    bool isTranslation = false;  // 是否是翻译

    bool operator<(const LyricLine &other) const {
        return time < other.time;
    }
};

class LyricsParser : public QObject
{
    Q_OBJECT

public:
    explicit LyricsParser(QObject *parent = nullptr);

    /**
     * @brief 解析LRC格式歌词文件
     * @param filePath LRC文件路径
     * @return 是否成功
     */
    bool parseFile(const QString &filePath);

    /**
     * @brief 从字符串解析LRC歌词
     * @param lrcContent LRC内容字符串
     * @return 是否成功
     */
    bool parseString(const QString &lrcContent);

    /**
     * @brief 根据时间获取当前歌词行索引
     * @param timeInSeconds 当前播放时间（秒）
     * @return 歌词行索引，-1表示无匹配
     */
    int getCurrentLineIndex(double timeInSeconds) const;

    /**
     * @brief 获取所有歌词行
     */
    QList<LyricLine> getLyrics() const { return m_lyrics; }

    /**
     * @brief 获取歌词元数据（标题、艺术家等）
     */
    QMap<QString, QString> getMetadata() const { return m_metadata; }

    /**
     * @brief 清空已解析的歌词
     */
    void clear();

    /**
     * @brief 检查是否有歌词
     */
    bool hasLyrics() const { return !m_lyrics.isEmpty(); }

    /**
     * @brief 获取指定行的歌词文本
     */
    QString getLineText(int index) const;

    /**
     * @brief 获取指定行的时间
     */
    double getLineTime(int index) const;

    /**
     * @brief 歌词行数
     */
    int lineCount() const { return m_lyrics.count(); }

signals:
    /**
     * @brief 歌词解析完成信号
     */
    void lyricsParsed();

    /**
     * @brief 解析错误信号
     */
    void parseError(const QString &errorMessage);

private:
    /**
     * @brief 解析单行LRC
     */
    void parseLine(const QString &line);

    /**
     * @brief 解析时间标签 [mm:ss.xx]
     */
    double parseTimeTag(const QString &timeStr);

    /**
     * @brief 解析元数据标签 [ar:][al:][ti:]等
     */
    void parseMetadata(const QString &tag, const QString &value);

    QList<LyricLine> m_lyrics;
    QMap<QString, QString> m_metadata;

    static const QRegularExpression TIME_TAG_REGEX;
    static const QRegularExpression METADATA_REGEX;
};

#endif // LYRICSPARSER_H
