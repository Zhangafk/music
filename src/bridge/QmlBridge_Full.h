#ifndef QMLBRIDGE_FULL_H
#define QMLBRIDGE_FULL_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QTimer>
#include <QDateTime>
#include <QStringList>
#include <QAtomicInt>
#include <QSet>
#include <random>
// ✅ 使用miniaudio音频引擎（跨平台100%可靠！）
#include "../core/AudioPlayer.h"
#include "../core/MusicScanner.h"
#include "../core/LyricsParser.h"
#include "../core/OnlineLyricsService.h"
#include "../core/ai/BehaviorAnalyzer.h"
#include "../core/ai/BehaviorTracker.h"
#include "../core/ai/AIMusicAssistant.h"
#include "../core/ai/DeepSeekService.h"
#include "../core/OnlineMusicService.h"
#include "../core/CommentManager.h"
#include "../core/CacheManager.h"
#include "../core/auth/DatabaseService.h"
#include "../core/auth/AuthService.h"
#include "../core/player/Equalizer.h"
#include "../utils/ImageCacheManager.h"

class QmlBridge : public QObject {
    Q_OBJECT
    
    // Player properties with proper NOTIFY signals
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY playerStateChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY playerStateChanged)
    Q_PROPERTY(qreal position READ position NOTIFY positionChanged)
    Q_PROPERTY(qreal duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(qreal bufferedPosition READ bufferedPosition NOTIFY bufferedPositionChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(QString currentSongTitle READ currentSongTitle NOTIFY currentSongChanged)
    Q_PROPERTY(QString currentSongArtist READ currentSongArtist NOTIFY currentSongChanged)
    Q_PROPERTY(QString currentFilePath READ currentFilePath NOTIFY currentSongChanged)
    Q_PROPERTY(QString currentAlbumArt READ currentAlbumArt NOTIFY currentSongChanged)
    Q_PROPERTY(QString currentSongAlbum READ currentSongAlbum NOTIFY currentSongChanged)
    Q_PROPERTY(QString playModeIcon READ playModeIcon NOTIFY playModeChanged)
    
    // Recommendation properties
    Q_PROPERTY(QVariantList recommendationList READ recommendationList NOTIFY recommendationsUpdated)
    Q_PROPERTY(QVariantList recentPlayList READ recentPlayList NOTIFY recentPlaysUpdated)
    
    // Music scanner properties
    Q_PROPERTY(bool isScanning READ isScanning NOTIFY scanStateChanged)
    Q_PROPERTY(int scanProgressValue READ scanProgressValue NOTIFY scanProgressChanged)
    Q_PROPERTY(QString scanStatusText READ scanStatusText NOTIFY scanStatusTextChanged)
    
    // Scanned music library
    Q_PROPERTY(QVariantList scannedSongsList READ scannedSongsList NOTIFY scannedSongsUpdated)
    
    // AI recommendation properties
    Q_PROPERTY(QVariantList aiRecommendationList READ aiRecommendationList NOTIFY aiRecommendationsUpdated)
    Q_PROPERTY(QVariantList dailyRecommendationList READ dailyRecommendationList NOTIFY dailyRecommendationsUpdated)
    Q_PROPERTY(QString currentRecommendationReason READ currentRecommendationReason NOTIFY reasonChanged)
    Q_PROPERTY(bool isGeneratingRecommendations READ isGeneratingRecommendations NOTIFY generationStatusChanged)

    // Search state persistence
    Q_PROPERTY(QString lastSearchKeyword READ lastSearchKeyword WRITE setLastSearchKeyword NOTIFY lastSearchChanged)
    Q_PROPERTY(QVariantList lastSearchResults READ lastSearchResults NOTIFY lastSearchChanged)

    // Favorites system properties
    Q_PROPERTY(QVariantList favoritesList READ favoritesList NOTIFY favoritesUpdated)
    Q_PROPERTY(int favoritesCount READ favoritesCount NOTIFY favoritesCountChanged)
    Q_PROPERTY(QVariantMap favoritesStats READ favoritesStats NOTIFY statsUpdated)
    Q_PROPERTY(QStringList availableTags READ availableTags NOTIFY tagsChanged)
    
    // Play history properties
    Q_PROPERTY(QVariantList playHistoryList READ playHistoryList NOTIFY historyUpdated)
    Q_PROPERTY(QVariantMap historyStats READ historyStats NOTIFY historyStatsChanged)
    Q_PROPERTY(int totalPlayCount READ totalPlayCount NOTIFY totalPlayCountChanged)

    // Settings properties
    Q_PROPERTY(QString currentTheme READ currentTheme WRITE setCurrentTheme NOTIFY themeChanged)
    Q_PROPERTY(QString defaultMusicFolder READ defaultMusicFolder WRITE setDefaultMusicFolder NOTIFY folderChanged)
    Q_PROPERTY(int audioQuality READ audioQuality WRITE setAudioQuality NOTIFY qualityChanged)
    Q_PROPERTY(int defaultVolume READ defaultVolume WRITE setDefaultVolume NOTIFY volumeChanged)

    // Equalizer properties
    Q_PROPERTY(bool equalizerEnabled READ equalizerEnabled WRITE setEqualizerEnabled NOTIFY equalizerChanged)
    Q_PROPERTY(QString currentPreset READ currentPreset NOTIFY presetChanged)
    Q_PROPERTY(QVariantList equalizerBands READ equalizerBands NOTIFY bandsChanged)

    // Fullscreen lyrics properties
    Q_PROPERTY(bool isFullscreenLyrics READ isFullscreenLyrics WRITE setFullscreenLyrics NOTIFY fullscreenLyricsChanged)
    Q_PROPERTY(QString currentLyricLine READ currentLyricLine NOTIFY lyricLineChanged)
    Q_PROPERTY(QString previousLyricLine READ previousLyricLine NOTIFY lyricLineChanged)
    Q_PROPERTY(QString nextLyricLine READ nextLyricLine NOTIFY lyricLineChanged)
    Q_PROPERTY(QVariantList lyricsList READ lyricsList NOTIFY lyricsUpdated)
    Q_PROPERTY(int currentLyricIndex READ currentLyricIndex NOTIFY lyricLineChanged)
    Q_PROPERTY(bool hasLyrics READ hasLyrics NOTIFY lyricsUpdated)

    // Play queue properties
    Q_PROPERTY(QVariantList playQueue READ playQueue NOTIFY queueChanged)
    Q_PROPERTY(int queuePosition READ queuePosition NOTIFY queuePositionChanged)
    Q_PROPERTY(bool isQueueVisible READ isQueueVisible WRITE setQueueVisible NOTIFY queueVisibleChanged)

    // AI Music Assistant properties
    Q_PROPERTY(QObject* aiAssistant READ aiAssistant CONSTANT)
    Q_PROPERTY(QObject* deepSeekService READ deepSeekService CONSTANT)
    Q_PROPERTY(QObject* onlineMusicService READ onlineMusicService CONSTANT)
    Q_PROPERTY(QObject* behaviorTracker READ behaviorTracker CONSTANT)
    Q_PROPERTY(QObject* behaviorAnalyzer READ behaviorAnalyzer CONSTANT)
    Q_PROPERTY(QObject* commentManager READ commentManager CONSTANT)
    Q_PROPERTY(QObject* authService READ authService CONSTANT)

    // Online playlist (for continuous playback of daily/AI recommendations)
    Q_PROPERTY(bool isOnlinePlaylistActive READ isOnlinePlaylistActive NOTIFY onlinePlaylistChanged)
    Q_PROPERTY(int onlineQueueIndex READ onlineQueueIndex NOTIFY onlinePlaylistChanged)
    Q_PROPERTY(QString currentOnlineSongId READ currentOnlineSongId NOTIFY currentSongChanged)

public:
    explicit QmlBridge(QObject *parent = nullptr);
    ~QmlBridge();

    // Player state getters
    bool isPlaying() const;
    bool isPaused() const;
    qreal position() const;
    qreal duration() const;
    qreal bufferedPosition() const;
    int volume() const;
    void setVolume(int vol);
    QString currentSongTitle() const;
    QString currentSongArtist() const;
    QString currentFilePath() const;
    QString currentAlbumArt() const;
    QString currentSongAlbum() const;
    QString playModeIcon() const;

    // Data model getters
    QVariantList recommendationList() const;
    QVariantList recentPlayList() const;

    // Music scanner getters
    bool isScanning() const;
    int scanProgressValue() const;
    QString scanStatusText() const;

    // Scanned songs getter
    QVariantList scannedSongsList() const;

    // AI recommendation getters
    QVariantList aiRecommendationList() const;
    QVariantList dailyRecommendationList() const;
    QString currentRecommendationReason() const;
    bool isGeneratingRecommendations() const;

    // Search state getters/setters
    QString lastSearchKeyword() const;
    QVariantList lastSearchResults() const;
    Q_INVOKABLE void setLastSearchKeyword(const QString &keyword);

    // Favorites system getters
    QVariantList favoritesList() const;
    int favoritesCount() const;
    QVariantMap favoritesStats() const;
    QStringList availableTags() const;
    Q_INVOKABLE bool isFavorite(const QString &songId) const;

    // Play history getters
    QVariantList playHistoryList() const;
    QVariantMap historyStats() const;
    int totalPlayCount() const;

    // Online playlist getters
    bool isOnlinePlaylistActive() const { return m_isOnlinePlaylistActive; }
    int onlineQueueIndex() const { return m_onlineQueueIndex; }
    QString currentOnlineSongId() const { return m_currentOnlineSongId; }
    
    // Settings getters/setters
    QString currentTheme() const;
    void setCurrentTheme(const QString &theme);
    QString defaultMusicFolder() const;
    void setDefaultMusicFolder(const QString &folder);
    int audioQuality() const;
    void setAudioQuality(int quality);
    int defaultVolume() const;
    void setDefaultVolume(int volume);

    // Equalizer methods
    bool equalizerEnabled() const;
    void setEqualizerEnabled(bool enabled);
    QString currentPreset() const;
    Q_INVOKABLE void applyEqualizerPreset(const QString &presetName);
    Q_INVOKABLE void resetEqualizer();
    Q_INVOKABLE void setEqualizerBandGain(int bandIndex, float gainDB);
    Q_INVOKABLE float getEqualizerBandGain(int bandIndex) const;
    QVariantList equalizerBands() const;

    // Fullscreen lyrics methods
    bool isFullscreenLyrics() const;
    Q_INVOKABLE void setFullscreenLyrics(bool visible);
    QString currentLyricLine() const;
    QString previousLyricLine() const;
    QString nextLyricLine() const;

    // Play queue methods
    QVariantList playQueue() const;
    int queuePosition() const;
    bool isQueueVisible() const;
    void setQueueVisible(bool visible);
    Q_INVOKABLE void addToQueue(const QString &title, const QString &artist, int duration, const QString &filePath);
    Q_INVOKABLE void removeFromQueue(int index);
    Q_INVOKABLE void clearQueue();
    Q_INVOKABLE void moveQueueItem(int fromIndex, int toIndex);
    Q_INVOKABLE int shuffleQueue();
    Q_INVOKABLE void playQueueItem(int index);
    Q_INVOKABLE void playFromQueueIndex(int index);
    Q_INVOKABLE bool saveQueueAsPlaylist(const QString &playlistName);

    // AI Music Assistant methods
    QObject* aiAssistant() const;

    // DeepSeek AI Service methods
    QObject* deepSeekService() const;

    // Online Music Service methods
    QObject* onlineMusicService() const;

    QObject* behaviorTracker() const;
    QObject* behaviorAnalyzer() const;
    QObject* commentManager() const;
    QObject* authService() const;
    
    // Image Cache Manager methods
    QObject* imageCacheManager() const;

public slots:
    // Playback controls
    void play();
    void pause();
    void stop();
    void togglePlayPause();
    void nextTrack();
    void previousTrack();
    void seek(qreal position);
    
    // File loading (simulated for now)
    void loadFile(const QString &filePath);
    void loadTestAudio();  
    
    // Recommendations with real algorithm simulation
    void refreshRecommendations();
    void getRecommendationsForUser(const QString &userId);
    
    // Recent plays management
    void addToRecentPlays(const QString &title, const QString &artist, int duration,
                           const QString &filePath = "", const QString &songId = "");
    void clearRecentPlays();
    
    // Music library scanning
    void scanMusicLibrary(const QString &directoryPath);
    void cancelScan();
    
void cyclePlayMode();
    void downloadCurrentSong();
    
    // Play scanned song by index
    void playScannedSong(int index);
    
    // Play a song with specified metadata (for recommendations, etc.)
    void playSongWithInfo(const QString &filePath, const QString &title, const QString &artist, int duration);

    // Play online song by URL (for online music streaming)
    void playOnlineSong(const QString &url, const QString &title, const QString &artist, const QString &coverUrl, const QString &songId = "");

private:
    // 2026-05-17 FIX: 手动处理HTTP 302重定向的在线下载
    void startOnlineDownload(const QString &url, const QString &title, const QString &artist, const QString &coverUrl, int redirectCount);

public:
    // Search online music
    Q_INVOKABLE void searchOnlineMusic(const QString &keyword);
    Q_INVOKABLE void searchOnlineMusicByEmotion(const QString &emotion);

    // Online playlist management (continuous playback for daily/AI recommendations)
    Q_INVOKABLE void playOnlinePlaylist(const QVariantList &songs, int startIndex = 0);
    Q_INVOKABLE void clearOnlinePlaylist();

    // Play from recent plays / favorites by index
    Q_INVOKABLE void playFromRecentPlays(int index);
    Q_INVOKABLE void playFromFavorites(int index);

    // DeepSeek AI configuration
    Q_INVOKABLE void setDeepSeekApiKey(const QString &key);
    Q_INVOKABLE void setDeepSeekBaseUrl(const QString &url);
    Q_INVOKABLE void setOnlineMusicApiServer(const QString &url);
    Q_INVOKABLE QString getDeepSeekApiKey() const;

    // Cover image caching (download online covers to local file for reliable display)
    Q_INVOKABLE QString getCachedCoverUrl(const QString &originalUrl);
    Q_INVOKABLE void prefetchCovers(const QVariantList &songs);
    
    // AI recommendations
    Q_INVOKABLE void generateAIRecommendations();
    Q_INVOKABLE void generateDailyRecommendations();
    Q_INVOKABLE void generateEmotionRecommendations(const QString &emotion);
    Q_INVOKABLE void generateRecommendationsByCategory(const QString &category);
    Q_INVOKABLE void refreshAllRecommendations();

    // 专辑搜索标记 - 防止专辑搜索结果污染推荐列表
    Q_INVOKABLE void setAlbumSearchActive(bool active) { m_isAlbumSearch = active; }
    Q_INVOKABLE bool isAlbumSearchActive() const { return m_isAlbumSearch; }
    
    // Favorites management
    Q_INVOKABLE void addToFavorites(const QString &title, const QString &artist, int duration,
                                     const QString &filePath = "", const QString &songId = "",
                                     const QString &albumArt = "");
    Q_INVOKABLE void removeFromFavorites(const QString &songId);
    Q_INVOKABLE void toggleFavorite(const QString &title, const QString &artist, int duration,
                                     const QString &filePath = "", const QString &songId = "",
                                     const QString &albumArt = "");
    Q_INVOKABLE void clearAllFavorites();
    
    // Smart filtering
    Q_INVOKABLE void filterByTag(const QString &tag);
    Q_INVOKABLE void clearFilter();

    // Batch operations
    Q_INVOKABLE void removeSelectedFavorites(const QVariantList &selectedIds);
    
    // Play history management
    Q_INVOKABLE void addToHistory(const QString &title, const QString &artist, int duration, const QString &filePath = "", const QString &source = "manual", const QString &albumArt = "", const QString &songId = "");
    Q_INVOKABLE void clearPlayHistory();
    Q_INVOKABLE void removeFromHistory(const QString &historyId);
    Q_INVOKABLE void exportHistory();
    
    // Lyrics management
    Q_INVOKABLE void loadLyrics(const QString &filePath);
    Q_INVOKABLE void loadLyricsForCurrentSong();
    Q_INVOKABLE void searchOnlineLyrics(const QString &title, const QString &artist);
    QVariantList lyricsList() const;
    int currentLyricIndex() const;
    bool hasLyrics() const;
    
    // Settings management
    Q_INVOKABLE void saveAllSettings();
    Q_INVOKABLE void loadAllSettings();
    Q_INVOKABLE void resetToDefaults();
    Q_INVOKABLE void clearCache();

    // Toast notification helpers
    Q_INVOKABLE void showToastSuccess(const QString &msg);
    Q_INVOKABLE void showError(const QString &msg);
    Q_INVOKABLE void showWarning(const QString &msg);
    Q_INVOKABLE void showInfo(const QString &msg);

signals:
    void playerStateChanged();
    void positionChanged(qreal position);
    void durationChanged(qreal duration);
    void bufferedPositionChanged(qreal bufferedPosition);
    void volumeChanged(int volume);
    void currentSongChanged();
    void recommendationsUpdated();
    void recentPlaysUpdated();
    
    // Music scanner signals
    void scanStateChanged();
    void scanProgressChanged(int progress);
    void scanStatusTextChanged(const QString &status);
    void scanCompleted(int count, const QVariantList &songList);
    void scanError(const QString &errorMessage);
    void scanCancelled();
    void scannedSongsUpdated();
    
    // AI recommendation signals
    void aiRecommendationsUpdated();
    void dailyRecommendationsUpdated();
    void reasonChanged(QString reason);
    void generationStatusChanged(bool isGenerating);
    void aiErrorOccurred(const QString &errorMessage);
    
    // Favorites signals
    void favoritesUpdated();
    void favoritesCountChanged(int count);
    void statsUpdated(QVariantMap stats);
    void tagsChanged(QStringList tags);
    void favoriteToggled(QString songId, bool isFavorite);
    
    // History signals
    void historyUpdated();
    void historyStatsChanged(QVariantMap stats);
    void totalPlayCountChanged(int count);
    
    // Settings signals
    void themeChanged(QString theme);
    void folderChanged(QString folder);
    void qualityChanged(int quality);
    void settingsReset();

    // Equalizer signals
    void equalizerChanged();
    void presetChanged();
    void bandsChanged();

    // Fullscreen lyrics signals
    void fullscreenLyricsChanged(bool visible);
    void lyricLineChanged();
    void lyricsUpdated();

    // Play queue signals
    void queueChanged();
    void queuePositionChanged(int position);
    void queueVisibleChanged(bool visible);

    // Online playlist signals
    void onlinePlaylistChanged();

    // Play mode
    void playModeChanged();

    // Search state persistence
    void lastSearchChanged();

    void errorOccurred(const QString &errorMessage);
    void logMessage(const QString &message);

    // Online music signals
    void onlineSearchCompleted(const QVariantList &songs);
    void onlineSearchFailed(const QString &error);
    void onlineSongUrlReady(const QString &songId, const QString &url);

    // DeepSeek AI signals
    void aiChatResponse(const QString &response, bool isComplete);
    void aiEmotionAnalyzed(const QString &emotion, double score, const QString &description);
    void aiRecommendationsReady(const QVariantList &songs, const QString &reason);

    // Toast notification signals
    void showToastRequested(const QString &message, const QString &type);
    void success(const QString &message);
    void error(const QString &message);
    void warning(const QString &message);
    void info(const QString &message);

private:
    // Player state
    bool m_isPlaying = false;
    bool m_isPaused = false;
    qreal m_position = 0;
    qreal m_duration = 240;  // Default 4 minutes demo
    qreal m_bufferedPosition = 0;  // Buffered position for streaming
    int m_volume = 70;
    QString m_currentSongTitle = "Not Playing";
    QString m_currentSongArtist = "Unknown Artist";
    QString m_currentFilePath = "";
    QString m_currentAlbumArt = "";
    QString m_currentSongAlbum = "";
    int m_playMode = 0;
    
    // Data models
    QVariantList m_recommendationList;
    QVariantList m_recentPlayList;
    
    // Playlist management (FIX: shared index for next/previous)
    int m_currentTrackIndex = 0;
    QStringList m_playlistTitles;
    QStringList m_playlistArtists;
    QList<qreal> m_playlistDurations;
    
    // Timer for position updates
    QTimer *m_positionTimer = nullptr;
    
    // Music scanner
    MusicScanner *m_musicScanner = nullptr;
    int m_scanProgressValue = 0;
    QString m_scanStatusText = "就绪";
    
    // miniaudio音频播放器（✅ 100%可靠的跨平台音频引擎）
    AudioPlayer *m_audioPlayer = nullptr;  // miniaudio播放器实例
    
    // Scanned songs storage
    QVariantList m_scannedSongsList;
    
    // AI recommendation engine
    BehaviorAnalyzer *m_behaviorAnalyzer = nullptr;
    CommentManager *m_commentManager = nullptr;
    DatabaseService *m_databaseService = nullptr;
    AuthService *m_authService = nullptr;
    BehaviorTracker *m_behaviorTracker = nullptr;
    AIMusicAssistant *m_aiAssistant = nullptr;  // AI音乐助手
    DeepSeekService *m_deepSeekService = nullptr;  // DeepSeek AI服务
    OnlineMusicService *m_onlineMusicService = nullptr;  // 在线音乐服务
    CacheManager *m_cacheManager = nullptr;  // L1内存+L2 Redis缓存管理器
    QNetworkAccessManager *m_networkManager = nullptr;  // HTTP下载管理器
    QNetworkReply *m_activeDownload = nullptr;  // 当前活跃下载
    ImageCacheManager *m_imageCacheManager = nullptr;  // 图片缓存管理器

    QVariantList m_aiRecommendationList;
    QVariantList m_dailyRecommendationList;
    QString m_dailyRecommendationDate;  // 缓存日期，每天只生成一次
    QString m_currentRecommendationReason;
    bool m_isGeneratingRecommendations = false;
    bool m_isAlbumSearch = false;  // 标记当前搜索是否来自专辑页面（不污染推荐列表）
    bool m_isDailyRecSearch = false;  // 标记当前搜索是否来自每日推荐（不污染AI推荐列表）
    bool m_isUserSearch = false;  // 标记当前搜索是否来自用户主动搜索（不污染任何推荐列表）
    bool m_isEmotionRecSearch = false; // 标记当前搜索是否来自情绪推荐

    // 异步搜索完成追踪（替代6秒QTimer超时）
    QAtomicInt m_pendingSearchCount;
    int m_totalSearchCount = 0;
    QTimer *m_searchTimeoutTimer = nullptr;  // 搜索超时定时器（可取消）

    // AI推荐缓存（当天有效）
    QString m_aiRecommendationDate;
    QVariantList m_cachedAIRecommendations;

    // 情绪推荐缓存
    QString m_lastEmotionType;
    QVariantList m_emotionRecommendationList;

    // Recommendation categories
    QVariantList m_basedOnHistoryList;    // 基于最近播放
    QVariantList m_discoveryList;         // 为你发现
    QVariantList m_hotRecommendationsList; // 热门推荐

    // Search state persistence
    QString m_lastSearchKeyword;
    QVariantList m_lastSearchResults;
    
    // Favorites storage
    QVariantList m_favoritesList;
    QStringList m_availableTags;  // All unique tags from favorites
    QString m_currentFilterTag = "";  // Current active filter
    
    // Favorites statistics cache
    QVariantMap m_favoritesStats;
    
    // Play history storage
    QVariantList m_playHistoryList;  // Full history (all time)
    QVariantMap m_historyStats;
    
    // Settings storage (using QSettings internally)
    QString m_currentTheme = "dark";
    QString m_defaultMusicFolder = "";
    int m_audioQuality = 128;  // kbps
    int m_defaultVolume = 80;

    // Equalizer
    Equalizer *m_equalizer = nullptr;

    // Lyrics parser
    LyricsParser *m_lyricsParser = nullptr;
    int m_currentLyricIndex = -1;
    QString m_currentOnlineSongId = ""; // 当前在线歌曲的网易云songId，用于获取歌词
    QString m_currentEqPreset = "Flat";

    // Online lyrics service (hybrid mode: local + online)
    OnlineLyricsService *m_onlineLyricsService = nullptr;

    // Fullscreen lyrics
    bool m_isFullscreenLyrics = false;
    QString m_currentLyricLine = "";
    QString m_previousLyricLine = "";
    QString m_nextLyricLine = "";

    // Play queue
    QVariantList m_playQueue;
    int m_queuePosition = -1;
    bool m_isQueueVisible = false;

    // Online playlist (for continuous playback of recommendations)
    QVariantList m_onlinePlayQueue;
    int m_onlineQueueIndex = -1;
    bool m_isOnlinePlaylistActive = false;

    // Favorites persistence helpers
    void loadFavoritesForUser(int userId);
    void saveFavoritesToDisk();
    QString favoritesFilePath(int userId) const;

    // Helper methods
    void initializeTestData();
    void initializePlaylist();
    void updateCurrentTrackInfo();
    void emitAllStateSignals();
    
    // Lyrics helpers
    void ensureLyricsParser();
    void updateLyricLineProperties();
    
    // AI recommendation helpers
    void startOnlineSearch(const QStringList &keywords, bool isDaily);
    void sortAndEmitRecommendations();
    QStringList buildFallbackKeywords();
    QStringList buildTimeAwareKeywords();
    QVariantList buildSearchableRecommendationList(const QVariantList &songs);
    void cleanupFinishedSearch();
    
    // Favorites helpers
    QStringList generateSmartTags(const QString &title, const QString &artist, int duration);
    void updateFavoritesStats();
    void updateAvailableTags();
    
    // Play history helpers
    QVariantMap createHistoryItem(const QString &title, const QString &artist, int duration,
                                     const QString &filePath, const QString &source, int playCount,
                                     const QString &albumArt = "", const QString &songId = "");
    void updateHistoryStats();
};

#endif // QMLBRIDGE_FULL_H
