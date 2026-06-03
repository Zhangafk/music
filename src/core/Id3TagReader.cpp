#include "Id3TagReader.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QDebug>
#include <QBuffer>
#include <QCryptographicHash>
#include <QTextCodec>
#include <QRegularExpression>

// ========== 内联辅助函数 ==========

namespace {

int syncSafeToInt(const QByteArray &data)
{
    if (data.size() < 4) return 0;
    return ((unsigned char)data[0] << 21) |
           ((unsigned char)data[1] << 14) |
           ((unsigned char)data[2] << 7) |
           ((unsigned char)data[3]);
}

bool isMostlyReadable(const QString &str)
{
    if (str.isEmpty()) return false;
    int readable = 0;
    int total = str.length();
    for (const QChar &c : str) {
        ushort code = c.unicode();
        if ((code >= 0x20 && code <= 0x7E) ||    // ASCII可打印
            (code >= 0x4E00 && code <= 0x9FFF) ||  // CJK统一汉字
            (code >= 0x3000 && code <= 0x303F) ||  // CJK标点
            (code >= 0xFF00 && code <= 0xFFEF) ||  // 全角字符
            (code >= 0x00C0 && code <= 0x024F) ||  // 拉丁扩展
            c.isSpace()) {
            readable++;
        }
    }
    return (double)readable / total > 0.7;
}

int skipNullTerminatedString(const QByteArray &data, int pos, int encoding)
{
    if (encoding == 1 || encoding == 2) {
        // UTF-16: null终止符是2字节
        while (pos < data.size() - 1) {
            if (data[pos] == '\0' && data[pos + 1] == '\0') {
                return pos + 2;
            }
            pos += 2;
        }
    } else {
        // 单字节编码
        while (pos < data.size()) {
            if (data[pos] == '\0') {
                return pos + 1;
            }
            pos++;
        }
    }
    return pos;
}

} // anonymous namespace

// ========== 公共接口 ==========

