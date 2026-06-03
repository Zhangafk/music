#ifndef LIBRARYTAB_H
#define LIBRARYTAB_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QMenu>
#include "../models/MusicItem.h"
#include "core/DataManager.h"
#include "core/MusicScanner.h"
#include "core/GenreTagger.h"

class LibraryTab : public QWidget
{
    Q_OBJECT

public:
    explicit LibraryTab(QWidget *parent = nullptr);

    void setDataManager(DataManager *manager);
    void setMusicScanner(MusicScanner *scanner);
    void setGenreTagger(GenreTagger *tagger);
    void refreshSongList();

signals:
    void songSelected(const MusicItem &song);

private slots:
    void onScanClicked();
    void onSelectFolderClicked();
    void onSongDoubleClicked(int row, int column);
    void onCustomContextMenuRequested(const QPoint &pos);
    void onTagSongActionTriggered();
    void onScanProgress(int current, int total, const QString &fileName);
    void onScanCompleted(int totalFound, const QList<MusicItem> &songs);

private:
    void setupUI();
    void populateTable(const QList<MusicItem> &songs);
    void showTagDialog(const MusicItem &song);

    DataManager *m_dataManager = nullptr;
    MusicScanner *m_musicScanner = nullptr;
    GenreTagger *m_genreTagger = nullptr;

    QTableWidget *m_songTable = nullptr;
    QPushButton *m_scanBtn = nullptr;
    QPushButton *m_selectFolderBtn = nullptr;
    QLineEdit *m_folderPathEdit = nullptr;
    QLabel *m_statusLabel = nullptr;
    QString m_currentFolderPath;
    MusicItem m_contextMenuSong;
};

#endif // LIBRARYTAB_H
