#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include "widgets/BottomTabBar.h"
#include "widgets/PlayerControlBar.h"
#include "widgets/HomeTab.h"
#include "widgets/LibraryTab.h"
#include "widgets/RecommendTab.h"
#include "widgets/SettingsTab.h"
#include "core/AudioPlayer_qt5.h"
#include "core/DataManager.h"
#include "core/MusicScanner.h"
#include "core/GenreTagger.h"
#include "core/Recommender.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void showEvent(QShowEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onTabChanged(BottomTabBar::TabIndex index);
    void onSongSelected(const MusicItem &song);
    void onPlayPauseClicked();
    void onStopClicked();
    void onNextClicked();
    void onPreviousClicked();
    void onScanCompleted(int totalFound, const QList<MusicItem> &songs);
    void onError(const QString &message);

private:
    void setupUI();
    void setupConnections();
    void initializeServices();
    void applyGlobalStyle();
    void showWelcomeIfNeeded();

    QStackedWidget *m_stackWidget = nullptr;
    BottomTabBar *m_bottomTabBar = nullptr;
    PlayerControlBar *m_playerControlBar = nullptr;

    HomeTab *m_homeTab = nullptr;
    LibraryTab *m_libraryTab = nullptr;
    RecommendTab *m_recommendTab = nullptr;
    SettingsTab *m_settingsTab = nullptr;

    AudioPlayer *m_audioPlayer = nullptr;
    DataManager *m_dataManager = nullptr;
    MusicScanner *m_musicScanner = nullptr;
    GenreTagger *m_genreTagger = nullptr;
    Recommender *m_recommender = nullptr;

    QList<MusicItem> m_currentPlaylist;
    int m_currentPlaylistIndex = -1;
};

#endif // MAINWINDOW_H