ID3TagReader::TagData ID3TagReader::readTags(const QString &filePath)
{
    TagData result;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[ID3] Cannot open file:" << filePath;
        return result;
    }

    // 读取前3字节判断是否有ID3标签
    QByteArray header = file.read(3);
    if (header.size() < 3 || header != "ID3") {
        // 没有ID3v2标签，尝试从文件末尾读取ID3v1标签
        file.seek(file.size() - 128);
        QByteArray v1tag = file.read(128);
        if (v1tag.startsWith("TAG")) {
            // ID3v1: 固定128字节
            result.title = QString::fromLatin1(v1tag.mid(3, 30)).trimmed();
            result.artist = QString::fromLatin1(v1tag.mid(33, 30)).trimmed();
            result.album = QString::fromLatin1(v1tag.mid(63, 30)).trimmed();
            result.isValid = true;

            // 尝试GBK解码（中文歌曲常见）
            if (!isMostlyReadable(result.title)) {
                QTextCodec *gbk = QTextCodec::codecForName("GBK");
                if (gbk) {
                    result.title = gbk->toUnicode(v1tag.mid(3, 30)).trimmed();
                    result.artist = gbk->toUnicode(v1tag.mid(33, 30)).trimmed();
                    result.album = gbk->toUnicode(v1tag.mid(63, 30)).trimmed();
                }
            }

            qDebug() << "[ID3v1] Title:" << result.title << "Artist:" << result.artist;
        }
        file.close();
        return result;
    }

    // 解析ID3v2头部
    int majorVersion, revision, tagSize, flags;
    file.seek(0);
    if (!parseID3v2Header(file, majorVersion, revision, tagSize, flags)) {
        qWarning() << "[ID3] Failed to parse ID3v2 header";
        file.close();
        return result;
    }

    bool hasExtendedHeader = (flags & 0x40) != 0;
    int tagEnd = 10 + tagSize;
    int pos = 10;

    // 跳过扩展头
    if (hasExtendedHeader) {
        QByteArray extSizeData = file.read(4);
        if (extSizeData.size() == 4) {
            int extSize = syncSafeToInt(extSizeData);
            pos += extSize;
            file.seek(pos);
        }
    }

    // 读取帧
    int framesRead = 0;
    while (pos < tagEnd - 10 && framesRead < 200) {  // 最多读200帧防死循环
        QByteArray frameData = readFrame(file, majorVersion, tagEnd);
        if (frameData.isEmpty()) break;

        int frameHeaderSize = (majorVersion == 2) ? 6 : 10;
        if (frameData.size() < frameHeaderSize) break;

        QString frameId = (majorVersion == 2) ?
            QString::fromLatin1(frameData.left(3)) :
            QString::fromLatin1(frameData.left(4));

        QByteArray framePayload = frameData.mid(frameHeaderSize);

        if (frameId == "TIT2" || frameId == "TT2") {
            result.title = decodeTextFrame(framePayload, majorVersion);
            qDebug() << "[ID3] Title:" << result.title;
        }
        else if (frameId == "TPE1" || frameId == "TP1") {
            result.artist = decodeTextFrame(framePayload, majorVersion);
            qDebug() << "[ID3] Artist:" << result.artist;
        }
        else if (frameId == "TALB" || frameId == "TAL") {
            result.album = decodeTextFrame(framePayload, majorVersion);
            qDebug() << "[ID3] Album:" << result.album;
        }
        else if (frameId == "TCON" || frameId == "TCO") {
            result.genre = decodeTextFrame(framePayload, majorVersion);
            // ID3v2风格字段可能有括号包裹的编号，如 "(17)Rock"
            QRegularExpression genreRegex("\\((\\d+)\\)(.*)");
            QRegularExpressionMatch match = genreRegex.match(result.genre);
            if (match.hasMatch()) {
                QString textPart = match.captured(2).trimmed();
                if (!textPart.isEmpty()) {
                    result.genre = textPart;
                }
            }
            qDebug() << "[ID3] Genre:" << result.genre;
        }
        else if (frameId == "TRCK" || frameId == "TRK") {
            QString trackStr = decodeTextFrame(framePayload, majorVersion);
            result.trackNumber = trackStr.split('/').first().toInt();
        }
        else if (frameId == "TYER" || frameId == "TDRC" || frameId == "TYE") {
            QString yearStr = decodeTextFrame(framePayload, majorVersion);
            result.year = yearStr.left(4).toInt();
        }
        else if (frameId == "APIC" || frameId == "PIC") {
            QString mimeType;
            QByteArray picData = extractAPICData(framePayload, majorVersion, mimeType);
            if (!picData.isEmpty()) {
                result.coverArtData = picData;
                result.coverArtMimeType = mimeType;
                result.hasCoverArt = true;
                qDebug() << "[ID3] Cover art found, size:" << picData.size()
                         << "type:" << mimeType;
            }
        }

        pos += frameData.size();
        framesRead++;
    }

    result.isValid = !result.title.isEmpty() || !result.artist.isEmpty() || result.hasCoverArt;
    file.close();
    return result;
}

QString ID3TagReader::saveCoverArtToFile(const QByteArray &coverData, const QString &filePath)
{
    if (coverData.isEmpty()) return "";

    // 生成唯一文件名
    QCryptographicHash hash(QCryptographicHash::Md5);
    hash.addData(filePath.toUtf8());
    QString hashStr = QString(hash.result().toHex()).left(12);

    // 确定文件扩展名
    QString extension = ".jpg";  // 默认jpg
    if (coverData.size() >= 8 && coverData.left(8) == "\x89PNG\r\n\x1a\n") {
        extension = ".png";
    } else if (coverData.left(3) == "GIF") {
        extension = ".gif";
    }

    // 保存到D盘缓存目录
    QString cacheDir = "D:/AI/music-cache/covers";
    QDir().mkpath(cacheDir);

    QString coverPath = cacheDir + "/" + hashStr + extension;
    QFile coverFile(coverPath);
    if (coverFile.open(QIODevice::WriteOnly)) {
        coverFile.write(coverData);
        coverFile.close();
        QString url = QUrl::fromLocalFile(coverPath).toString();
        qDebug() << "[ID3] Cover art saved to:" << coverPath << "URL:" << url;
        return url;
    }

    qWarning() << "[ID3] Failed to save cover art to:" << coverPath;
    return "";
}

