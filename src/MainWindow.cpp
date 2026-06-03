#include "MainWindow.h"
#include <QVBoxLayout>
#include <QMessageBox>
#include <QCloseEvent>
#include <QShowEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUI();
    setupConnections();
    initializeServices();
    applyGlobalStyle();
}

MainWindow::~MainWindow()
{
    if (m_dataManager) {
        m_dataManager->saveAll();
    }

    if (m_audioPlayer) {
        m_audioPlayer->cleanup();
    }
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    showWelcomeIfNeeded();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_dataManager) {
        m_dataManager->saveAll();
    }

    event->accept();
}

void MainWindow::setupUI()
{
    setWindowTitle(QStringLiteral("MelodyMind"));
    setMinimumSize(900, 700);
    resize(1024, 768);

    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    m_stackWidget = new QStackedWidget(this);

    m_homeTab = new HomeTab(this);
    m_libraryTab = new LibraryTab(this);
    m_recommendTab = new RecommendTab(this);
    m_settingsTab = new SettingsTab(this);

    m_stackWidget->addWidget(m_homeTab);
    m_stackWidget->addWidget(m_libraryTab);
    m_stackWidget->addWidget(m_recommendTab);
    m_stackWidget->addWidget(m_settingsTab);

    mainLayout->addWidget(m_stackWidget, 1);

    m_bottomTabBar = new BottomTabBar(this);
    mainLayout->addWidget(m_bottomTabBar);

    m_playerControlBar = new PlayerControlBar(this);
    mainLayout->addWidget(m_playerControlBar);
}

void MainWindow::setupConnections()
{
    connect(m_bottomTabBar, &BottomTabBar::tabChanged,
            this, &MainWindow::onTabChanged);

    connect(m_playerControlBar, &PlayerControlBar::playPauseClicked,
            this, &MainWindow::onPlayPauseClicked);
    connect(m_playerControlBar, &PlayerControlBar::stopClicked,
            this, &MainWindow::onStopClicked);
    connect(m_playerControlBar, &PlayerControlBar::nextClicked,
            this, &MainWindow::onNextClicked);
    connect(m_playerControlBar, &PlayerControlBar::previousClicked,
            this, &MainWindow::onPreviousClicked);

    connect(m_libraryTab, &LibraryTab::songSelected,
            this, &MainWindow::onSongSelected);
    connect(m_recommendTab, &RecommendTab::songSelected,
            this, &MainWindow::onSongSelected);
}

void MainWindow::initializeServices()
{
    m_dataManager = new DataManager(this);
    if (!m_dataManager->initialize()) {
        QMessageBox::warning(this, QStringLiteral("初始化警告"),
                             QStringLiteral("部分数据加载失败，应用将使用默认设置。"));
    }

    m_audioPlayer = new AudioPlayer(this);
    if (!m_audioPlayer->initialize()) {
        QMessageBox::critical(this, QStringLiteral("错误"),
                             QStringLiteral("音频引擎初始化失败，播放功能将不可用。"));
    }

    m_musicScanner = new MusicScanner(this);
    m_genreTagger = new GenreTagger(this);
    m_recommender = new Recommender(this);

    connect(m_musicScanner, &MusicScanner::scanCompleted,
            this, &MainWindow::onScanCompleted);
    connect(m_musicScanner, &MusicScanner::scanFailed,
            this, &MainWindow::onError);

    m_libraryTab->setDataManager(m_dataManager);
    m_libraryTab->setMusicScanner(m_musicScanner);
    m_libraryTab->setGenreTagger(m_genreTagger);

    m_homeTab->setAudioPlayer(m_audioPlayer);
    m_homeTab->setDataManager(m_dataManager);

    m_recommendTab->setDataManager(m_dataManager);
    m_recommendTab->setRecommender(m_recommender);

    m_settingsTab->setDataManager(m_dataManager);

    m_playerControlBar->setAudioPlayer(m_audioPlayer);

    m_currentPlaylist = m_dataManager->musicLibrary();
}

void MainWindow::applyGlobalStyle()
{
    QFile styleFile(":/styles.qss");
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString globalStyle = QString::fromUtf8(styleFile.readAll());
        setStyleSheet(globalStyle);
        styleFile.close();
    } else {
        QString globalStyle = R"(
            QMainWindow {
                background-color: #F5F1E8;
            }
            QWidget {
                font-family: "Microsoft YaHei UI", "Segoe UI", sans-serif;
                color: #2C2C2C;
            }
            QStackedWidget {
                background-color: #F5F1E8;
            }
        )";
        setStyleSheet(globalStyle);
    }
}

void MainWindow::showWelcomeIfNeeded()
{
    if (m_dataManager && m_dataManager->musicLibrary().isEmpty()) {
        QMessageBox::information(this, QString::fromUtf8("欢迎使用 MelodyMind 🎵"),
                                 QString::fromUtf8("检测到您的音乐库为空。\n\n")
                                 + QString::fromUtf8("请点击底部的「音乐库」Tab，\n")
                                 + QString::fromUtf8("选择文件夹开始扫描您的音乐！"));
    }
}

void MainWindow::onTabChanged(BottomTabBar::TabIndex index)
{
    m_stackWidget->setCurrentIndex(static_cast<int>(index));

    if (index == BottomTabBar::TabIndex::Recommend) {
        m_recommendTab->refreshRecommendations();
    }
}

void MainWindow::onSongSelected(const MusicItem &song)
{
    if (m_audioPlayer->loadFile(song.filePath())) {
        m_bottomTabBar->setCurrentIndex(BottomTabBar::TabIndex::Home);
        m_homeTab->displaySong(song);
        m_audioPlayer->play();
        m_playerControlBar->updateSongInfo(song);
    }
}

void MainWindow::onPlayPauseClicked()
{
    if (m_audioPlayer->isPlaying()) {
        m_audioPlayer->pause();
    } else if (m_audioPlayer->isPaused()) {
        m_audioPlayer->play();
    } else {
        if (!m_currentPlaylist.isEmpty() && m_currentPlaylistIndex >= 0) {
            MusicItem song = m_currentPlaylist[m_currentPlaylistIndex];
            if (m_audioPlayer->loadFile(song.filePath())) {
                m_audioPlayer->play();
            }
        }
    }
}

void MainWindow::onStopClicked()
{
    m_audioPlayer->stop();
}

void MainWindow::onNextClicked()
{
    if (!m_currentPlaylist.isEmpty()) {
        m_currentPlaylistIndex = (m_currentPlaylistIndex + 1) % m_currentPlaylist.size();
        onSongSelected(m_currentPlaylist[m_currentPlaylistIndex]);
    }
}

void MainWindow::onPreviousClicked()
{
    if (!m_currentPlaylist.isEmpty()) {
        m_currentPlaylistIndex = (m_currentPlaylistIndex - 1 + m_currentPlaylist.size()) % m_currentPlaylist.size();
        onSongSelected(m_currentPlaylist[m_currentPlaylistIndex]);
    }
}

void MainWindow::onScanCompleted(int totalFound, const QList<MusicItem> &songs)
{
    Q_UNUSED(totalFound)
    Q_UNUSED(songs)

    m_currentPlaylist = m_dataManager->musicLibrary();
    m_currentPlaylistIndex = 0;
}

void MainWindow::onError(const QString &message)
{
    QMessageBox::warning(this, QStringLiteral("错误"), message);
}
