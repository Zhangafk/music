#ifndef FILEUTILS_H
#define FILEUTILS_H

#include <QString>
#include <QFileInfoList>
#include <QDir>

class FileUtils
{
public:
    static bool ensureDirectoryExists(const QString &dirPath);
    static QString applicationDataDirectory();
    static QString musicLibraryFilePath();
    static QString userPreferencesFilePath();

    static QFileInfoList scanAudioFiles(const QString &directory,
                                         bool recursive = true);
    static bool isAudioFile(const QFileInfo &fileInfo);
    static qint64 fileSizeHumanReadable(qint64 bytes, QString &result);
};

#endif // FILEUTILS_H