QVariantMap ID3TagReader::readTagsAsMap(const QString &filePath)
{
    TagData tags = readTags(filePath);
    QVariantMap result;

    result["title"] = tags.title;
    result["artist"] = tags.artist;
    result["album"] = tags.album;
    result["genre"] = tags.genre;
    result["year"] = tags.year;
    result["trackNumber"] = tags.trackNumber;
    result["hasCoverArt"] = tags.hasCoverArt;

    if (tags.hasCoverArt) {
        result["albumArtUrl"] = saveCoverArtToFile(tags.coverArtData, filePath);
    }

    return result;
}

// ========== 私有方法 ==========

bool ID3TagReader::parseID3v2Header(QFile &file, int &majorVersion, int &revision, int &tagSize, int &flags)
{
    QByteArray header = file.read(10);
    if (header.size() < 10) return false;

    if (!header.startsWith("ID3")) return false;

    majorVersion = (unsigned char)header[3];
    revision = (unsigned char)header[4];
    flags = (unsigned char)header[5];

    if (majorVersion < 2 || majorVersion > 4) {
        qWarning() << "[ID3] Unsupported version: 2." << majorVersion;
        return false;
    }

    tagSize = syncSafeToInt(header.mid(6, 4));
    qDebug() << "[ID3] Version: 2." << majorVersion << "." << revision
             << "Size:" << tagSize << "Flags:" << flags;

    return true;
}

QByteArray ID3TagReader::readFrame(QFile &file, int majorVersion, int tagEnd)
{
    if (majorVersion == 2) {
        // ID3v2.2: 3字节帧ID + 3字节大小
        QByteArray frameIdData = file.read(3);
        if (frameIdData.size() < 3) return QByteArray();

        QByteArray sizeData = file.read(3);
        if (sizeData.size() < 3) return QByteArray();

        int frameSize = ((unsigned char)sizeData[0] << 16) |
                        ((unsigned char)sizeData[1] << 8) |
                        ((unsigned char)sizeData[2]);

        if (frameSize <= 0 || frameSize > tagEnd) return QByteArray();

        QByteArray framePayload = file.read(frameSize);
        if (framePayload.size() < frameSize) return QByteArray();

        return frameIdData + sizeData + framePayload;
    }
    else {
        // ID3v2.3/v2.4: 4字节帧ID + 4字节大小 + 2字节标志
        QByteArray frameIdData = file.read(4);
        if (frameIdData.size() < 4) return QByteArray();

        // 检查帧ID是否有效（全是大写字母和数字）
        bool validId = true;
        for (char c : frameIdData) {
            if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) {
                validId = false;
                break;
            }
        }
        if (!validId) return QByteArray();

        QByteArray sizeData = file.read(4);
        if (sizeData.size() < 4) return QByteArray();

        int frameSize;
        if (majorVersion == 4) {
            frameSize = syncSafeToInt(sizeData);
        } else {
            frameSize = ((unsigned char)sizeData[0] << 24) |
                        ((unsigned char)sizeData[1] << 16) |
                        ((unsigned char)sizeData[2] << 8) |
                        ((unsigned char)sizeData[3]);
        }

        if (frameSize <= 0 || frameSize > 1024 * 1024) {
            return QByteArray();
        }

        QByteArray flagsData = file.read(2);
        if (flagsData.size() < 2) return QByteArray();

        QByteArray framePayload = file.read(frameSize);
        return frameIdData + sizeData + flagsData + framePayload;
    }
}

