#ifndef ID3TAGREADER_H
#define ID3TAGREADER_H

#include <QString>
#include <QByteArray>
#include <QFile>
#include <QUrl>
#include <QVariantMap>

/**
 * 简易ID3v2标签读取器
 * 支持ID3v2.3和ID3v2.4格式
 * 提取: 标题(TIT2), 艺术家(TPE1), 专辑(TALB), 风格(TCON), 封面(APIC)
 */
class ID3TagReader {
public:
    struct TagData {
        QString title;
        QString artist;
        QString album;
        QString genre;
        int year = 0;
        int trackNumber = 0;
        QByteArray coverArtData;     // 原始封面图片数据
        QString coverArtMimeType;    // 封面MIME类型
        bool hasCoverArt = false;
        bool isValid = false;
    };

    /**
     * 从音频文件读取ID3标签
     * @param filePath 音频文件路径
     * @return TagData 包含标签数据的结构体
     */
    static TagData readTags(const QString &filePath);

    /**
     * 将封面图片保存为临时文件，返回QML可用的file:// URL
     * @param coverData 封面图片原始数据
     * @param filePath 原始音频文件路径（用于生成唯一临时文件名）
     * @return QML可用的图片URL (file:///...)，失败返回空字符串
     */
    static QString saveCoverArtToFile(const QByteArray &coverData, const QString &filePath);

    /**
     * 读取标签并返回QML友好的QVariantMap
     * @param filePath 音频文件路径
     * @return QVariantMap 包含 title, artist, album, genre, albumArt 等字段
     */
    static QVariantMap readTagsAsMap(const QString &filePath);

private:
    static bool parseID3v2Header(QFile &file, int &majorVersion, int &revision, int &tagSize, int &flags);
    static QByteArray readFrame(QFile &file, int majorVersion, int tagEnd);
    static QString decodeTextFrame(const QByteArray &frameData, int majorVersion);
    static QByteArray extractAPICData(const QByteArray &frameData, int majorVersion, QString &mimeType);
};

#endif // ID3TAGREADER_H
