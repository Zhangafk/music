#include "MusicScanner.h"
#include "utils/FileUtils.h"
#include <QTimer>
#include <QThread>
#include <QDebug>

MusicScanner::MusicScanner(QObject *parent)
    : QObject(parent)
{
}

void MusicScanner::scanDirectory(const QString &directoryPath, bool recursive)
{
    if (m_isScanning) {
        qWarning() << "MusicScanner: 已有扫描任务在进行中";
        return;
    }

    m_targetDirectory = directoryPath;
    m_recursive = recursive;
    m_cancelRequested = false;
    m_isScanning = true;

    emit scanStarted();

    QTimer::singleShot(10, this, &MusicScanner::doScan);
}

void MusicScanner::cancelScan()
{
    m_cancelRequested = true;
}

bool MusicScanner::isScanning() const
{
    return m_isScanning;
}

void MusicScanner::doScan()
{
    QList<MusicItem> foundSongs;

    try {
        QFileInfoList audioFiles = FileUtils::scanAudioFiles(
            m_targetDirectory, m_recursive);

        int totalFiles = audioFiles.size();

        for (int i = 0; i < totalFiles; ++i) {
            if (m_cancelRequested) {
                m_isScanning = false;
                emit scanCancelled();
                return;
            }

            const QFileInfo &fileInfo = audioFiles[i];
            MusicItem song(fileInfo.absoluteFilePath());

            foundSongs.append(song);

            emit scanProgress(i + 1, totalFiles, fileInfo.fileName());

            if ((i + 1) % 10 == 0 || i == totalFiles - 1) {
                QThread::msleep(1);
            }
        }

        m_isScanning = false;
        emit scanCompleted(totalFiles, foundSongs);

    } catch (const std::exception &e) {
        m_isScanning = false;
        emit scanFailed(QString::fromStdString(e.what()));
    } catch (...) {
        m_isScanning = false;
        emit scanFailed(QStringLiteral("扫描过程中发生未知错误"));
    }
}
