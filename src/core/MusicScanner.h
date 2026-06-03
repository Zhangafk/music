#ifndef MUSICSCANNER_H
#define MUSICSCANNER_H

#include <QObject>
#include <QList>
#include "../models/MusicItem.h"

class MusicScanner : public QObject
{
    Q_OBJECT

public:
    explicit MusicScanner(QObject *parent = nullptr);

    void scanDirectory(const QString &directoryPath, bool recursive = true);
    void cancelScan();
    bool isScanning() const;

signals:
    void scanStarted();
    void scanProgress(int currentFile, int totalFiles, const QString &currentFileName);
    void scanCompleted(int totalFound, const QList<MusicItem> &songs);
    void scanFailed(const QString &errorMessage);
    void scanCancelled();

private slots:
    void doScan();

private:
    QString m_targetDirectory;
    bool m_recursive = true;
    bool m_isScanning = false;
    bool m_cancelRequested = false;
};

#endif // MUSICSCANNER_H
