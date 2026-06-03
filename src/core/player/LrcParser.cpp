#include "LrcParser.h"
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QDebug>
#include <QRegularExpression>
#include <algorithm>

LrcParser::LrcParser(QObject *parent)
    : QObject(parent) {
}

bool LrcParser::parseFile(const QString &filePath) {
    clear();
    emit parsingStarted();
    
    QFile file(filePath);
    if (!file.exists()) {
        emit errorOccurred("File not found: " + filePath);
        emit parsingFinished(false);
        return false;
    }
    
    if (!file.open(QIODevice::ReadOnly)) {
        emit errorOccurred("Cannot open file: " + filePath);
        emit parsingFinished(false);
        return false;
    }
    
    QByteArray content = file.readAll();
    file.close();
    
    bool success = parseContent(content);
    emit parsingFinished(success);
    return success;
}

bool LrcParser::parseContent(const QByteArray &content, const QString &encodingHint) {
    clear();
    m_rawContent = content;
    
    QTextCodec *codec = getCodec(content, encodingHint);
    if (!codec) {
        emit errorOccurred("Failed to detect encoding");
        return false;
    }
    
    m_detectedEncoding = codec->name();
    QString text = codec->toUnicode(content);
    QStringList lines = text.split('\n', Qt::SkipEmptyParts);
    
    for (const auto &line : lines) {
        QString trimmed = line.trimmed();
        
        if (trimmed.isEmpty() || trimmed.startsWith("//")) continue;
        
        // Metadata tags
        if (trimmed.startsWith("[") && !trimmed.contains("]")) {
            extractMetadataFromLine(trimmed);
            continue;
        }
        
        // Check for enhanced karaoke format (word timestamps)
        if (trimmed.contains("<") && trimmed.contains(">")) {
            parseEnhancedLrcLine(trimmed);
        } else {
            parseStandardLrcLine(trimmed);
        }
    }
    
    std::sort(m_lines.begin(), m_lines.end(), 
              [](const LrcLine &a, const LrcLine &b) { return a.timestampMs < b.timestampMs; });
    
    std::sort(m_karaokeLines.begin(), m_karaokeLines.end(),
              [](const KaraokeLine &a, const KaraokeLine &b) { return a.timestampMs < b.timestampMs; });
    
    return isValid();
}

void LrcParser::extractMetadataFromLine(const QString &line) {
    QRegularExpression re(R"(\[(\w+):(.*)\])");
    QRegularExpressionMatch match = re.match(line);
    
    if (match.hasMatch()) {
        QString tag = match.captured(1).toLower();
        QString value = match.captured(2).trimmed();
        
        if (tag == "ti") m_metadata.title = value;
        else if (tag == "ar") m_metadata.artist = value;
        else if (tag == "al") m_metadata.album = value;
        else if (tag == "by") m_metadata.author = value;
        else if (tag == "re") m_metadata.creator = value;
        else if (tag == "ve") m_metadata.version = value;
        else if (tag == "offset") m_metadata.offsetMs = value.toInt();
        else if (tag == "pr") m_metadata.program = value;
    }
}

void LrcParser::parseStandardLrcLine(const QString &line) {
    QRegularExpression timeRegex(R"((\[\d{1,2}:\d{2}[\.:]\d{2,3}\]))");
    QRegularExpressionMatchIterator it(timeRegex.globalMatch(line));
    
    QList<qint64> timestamps;
    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        timestamps.append(timeTagToMs(match.captured(1)));
    }
    
    int lastBracketPos = line.lastIndexOf(']');
    if (lastBracketPos >= 0 && lastBracketPos + 1 < line.length()) {
        QString text = line.mid(lastBracketPos + 1).trimmed();
        
        for (qint64 ts : timestamps) {
            LrcLine lrcLine;
            lrcLine.timestampMs = ts;
            lrcLine.text = text;
            
            if (!text.isEmpty()) {
                m_lines.append(lrcLine);
            }
        }
    }
}

void LrcParser::parseEnhancedLrcLine(const QString &line) {
    QRegularExpression timeRegex(R"((\[\d{1,2}:\d{2}[\.:]\d{2,3}\]))");
    QRegularExpressionMatchIterator it(timeRegex.globalMatch(line));
    
    qint64 baseTimestamp = 0;
    if (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        baseTimestamp = timeTagToMs(match.captured(1));
    }
    
    int lastBracketPos = line.lastIndexOf(']');
    if (lastBracketPos < 0 || lastBracketPos + 1 >= line.length()) return;
    
    QString content = line.mid(lastBracketPos + 1);
    QList<WordTimestamp> words = parseWordTimestamps(content);
    
    if (!words.isEmpty()) {
        KaraokeLine kLine;
        kLine.timestampMs = baseTimestamp;
        kLine.words = words;
        
        for (const auto &word : words) {
            kLine.fullText += word.word;
        }
        
        m_karaokeLines.append(kLine);
        
        LrcLine standardLine;
        standardLine.timestampMs = baseTimestamp;
        standardLine.text = kLine.fullText;
        m_lines.append(standardLine);
    }
}

