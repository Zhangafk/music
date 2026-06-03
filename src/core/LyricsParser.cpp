#include "LyricsParser.h"
#include <QDebug>

const QRegularExpression LyricsParser::TIME_TAG_REGEX(
    R"(\[(\d{1,2}):(\d{2})(?:\.(\d{2,3}))?\])"
);

const QRegularExpression LyricsParser::METADATA_REGEX(
    R"(\[(\w+):(.*)\])"
);

LyricsParser::LyricsParser(QObject *parent)
    : QObject(parent)
{
}

bool LyricsParser::parseFile(const QString &filePath)
{
    QFile file(filePath);
    
    if (!file.exists()) {
        emit parseError(QString("歌词文件不存在: %1").arg(filePath));
        return false;
    }
    
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit parseError(QString("无法打开歌词文件: %1").arg(filePath));
        return false;
    }
    
    clear();
    
    QTextStream in(&file);
    in.setCodec("UTF-8");
    
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (!line.isEmpty()) {
            parseLine(line);
        }
    }
    
    file.close();
    
    // 按时间排序
    std::sort(m_lyrics.begin(), m_lyrics.end());
    
    emit lyricsParsed();
    qDebug() << "[LyricsParser] 解析完成，共" << m_lyrics.count() << "行歌词";
    
    return true;
}

bool LyricsParser::parseString(const QString &lrcContent)
{
    clear();
    
    QStringList lines = lrcContent.split('\n');
    
    for (const QString &line : lines) {
        QString trimmedLine = line.trimmed();
        if (!trimmedLine.isEmpty()) {
            parseLine(trimmedLine);
        }
    }
    
    // 按时间排序
    std::sort(m_lyrics.begin(), m_lyrics.end());
    
    emit lyricsParsed();
    qDebug() << "[LyricsParser] 解析完成，共" << m_lyrics.count() << "行歌词";
    
    return true;
}

void LyricsParser::parseLine(const QString &line)
{
    // 检查是否是元数据标签（如 [ti:标题] [ar:艺术家] [al:专辑] [by:作者] [offset:偏移]）
    // 元数据标签格式: [tag:value]，其中tag不包含数字开头
    QRegularExpressionMatch metaMatch = METADATA_REGEX.match(line);
    if (metaMatch.hasMatch()) {
        QString tag = metaMatch.captured(1).toLower();
        QString value = metaMatch.captured(2).trimmed();

        // 检查tag是否为时间标签（数字开头）— 如果是，则不是元数据
        bool isTimeTag = false;
        for (int i = 0; i < tag.length(); i++) {
            if (tag[i].isDigit()) {
                isTimeTag = true;
                break;
            }
        }

        if (!isTimeTag) {
            // 识别标准元数据标签
            if (tag == "ti" || tag == "title") {
                parseMetadata("title", value);
            } else if (tag == "ar" || tag == "artist") {
                parseMetadata("artist", value);
            } else if (tag == "al" || tag == "album") {
                parseMetadata("album", value);
            } else if (tag == "by" || tag == "author") {
                parseMetadata("author", value);
            } else if (tag == "offset") {
                parseMetadata("offset", value);
            } else if (tag == "lang") {
                parseMetadata("lang", value);
            }
            // 其他元数据标签（如[00:]等时间标签开头的）不作为元数据处理
            return;
        }
    }

    // 提取所有时间标签
    QList<double> times;
    int pos = 0;

    while ((pos = line.indexOf('[', pos)) != -1) {
        QRegularExpressionMatch timeMatch = TIME_TAG_REGEX.match(line, pos);

        if (timeMatch.hasMatch()) {
            double time = parseTimeTag(timeMatch.captured(0));
            times.append(time);
            pos = timeMatch.capturedEnd();
        } else {
            break;
        }
    }

    // 如果没有找到时间标签，跳过
    if (times.isEmpty()) {
        return;
    }

    // 提取歌词文本（最后一个']'之后的内容）
    int lastBracketPos = line.lastIndexOf(']');
    QString text;

    if (lastBracketPos != -1 && lastBracketPos < line.length() - 1) {
        text = line.mid(lastBracketPos + 1).trimmed();
    }

    // 检测翻译标记（由OnlineLyricsService::mergeTranslationLyrics生成的◆tr◆前缀）
    bool isTranslation = false;
    if (text.startsWith("◆tr◆")) {
        isTranslation = true;
        text = text.mid(5).trimmed();  // 移除◆tr◆前缀
    }

    // 为每个时间创建歌词行
    for (double time : times) {
        LyricLine lyricLine;
        lyricLine.time = time;
        lyricLine.text = text;
        lyricLine.isTranslation = isTranslation;
        m_lyrics.append(lyricLine);
    }
}

double LyricsParser::parseTimeTag(const QString &timeStr)
{
    // 格式: [mm:ss.xx] 或 [mm:ss.xxx]
    QRegularExpressionMatch match = TIME_TAG_REGEX.match(timeStr);
    
    if (!match.hasMatch()) {
        return 0.0;
    }
    
    int minutes = match.captured(1).toInt();
    int seconds = match.captured(2).toInt();
    int milliseconds = 0;
    
    if (!match.captured(3).isEmpty()) {
        QString msStr = match.captured(3);
        // 补齐到3位
        while (msStr.length() < 3) {
            msStr += '0';
        }
        milliseconds = msStr.left(3).toInt();
    }
    
    return minutes * 60.0 + seconds + milliseconds / 1000.0;
}

void LyricsParser::parseMetadata(const QString &tag, const QString &value)
{
    m_metadata[tag] = value;
    qDebug() << "[LyricsParser] 元数据:" << tag << "=" << value;
}

int LyricsParser::getCurrentLineIndex(double timeInSeconds) const
{
    if (m_lyrics.isEmpty()) {
        return -1;
    }
    
    // 二分查找当前应该显示的歌词行
    int left = 0;
    int right = m_lyrics.count() - 1;
    int result = -1;
    
    while (left <= right) {
        int mid = (left + right) / 2;
        
        if (m_lyrics[mid].time <= timeInSeconds) {
            result = mid;
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    
    return result;
}

QString LyricsParser::getLineText(int index) const
{
    if (index >= 0 && index < m_lyrics.count()) {
        return m_lyrics[index].text;
    }
    return QString();
}

double LyricsParser::getLineTime(int index) const
{
    if (index >= 0 && index < m_lyrics.count()) {
        return m_lyrics[index].time;
    }
    return 0.0;
}

void LyricsParser::clear()
{
    m_lyrics.clear();
    m_metadata.clear();
}