QString ID3TagReader::decodeTextFrame(const QByteArray &frameData, int majorVersion)
{
    Q_UNUSED(majorVersion);

    if (frameData.isEmpty()) return "";

    unsigned char encoding = (unsigned char)frameData[0];
    QByteArray textData = frameData.mid(1);

    // 移除尾部的null字节
    while (textData.endsWith('\0')) {
        textData.chop(1);
    }

    switch (encoding) {
    case 0:  // ISO-8859-1 / Latin-1 (中文歌曲常误标为0但实际是GBK)
    {
        // 先尝试UTF-8解码
        QString utf8Result = QString::fromUtf8(textData);
        if (isMostlyReadable(utf8Result)) {
            return utf8Result.trimmed();
        }
        // 再尝试GBK解码（中文MP3最常见）
        QTextCodec *gbk = QTextCodec::codecForName("GBK");
        if (gbk) {
            QString gbkResult = gbk->toUnicode(textData);
            if (isMostlyReadable(gbkResult)) {
                return gbkResult.trimmed();
            }
        }
        // 最后回退到Latin-1
        return QString::fromLatin1(textData).trimmed();
    }
    case 1:  // UTF-16 with BOM
    {
        if (textData.size() >= 2) {
            if ((unsigned char)textData[0] == 0xFF && (unsigned char)textData[1] == 0xFE) {
                // UTF-16 LE
                return QString::fromUtf16(
                    reinterpret_cast<const ushort*>(textData.constData() + 2),
                    (textData.size() - 2) / 2).trimmed();
            } else if ((unsigned char)textData[0] == 0xFE && (unsigned char)textData[1] == 0xFF) {
                // UTF-16 BE
                QTextCodec *codec = QTextCodec::codecForName("UTF-16BE");
                if (codec) return codec->toUnicode(textData.mid(2)).trimmed();
            }
        }
        return QString::fromUtf16(
            reinterpret_cast<const ushort*>(textData.constData()),
            textData.size() / 2).trimmed();
    }
    case 2:  // UTF-16BE without BOM
    {
        QTextCodec *codec = QTextCodec::codecForName("UTF-16BE");
        if (codec) return codec->toUnicode(textData).trimmed();
        return QString::fromUtf8(textData).trimmed();
    }
    case 3:  // UTF-8
    {
        return QString::fromUtf8(textData).trimmed();
    }
    default:
        return QString::fromUtf8(textData).trimmed();
    }
}

QByteArray ID3TagReader::extractAPICData(const QByteArray &frameData, int majorVersion, QString &mimeType)
{
    if (frameData.isEmpty()) return QByteArray();

    if (majorVersion == 2) {
        // ID3v2.2 PIC帧: 编码(1) + 格式(3) + 图片类型(1) + 描述 + 图片数据
        if (frameData.size() < 6) return QByteArray();

        QString format = QString::fromLatin1(frameData.mid(1, 3)).toUpper();
        mimeType = "image/" + format.toLower();
        if (format == "JPG") mimeType = "image/jpeg";
        if (format == "PNG") mimeType = "image/png";

        int pos = 5;
        unsigned char encoding = (unsigned char)frameData[0];
        pos = skipNullTerminatedString(frameData, pos, encoding);

        if (pos < frameData.size()) {
            return frameData.mid(pos);
        }
    }
    else {
        // ID3v2.3/v2.4 APIC帧: 编码(1) + MIME(null终止) + 图片类型(1) + 描述(null终止) + 图片数据
        if (frameData.size() < 4) return QByteArray();

        unsigned char encoding = (unsigned char)frameData[0];

        int mimeEnd = frameData.indexOf('\0', 1);
        if (mimeEnd < 0) return QByteArray();

        mimeType = QString::fromLatin1(frameData.mid(1, mimeEnd - 1));
        int pos = mimeEnd + 1;

        // 跳过图片类型(1字节)
        pos += 1;

        // 跳过描述
        pos = skipNullTerminatedString(frameData, pos, encoding);

        if (pos < frameData.size()) {
            return frameData.mid(pos);
        }
    }

    return QByteArray();
}