QList<WordTimestamp> LrcParser::parseWordTimestamps(const QString &text) {
    QList<WordTimestamp> words;
    
    QRegularExpression wordRegex(R"(<(\d+)[\.:](\d+)>([^<]+))");
    QRegularExpressionMatchIterator it(wordRegex.globalMatch(text));
    
    qint64 prevEndTime = 0;
    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        
        WordTimestamp wt;
        wt.startTime = match.captured(1).toInt();
        wt.duration = match.captured(2).toInt();
        wt.word = match.captured(3).trimmed();
        
        if (wt.word.isEmpty()) continue;
        
        words.append(wt);
        prevEndTime = wt.startTime + wt.duration;
    }
    
    return words;
}

qint64 LrcParser::timeTagToMs(const QString &timeStr) const {
    QStringList parts = timeStr.mid(1, timeStr.length() - 2).split(QRegularExpression("[:\\.]"));
    
    if (parts.size() >= 3) {
        int minutes = parts[0].toInt();
        int seconds = parts[1].toInt();
        int milliseconds = parts[2].leftJustified(3, '0').toInt();
        
        return (minutes * 60 + seconds) * 1000 + milliseconds;
    }
    
    return -1;
}

QStringList LrcParser::supportedExtensions() {
    return {".lrc", ".LRC", ".txt"};
}

bool LrcParser::isLrcFile(const QString &filePath) {
    QFileInfo info(filePath);
    QString suffix = info.suffix().toLower();
    
    if (suffix == "lrc") return true;
    if (suffix == "txt" && info.baseName().compare("lyrics", Qt::CaseInsensitive) == 0) return true;
    
    return false;
}

QString LrcParser::detectEncoding(const QByteArray &content) {
    if (content.isEmpty()) return "UTF-8";
    
    bool hasBOM = (content.size() >= 3 && 
                   static_cast<unsigned char>(content[0]) == 0xEF &&
                   static_cast<unsigned char>(content[1]) == 0xBB &&
                   static_cast<unsigned char>(content[2]) == 0xBF);
    
    if (hasBOM) return "UTF-8";
    
    if (content.contains("\xFF\xFE") || content.contains("\xFE\xFF")) return "UTF-16";
    
    int utf8Valid = 0;
    int gbkValid = 0;
    
    for (int i = 0; i < content.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(content[i]);
        
        if ((c & 0x80) == 0) {
            utf8Valid++;
            gbkValid++;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < content.size()) {
            unsigned char c2 = static_cast<unsigned char>(content[i + 1]);
            if ((c2 & 0xC0) == 0x80) {
                utf8Valid++;
                i++;
            }
        } else if ((c & 0xF0) == 0xE0 && i + 2 < content.size()) {
            unsigned char c2 = static_cast<unsigned char>(content[i + 1]);
            unsigned char c3 = static_cast<unsigned char>(content[i + 2]);
            if ((c2 & 0xC0) == 0x80 && (c3 & 0xC0) == 0x80) {
                utf8Valid++;
                i += 2;
            }
        } else {
            gbkValid++;
        }
    }
    
    double total = content.size();
    double utf8Ratio = utf8Valid / total;
    double gbkRatio = gbkValid / total;
    
    if (utf8Ratio > 0.9) return "UTF-8";
    if (gbkRatio > 0.9) return "GBK";
    
    return "UTF-8";
}

void LrcParser::clear() {
    m_metadata = {};
    m_lines.clear();
    m_karaokeLines.clear();
    m_rawContent.clear();
    m_detectedEncoding.clear();
}

QTextCodec* LrcParser::getCodec(const QByteArray &content, const QString &hint) {
    if (!hint.isEmpty()) {
        QTextCodec *codec = QTextCodec::codecForName(hint.toUtf8());
        if (codec && tryDecodeContent(content, hint)) {
            return codec;
        }
    }
    
    QString detected = detectEncoding(content);
    m_detectedEncoding = detected;
    
    QTextCodec *codec = QTextCodec::codecForName(detected.toUtf8());
    if (codec) return codec;
    
    return QTextCodec::codecForName("UTF-8");
}

bool LrcParser::tryDecodeContent(QByteArray content, const QString &encodingName) {
    QTextCodec *codec = QTextCodec::codecForName(encodingName.toUtf8());
    if (!codec) return false;
    
    QString text = codec->toUnicode(content);
    
    for (const auto &ch : text) {
        if (ch.isReplacement()) {
            return false;
        }
    }
    
    return true;
}
