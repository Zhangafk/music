#include "FileUtils.h"
#include <QStandardPaths>
#include <QCoreApplication>
#include <QDirIterator>
#include "models/MusicItem.h"

bool FileUtils::ensureDirectoryExists(const QString &dirPath)
{
    QDir dir(dirPath);
    if (!dir.exists()) {
        return dir.mkpath(QStringLiteral("."));
    }
    return true;
}

QString FileUtils::applicationDataDirectory()
{
    // 使用D盘缓存目录替代C盘AppData
    QString dataDir = "D:/AI/music-cache/data";

    ensureDirectoryExists(dataDir);
    return dataDir;
}

QString FileUtils::musicLibraryFilePath()
{
    return applicationDataDirectory() + QStringLiteral("/music_library.json");
}

QString FileUtils::userPreferencesFilePath()
{
    return applicationDataDirectory() + QStringLiteral("/user_preferences.json");
}

QFileInfoList FileUtils::scanAudioFiles(const QString &directory, bool recursive)
{
    QFileInfoList audioFiles;
    QDir dir(directory);

    if (!dir.exists()) {
        return audioFiles;
    }

    auto extensions = MusicItem::supportedExtensions();
    QDir::Filters filters = QDir::Files | QDir::Readable;

    if (recursive) {
        QDirIterator it(directory, filters, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            QFileInfo info(it.next());
            if (isAudioFile(info)) {
                audioFiles.append(info);
            }
        }
    } else {
        QFileInfoList files = dir.entryInfoList(filters);
        for (const auto &info : files) {
            if (isAudioFile(info)) {
                audioFiles.append(info);
            }
        }
    }

    return audioFiles;
}

bool FileUtils::isAudioFile(const QFileInfo &fileInfo)
{
    if (!fileInfo.isFile() || !fileInfo.isReadable())
        return false;

    QString suffix = fileInfo.suffix().toLower();
    auto extensions = MusicItem::supportedExtensions();
    return extensions.contains(QLatin1Char('.') + suffix);
}

qint64 FileUtils::fileSizeHumanReadable(qint64 bytes, QString &result)
{
    const qint64 KB = 1024;
    const qint64 MB = KB * 1024;
    const qint64 GB = MB * 1024;

    if (bytes >= GB) {
        result = QString::number(static_cast<double>(bytes) / GB, 'f', 2) + QStringLiteral(" GB");
    } else if (bytes >= MB) {
        result = QString::number(static_cast<double>(bytes) / MB, 'f', 2) + QStringLiteral(" MB");
    } else if (bytes >= KB) {
        result = QString::number(static_cast<double>(bytes) / KB, 'f', 2) + QStringLiteral(" KB");
    } else {
        result = QString::number(bytes) + QStringLiteral(" B");
    }

    return bytes;
}
