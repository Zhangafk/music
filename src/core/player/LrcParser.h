#ifndef LRCPARSER_H
#define LRCPARSER_H

#include <QObject>
#include <QString>
#include <QList>
#include <QMap>
#include <QDateTime>
#include <QTextCodec>

enum class LrcEncoding {
    UTF8,
    GBK,
    Latin1,
    Unknown,
    AutoDetect
};

struct LrcMetadata {
    QString title;
    QString artist;
    QString album;
    QString author;
    QString creator;
    QString version;
    int offsetMs = 0;
    QString program;
};

struct LrcLine {
    qint64 timestampMs = 0;
    QString text;
    
    bool isValid() const { return timestampMs >= 0; }
};

struct WordTimestamp {
    qint64 startTime = 0;
    qint64 duration = 0;
    QString word;
};

struct KaraokeLine {
    qint64 timestampMs = 0;
    QString fullText;
    QList<WordTimestamp> words;
};

class LrcParser : public QObject {
    Q_OBJECT
public:
    explicit LrcParser(QObject *parent = nullptr);
    
    bool parseFile(const QString &filePath);
    bool parseContent(const QByteArray &content, const QString &encodingHint = "");
    
    LrcMetadata metadata() const { return m_metadata; }
    QList<LrcLine> lines() const { return m_lines; }
    QList<KaraokeLine> karaokeLines() const { return m_karaokeLines; }
    
    bool hasKaraokeTimestamps() const { return !m_karaokeLines.isEmpty(); }
    bool isValid() const { return !m_lines.isEmpty() || !m_karaokeLines.isEmpty(); }
    int lineCount() const { return m_lines.size(); }
    
    static QStringList supportedExtensions();
    static bool isLrcFile(const QString &filePath);
    static QString detectEncoding(const QByteArray &content);
    
    void clear();

signals:
    void parsingStarted();
    void parsingFinished(bool success);
    void errorOccurred(const QString &error);

private:
    LrcMetadata m_metadata;
    QList<LrcLine> m_lines;
    QList<KaraokeLine> m_karaokeLines;
    
    QByteArray m_rawContent;
    QString m_detectedEncoding;
    
    void parseStandardLrc();
    void parseEnhancedLrc();
    void extractMetadata();
    void parseTimeTag(const QString &tag, qint64 &timestamp);
    QList<WordTimestamp> parseWordTimestamps(const QString &text);
    qint64 timeTagToMs(const QString &timeStr) const;
    QTextCodec* getCodec(const QByteArray &content, const QString &hint);
    bool tryDecodeContent(QByteArray content, const QString &encodingName);
};

#endif // LRCPARSER_H
