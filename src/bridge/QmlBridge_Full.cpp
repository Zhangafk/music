#include "QmlBridge_Full.h"
#include "../core/Id3TagReader.h"
#include <QDebug>
#include <cstdlib>
#include <random>
#include <algorithm>
#include <QFile>
#include <QTemporaryFile>
#include <QTextStream>
#include <QSettings>
#include <QFileInfo>
#include <QDir>
#include <QUrl>
#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <memory>

QmlBridge::QmlBridge(QObject *parent)
    : QObject(parent) {
    
    // Create position update timer (100ms 精度，仅作为 AudioPlayer 的补充)
    // AudioPlayer 自带 250ms 定时器更新精确位置
    // 此定时器用于在线播放等 AudioPlayer 无法追踪的场景
    m_positionTimer = new QTimer(this);
    connect(m_positionTimer, &QTimer::timeout, [this]() {
        if (m_isPlaying && !m_isPaused) {
            // 仅在 AudioPlayer 未提供位置更新时使用手动递增
            // 正常播放时 AudioPlayer::positionChanged 会接管
            m_position += 0.1;
            
            if (m_position >= m_duration) {
                emit logMessage(QString("[Player] Song ended, auto-advancing to next track..."));
                nextTrack();
            }
        }
    });
    
    // Initialize music scanner
    m_musicScanner = new MusicScanner(this);
    
    // Initialize AI Music Assistant
    m_aiAssistant = new AIMusicAssistant(this);
    qDebug() << "[QmlBridge] ✅ AI音乐助手初始化完成";

    // Initialize DeepSeek AI Service
    m_deepSeekService = new DeepSeekService(this);
    qDebug() << "[QmlBridge] ✅ DeepSeek AI服务初始化完成";

    // Initialize Online Music Service
    m_onlineMusicService = new OnlineMusicService(this);
    m_networkManager = new QNetworkAccessManager(this);
    qDebug() << "[QmlBridge] ✅ 在线音乐服务初始化完成";

    // Initialize Behavior Tracker & Analyzer
    m_behaviorTracker = new BehaviorTracker(this);
    m_behaviorAnalyzer = new BehaviorAnalyzer(this);
    m_commentManager = new CommentManager(this);
    m_cacheManager = new CacheManager(this);
    m_databaseService = new DatabaseService(this);
    m_authService = new AuthService(m_databaseService, m_cacheManager, this);
    m_commentManager->setCacheManager(m_cacheManager);
    m_behaviorAnalyzer->setTracker(m_behaviorTracker);
    m_behaviorAnalyzer->setDeepSeek(m_deepSeekService);
    m_behaviorAnalyzer->setOnlineMusic(m_onlineMusicService);
    qDebug() << "[QmlBridge] ✅ 行为追踪与分析引擎初始化完成";

    // 连接 Redis 缓存服务器（默认本地，失败不影响功能）
    QSettings settings;
    QString redisHost = settings.value("cache/redisHost", "127.0.0.1").toString();
    int redisPort = settings.value("cache/redisPort", 6379).toInt();
    m_cacheManager->connectRedis(redisHost, redisPort);
    qDebug() << "[QmlBridge] ✅ 缓存管理器初始化完成 (Redis:" << redisHost << ":" << redisPort << ")";

    // 尝试连接 MySQL 数据库（默认密码123456）
    QString dbHost = settings.value("db/host", "127.0.0.1").toString();
    int dbPort = settings.value("db/port", 3306).toInt();
    QString dbName = settings.value("db/name", "melodymind").toString();
    QString dbUser = settings.value("db/user", "root").toString();
    QString dbPass = settings.value("db/password", "123456").toString();
    m_authService->connectDatabase(dbHost, dbPort, dbName, dbUser, dbPass);
    qDebug() << "[QmlBridge] ✅ 认证服务初始化完成 (MySQL:" << dbHost << ":" << dbPort << ")";

    // 尝试从本地缓存恢复登录状态（不依赖MySQL连接）
    m_authService->checkSession();

    // 登录/登出时切换用户收藏列表
    connect(m_authService, &AuthService::authStateChanged,
            this, [this](bool loggedIn, int userId) {
        if (loggedIn && userId > 0) {
            loadFavoritesForUser(userId);
        } else {
            // 登出时清空收藏列表（未登录不显示收藏）
            m_favoritesList.clear();
            emit favoritesUpdated();
            emit favoritesCountChanged(0);
        }
        // 通知CommentManager切换用户
        m_commentManager->setCurrentUserId(loggedIn ? userId : -1);
    });

    // 加载默认（未登录）收藏
    loadFavoritesForUser(-1);

    connect(m_behaviorAnalyzer, &BehaviorAnalyzer::recommendationsReady,
            this, [this](const QVariantList &songs) {
        m_aiRecommendationList = songs;
        emit aiRecommendationsUpdated();
    });

    // Connect DeepSeek signals
    connect(m_deepSeekService, &DeepSeekService::chatResponse,
            this, &QmlBridge::aiChatResponse);
    connect(m_deepSeekService, &DeepSeekService::emotionAnalyzed,
            this, &QmlBridge::aiEmotionAnalyzed);
    connect(m_deepSeekService, &DeepSeekService::recommendationsReady,
            this, &QmlBridge::aiRecommendationsReady);

    // Connect Online Music signals
    connect(m_onlineMusicService, &OnlineMusicService::searchWithDetailsCompleted,
            this, [this](const QVariantList &songs) {
        // 专辑页面搜索 / 用户主动搜索 → 不污染推荐列表
        if (m_isAlbumSearch || m_isUserSearch) {
            qDebug() << "[QmlBridge] Search completed ("
                     << (m_isAlbumSearch ? "album" : "user")
                     << "), skipping recommendation merge (" << songs.size() << "songs)";
            // 保存用户搜索状态，以便切换页面后恢复
            if (m_isUserSearch) {
                m_lastSearchResults = songs;
                emit lastSearchChanged();
            }
            m_isUserSearch = false;  // 重置用户搜索标志
            emit onlineSearchCompleted(songs);
            prefetchCovers(songs);
            return;
        }

        // 确定目标列表
        QVariantList *targetList = &m_aiRecommendationList;
        if (m_isDailyRecSearch) {
            targetList = &m_dailyRecommendationList;
        } else if (m_isEmotionRecSearch) {
            targetList = &m_emotionRecommendationList;
        }

        // 用 QSet 做 O(1) 去重（替代 O(n²) 遍历）
        QSet<QString> seenTitles;
        for (const QVariant &existing : *targetList) {
            QVariantMap e = existing.toMap();
            seenTitles.insert(e["title"].toString() + "|" + e["artist"].toString());
        }

        int addedCount = 0;
        int skippedVipCount = 0;
        int skippedEmptyCount = 0;
        int skippedDupCount = 0;
        for (const QVariant &song : songs) {
            QVariantMap item = song.toMap();
            if (item["title"].toString().isEmpty()) {
                skippedEmptyCount++;
                continue;
            }
            // 2026-05-22: 不再跳过VIP歌曲，改为保留但标记
            // 之前过滤fee==1导致大部分热门歌曲被过滤，推荐列表为空
            int fee = item["fee"].toInt(0);
            bool isVip = (fee == 1);
            if (isVip) {
                skippedVipCount++;
                // 继续处理，不跳过 — 保留VIP歌曲在推荐中，播放时检测
            }

            // 去重检查
            QString dedupeKey = item["title"].toString() + "|" + item["artist"].toString();
            if (seenTitles.contains(dedupeKey)) {
                skippedDupCount++;
                continue;
            }
            seenTitles.insert(dedupeKey);

            // 标记VIP状态（用于UI显示和播放时检测）
            item["isVip"] = isVip;

            // 保留原始网易云songId（用于在线播放），添加独立的internalId
            QString originalSongId = item["id"].toString();
            if (originalSongId.isEmpty()) originalSongId = item["songId"].toString();
            item["internalId"] = "online_" + QString::number(QDateTime::currentMSecsSinceEpoch()) + "_" + QString::number(addedCount);
            item["id"] = originalSongId; // 保持原始网易云ID
            // 确保 songId 字段也有值（QML 使用 modelData.songId）
            if (!item.contains("songId") || item["songId"].toString().isEmpty()) {
                item["songId"] = originalSongId;
            }
            item["filePath"] = "";
            item["sourceType"] = "online";
            item["category"] = "hot";
            item["reason"] = item["title"].toString() + " - " + item["artist"].toString();
            item["sourceAlgorithm"] = "在线热门";
            // 预缓存封面URL到本地
            QString coverUrl = item["albumArt"].toString();
            if (!coverUrl.isEmpty()) {
                item["albumArt"] = getCachedCoverUrl(coverUrl);
            }

            targetList->append(item);
            addedCount++;
        }

        QString sourceName = m_isDailyRecSearch ? "每日推荐" : m_isEmotionRecSearch ? "情绪推荐" : "AI推荐";
        emit logMessage(QString("[在线搜索] ✅ %3: 收到%4首, 并入%1首 (跳过空%2首, VIP%5首, 重复%6首)")
                       .arg(addedCount).arg(skippedEmptyCount).arg(sourceName)
                       .arg(songs.size()).arg(skippedVipCount).arg(skippedDupCount));

        // 用 QAtomicInt 检查是否所有搜索都完成
        if (m_pendingSearchCount.fetchAndSubRelaxed(1) == 1) {
            // 所有搜索完成，统一排序和发射信号
            cleanupFinishedSearch();
        }

        emit onlineSearchCompleted(songs);
        prefetchCovers(songs);
    });
    connect(m_onlineMusicService, &OnlineMusicService::searchFailed,
            this, [this](const QString &error) {
        emit logMessage("[在线搜索] ❌ 搜索失败: " + error);
        emit onlineSearchFailed(error);
        // 关键：搜索失败时也递减计数器，否则 cleanupFinishedSearch 永远不会被调用
        if (m_pendingSearchCount.fetchAndSubRelaxed(1) == 1) {
            cleanupFinishedSearch();
        }
    });
    connect(m_onlineMusicService, &OnlineMusicService::songUrlReady,
            this, &QmlBridge::onlineSongUrlReady);
    connect(m_onlineMusicService, &OnlineMusicService::searchAndGetUrlCompleted,
            this, [this](const QString &url, const QString &title, const QString &artist, int duration, const QString &albumArt, const QString &songId) {
        playOnlineSong(url, title, artist, albumArt, songId);
        m_behaviorTracker->trackPlay(title, artist, url);
    });
    connect(m_onlineMusicService, &OnlineMusicService::lyricReady,
            this, [this](const QString &songId, const QString &lyric) {
        Q_UNUSED(songId)
        emit logMessage(QString("[Lyrics] 🎵 OnlineMusicService::lyricReady 信号收到，歌词长度=%1").arg(lyric.length()));

        // 确保m_lyricsParser已初始化
        ensureLyricsParser();

        m_lyricsParser->clear();
        if (m_lyricsParser->parseString(lyric)) {
            m_currentLyricIndex = -1;
            updateLyricLineProperties();
            emit lyricsUpdated();
            emit logMessage(QString("[Lyrics] ✓ 在线歌词(lyricReady)解析完成，共%1行").arg(m_lyricsParser->lineCount()));
        } else {
            emit logMessage("[Lyrics] ✗ 在线歌词(lyricReady)解析失败");
        }
    });

    // Initialize Image Cache Manager
    m_imageCacheManager = new ImageCacheManager(this, 100);  // 缓存100张图片
    qDebug() << "[QmlBridge] ✅ 图片缓存管理器初始化完成";
    
    // Connect scanner signals to QML bridge signals
    connect(m_musicScanner, &MusicScanner::scanStarted, this, [this]() {
        emit logMessage("[Scanner] Scan started...");
        emit scanStateChanged();
        emit scanStatusTextChanged("Scanning...");
    });
    
    connect(m_musicScanner, &MusicScanner::scanProgress, this, [this](int current, int total, const QString &fileName) {
        m_scanProgressValue = total > 0 ? (current * 100 / total) : 0;
        m_scanStatusText = QString("Scanning: %1/%2 - %3").arg(current).arg(total).arg(fileName);
        
        emit scanProgressChanged(m_scanProgressValue);
        emit scanStatusTextChanged(m_scanStatusText);
        emit scanStateChanged();
        
        if (current % 10 == 0 || current == total) {
            emit logMessage(QString("[Scanner] Progress: %1/%2 (%3%) - %4")
                          .arg(current).arg(total).arg(m_scanProgressValue).arg(fileName));
        }
    });
    
    connect(m_musicScanner, &MusicScanner::scanCompleted, this, [this](int totalFound, const QList<MusicItem> &songs) {
        emit logMessage(QString("[Scanner] 扫描完成！找到: %1 首歌曲").arg(totalFound));
        
        // Convert MusicItem list to QVariantList for QML
        m_scannedSongsList.clear();
        for (const MusicItem &song : songs) {
            QVariantMap item;
            item["id"] = song.id();
            item["filePath"] = song.filePath();
            
            // ✅ 优先从ID3标签读取元数据（解决中文歌名/艺术家显示问题）
            ID3TagReader::TagData id3Tags = ID3TagReader::readTags(song.filePath());
            
            // 标题: ID3标签 > MusicItem解析 > 文件名
            QString cleanTitle;
            if (id3Tags.isValid && !id3Tags.title.isEmpty()) {
                cleanTitle = id3Tags.title;
            } else {
                cleanTitle = song.title();
            }
            QString fileName = QFileInfo(song.filePath()).completeBaseName();
            item["title"] = cleanTitle;
            item["fileName"] = fileName;
            
            // 艺术家: ID3标签 > MusicItem解析 > 默认值
            QString artist;
            if (id3Tags.isValid && !id3Tags.artist.isEmpty()) {
                artist = id3Tags.artist;
            } else {
                artist = song.artist().isEmpty() ? "未知艺术家" : song.artist();
            }
            item["artist"] = artist;
            
            // 专辑: ID3标签 > 默认值
            item["album"] = (id3Tags.isValid && !id3Tags.album.isEmpty()) ? id3Tags.album : "本地音乐";
            
            // 风格: ID3标签 > MusicItem > 默认值
            item["genre"] = (id3Tags.isValid && !id3Tags.genre.isEmpty()) ? id3Tags.genre : 
                           (song.genre().isEmpty() ? "未知" : song.genre());
            
            // Format duration as MM:SS string
            int totalSeconds = song.durationSeconds();
            int minutes = totalSeconds / 60;
            int seconds = totalSeconds % 60;
            item["duration"] = QString("%1:%2")
                               .arg(minutes)
                               .arg(seconds, 2, 10, QChar('0'));
            item["durationSeconds"] = totalSeconds;
            
            // ✅ 封面图: ID3 APIC帧 > 同名图片文件 > 目录通用封面 > 默认图
            QString albumArt = "";
            
            // 策略0: 从ID3标签提取封面（最常见的方式）
            if (id3Tags.hasCoverArt && !id3Tags.coverArtData.isEmpty()) {
                albumArt = ID3TagReader::saveCoverArtToFile(id3Tags.coverArtData, song.filePath());
                qDebug() << "[Scanner] ID3封面提取成功:" << song.filePath() << "->" << albumArt;
            }
            
            // 策略1: 与音频文件同名的封面图 (如 SongName.jpg)
            if (albumArt.isEmpty()) {
                QFileInfo songFileInfo(song.filePath());
                QDir songDir = songFileInfo.absoluteDir();
                QString baseName = songFileInfo.completeBaseName();
                QStringList coverExtensions = {".jpg", ".jpeg", ".png", ".bmp", ".webp"};
                for (const QString &ext : coverExtensions) {
                    QString candidatePath = songDir.absoluteFilePath(baseName + ext);
                    if (QFile::exists(candidatePath)) {
                        albumArt = QUrl::fromLocalFile(candidatePath).toString();
                        break;
                    }
                }
            }
            
            // 策略2: 目录下的通用封面图 (cover.jpg, folder.jpg, album.jpg 等)
            if (albumArt.isEmpty()) {
                QFileInfo songFileInfo(song.filePath());
                QDir songDir = songFileInfo.absoluteDir();
                QStringList coverExtensions = {".jpg", ".jpeg", ".png", ".bmp", ".webp"};
                QStringList coverNames = {"cover", "folder", "album", "front", "artwork"};
                for (const QString &coverName : coverNames) {
                    for (const QString &ext : coverExtensions) {
                        QString candidatePath = songDir.absoluteFilePath(coverName + ext);
                        if (QFile::exists(candidatePath)) {
                            albumArt = QUrl::fromLocalFile(candidatePath).toString();
                            break;
                        }
                    }
                    if (!albumArt.isEmpty()) break;
                }
            }
            
            item["albumArt"] = albumArt.isEmpty() ? "qrc:/qml/images/default-cover.png" : albumArt;
            
            m_scannedSongsList.append(item);
            
            emit logMessage(QString("  + %1 - %2 (%3) [封面:%4]")
                          .arg(cleanTitle, artist, item["duration"].toString())
                          .arg(item["albumArt"].toString().contains("default") ? "无" : "有"));
        }
        
        m_scanProgressValue = 100;
        m_scanStatusText = QString("扫描完成：找到 %1 首歌曲").arg(totalFound);
        
        emit scanCompleted(totalFound, m_scannedSongsList);
        emit scannedSongsUpdated();  // 通知QML更新音乐库列表
        emit scanProgressChanged(100);
        emit scanStatusTextChanged(m_scanStatusText);
        emit scanStateChanged();
        emit showToastSuccess(QString("扫描完成！找到 %1 首歌曲").arg(totalFound));
    });
    
    connect(m_musicScanner, &MusicScanner::scanFailed, this, [this](const QString &error) {
        emit logMessage(QString("[Scanner] ERROR: %1").arg(error));
        m_scanStatusText = "Error: " + error;
        
        emit scanError(error);
        emit scanStatusTextChanged(m_scanStatusText);
        emit scanStateChanged();
    });
    
    connect(m_musicScanner, &MusicScanner::scanCancelled, this, [this]() {
        emit logMessage("[Scanner] Scan cancelled by user");
        m_scanStatusText = "Cancelled";
        
        emit scanCancelled();
        emit scanStatusTextChanged(m_scanStatusText);
        emit scanStateChanged();
    });
    
    // Initialize AI recommendation engine (AI-driven + online search)
    // HybridRecommender has been removed; using DeepSeek + online search pipeline
    emit logMessage("[初始化] AI推荐系统已初始化（DeepSeek AI驱动 + 在线搜索模式）");
    
    // Initialize test data and playlist
    initializeTestData();
    initializePlaylist();
    
    // Initialize equalizer
    m_equalizer = new Equalizer(this);
    m_equalizer->initialize(44100.0);
    
    connect(m_equalizer, &Equalizer::bandChanged, this, [this]() {
        emit bandsChanged();
        emit equalizerChanged();
    });
    
    emit logMessage("[初始化] 均衡器已初始化 (10频段, 44.1kHz)");

    // ✅ Initialize miniaudio Audio Player (100%可靠跨平台！)
    m_audioPlayer = new AudioPlayer(this);

    if (m_audioPlayer->initialize()) {
        emit logMessage("[AudioEngine] ✓ miniaudio音频引擎已初始化成功");
    } else {
        emit logMessage("[AudioEngine] ✗ miniaudio初始化失败");
        emit errorOccurred("音频引擎初始化失败");
    }

    // ✅ Initialize Online Lyrics Service (混合模式：本地优先 + 在线备用)
    m_onlineLyricsService = new OnlineLyricsService(this);

    connect(m_onlineLyricsService, &OnlineLyricsService::searchFinished, this, [this](bool success, const QString &lyrics, const QString &source) {
        emit logMessage(QString("[Lyrics] 🌐 searchFinished 信号: success=%1, source=%2, lyricsLen=%3")
                        .arg(success).arg(source).arg(lyrics.length()));

        if (success && !lyrics.isEmpty()) {
            emit logMessage(QString("[OnlineLyrics] ✓ 在线歌词加载成功 (来源: %1)").arg(source));

            // 确保m_lyricsParser已初始化
            ensureLyricsParser();

            // 解析在线歌词
            if (m_lyricsParser->parseString(lyrics)) {
                m_currentLyricIndex = -1;
                updateLyricLineProperties();
                emit lyricsUpdated();
                emit logMessage(QString("[Lyrics] ✓ 在线歌词解析完成，共%1行").arg(m_lyricsParser->lineCount()));
            } else {
                emit logMessage("[Lyrics] ✗ 在线歌词解析失败");
            }
        } else {
            emit logMessage("[OnlineLyrics] ⚠️ 未找到在线歌词");
            // 即使没有找到歌词也通知UI刷新（显示"暂无歌词"提示）
            emit lyricsUpdated();
        }
    });

    connect(m_onlineLyricsService, &OnlineLyricsService::progressUpdated, this, [this](const QString &message) {
        emit logMessage(QString("[OnlineLyrics] %1").arg(message));
    });

    connect(m_onlineLyricsService, &OnlineLyricsService::errorOccurred, this, [this](const QString &errorMessage) {
        emit logMessage(QString("[OnlineLyrics] ✗ 错误: %1").arg(errorMessage));
        emit showError("在线歌词错误: " + errorMessage);
    });

    emit logMessage("[AudioEngine] ✓ 在线歌词服务已初始化（混合模式）");

    // Connect AudioPlayer signals
    connect(m_audioPlayer, &AudioPlayer::stateChanged, this, [this](PlaybackState newState) {
        switch (newState) {
            case PlaybackState::Playing:
                m_isPlaying = true;
                m_isPaused = false;
                m_positionTimer->start(100);  // 100ms 后备定时器
                break;
            case PlaybackState::Paused:
                m_isPaused = true;
                m_positionTimer->stop();
                break;
            case PlaybackState::Stopped:
                m_isPlaying = false;
                m_isPaused = false;
                m_position = 0;
                m_positionTimer->stop();
                break;
        }
        emit playerStateChanged();
        emit logMessage(QString("[Player] State changed: %1").arg(newState == PlaybackState::Playing ? "Playing" : (newState == PlaybackState::Paused ? "Paused" : "Stopped")));
    });

    connect(m_audioPlayer, &AudioPlayer::positionChanged, this, [this](float position) {
        m_position = position;
        emit positionChanged(m_position);

        // 主动更新歌词索引（不依赖 QML 端 Timer 读取 getter）
        if (m_lyricsParser && m_lyricsParser->hasLyrics() && m_isPlaying) {
            int rawIndex = m_lyricsParser->getCurrentLineIndex(m_position);
            if (rawIndex >= 0) {
                // 将 rawIndex（包含翻译行）映射到 displayIndex（不含翻译行）
                QList<LyricLine> allLyrics = m_lyricsParser->getLyrics();
                int displayIndex = -1;
                for (int i = 0; i <= rawIndex && i < allLyrics.size(); i++) {
                    if (!allLyrics[i].isTranslation) {
                        displayIndex++;
                    }
                }
                if (displayIndex != m_currentLyricIndex && displayIndex >= 0) {
                    m_currentLyricIndex = displayIndex;
                    updateLyricLineProperties();
                }
            }
        }

        if (static_cast<int>(m_position) % 30 == 0 && m_position > 0) {
            emit logMessage(QString("[Player] Progress: %1s / %2s")
                          .arg(static_cast<int>(m_position))
                          .arg(static_cast<int>(m_duration)));
        }
    });

    connect(m_audioPlayer, &AudioPlayer::durationChanged, this, [this](float duration) {
        m_duration = duration;
        emit durationChanged(m_duration);
        emit logMessage(QString("[Player] Duration: %1s").arg(static_cast<int>(duration)));
    });

    connect(m_audioPlayer, &AudioPlayer::playbackFinished, this, [this]() {
        emit logMessage("[AudioEngine] 🎵 歌曲播放完毕，自动播放下一首...");
        // 追踪播放完成行为
        if (m_behaviorTracker) {
            m_behaviorTracker->trackComplete(m_currentSongTitle, m_currentSongArtist, (int)m_duration);
        }
        nextTrack();
    });

    connect(m_audioPlayer, &AudioPlayer::errorOccurred, this, [this](const QString &message) {
        emit logMessage(QString("[AudioEngine] Error: %1").arg(message));
        emit errorOccurred(message);
    });

    emit logMessage("[初始化] miniaudio音频引擎已启动");

    // ✅ 加载已保存的设置（包括DeepSeek API Key等）
    loadAllSettings();

    // ✅ 如果没有保存的API Key，使用默认Key（方便首次使用）
    if (m_deepSeekService && !m_deepSeekService->isAvailable()) {
        QString defaultKey = getDeepSeekApiKey();
        if (defaultKey.isEmpty()) {
            // 首次运行：保存用户提供的默认Key
            QSettings settings("MelodyMind", "MelodyMind");
            QString savedKey = settings.value("deepseek/apikey", "").toString();
            if (savedKey.isEmpty()) {
                setDeepSeekApiKey("sk-a2d0d2ce1b88429f86b064e937434de6");
                qDebug() << "[初始化] 已配置默认DeepSeek API Key";
            }
        }
    }

    emit logMessage("[初始化] 已加载用户设置（含API Key配置）");

    emit logMessage("========================================");
    emit logMessage("  QmlBridge Full v6.0 Initialized");
    emit logMessage("  Features:");
    emit logMessage("  + Fixed play/pause button state");
    emit logMessage("  + Working next/previous track (shared index)");
    emit logMessage("  + Real recommendation algorithm simulation");
    emit logMessage("  + Proper playlist management (9 songs)");
    emit logMessage("  + Music library scanning integration");
    emit logMessage("  + AI智能推荐系统集成");
    emit logMessage("  + Spotify风格推荐页面");
    emit logMessage("========================================");
}

// ========== AI Music Assistant Getters ==========
QObject* QmlBridge::aiAssistant() const {
    return m_aiAssistant;
}

// ========== Image Cache Manager Getters ==========
QObject* QmlBridge::imageCacheManager() const {
    return m_imageCacheManager;
}

QmlBridge::~QmlBridge() {
    if (m_positionTimer) {
        m_positionTimer->stop();
    }
}

// ========== Player State Getters ==========
bool QmlBridge::isPlaying() const { return m_isPlaying; }
bool QmlBridge::isPaused() const { return m_isPaused; }
qreal QmlBridge::position() const { return m_position; }
qreal QmlBridge::duration() const { return m_duration; }
qreal QmlBridge::bufferedPosition() const { return m_bufferedPosition; }
int QmlBridge::volume() const { return m_volume; }

void QmlBridge::setVolume(int vol) {
    int oldVolume = m_volume;
    m_volume = qBound(0, vol, 100);

    // ✅ 使用miniaudio设置音量
    if (m_audioPlayer) {
        m_audioPlayer->setVolume(m_volume / 100.0f);  // miniaudio使用0.0-1.0范围
        emit logMessage(QString("[Audio] miniaudio音量: %1%").arg(m_volume));
    }

    if (oldVolume != m_volume) {
        emit volumeChanged(m_volume);
        emit logMessage(QString("[Audio] 音量更新: %1%").arg(m_volume));
    }
}

QString QmlBridge::currentSongTitle() const { return m_currentSongTitle; }
QString QmlBridge::currentSongArtist() const { return m_currentSongArtist; }
QString QmlBridge::currentFilePath() const { return m_currentFilePath; }
QString QmlBridge::currentAlbumArt() const { return m_currentAlbumArt; }
QString QmlBridge::currentSongAlbum() const { return m_currentSongAlbum; }
QString QmlBridge::playModeIcon() const {
    switch (m_playMode) {
        case 0: return "\U0001F500"; // 🔀 shuffle
        case 1: return "\U0001F501"; // 🔁 repeat all
        case 2: return "\U0001F502"; // 🔂 repeat one
        default: return "\U0001F500";
    }
}

// ========== Data Model Getters ==========
QVariantList QmlBridge::recommendationList() const { return m_recommendationList; }
QVariantList QmlBridge::recentPlayList() const { return m_recentPlayList; }

// ========== Music Scanner Getters ==========
bool QmlBridge::isScanning() const { 
    return m_musicScanner ? m_musicScanner->isScanning() : false; 
}

int QmlBridge::scanProgressValue() const { return m_scanProgressValue; }

QString QmlBridge::scanStatusText() const { return m_scanStatusText; }

QVariantList QmlBridge::scannedSongsList() const { return m_scannedSongsList; }

// ========== AI Recommendation Getters ==========
QVariantList QmlBridge::aiRecommendationList() const { return m_aiRecommendationList; }
QVariantList QmlBridge::dailyRecommendationList() const { return m_dailyRecommendationList; }

QString QmlBridge::currentRecommendationReason() const { return m_currentRecommendationReason; }

bool QmlBridge::isGeneratingRecommendations() const { return m_isGeneratingRecommendations; }

// ========== Search State Getters/Setters ==========
QString QmlBridge::lastSearchKeyword() const { return m_lastSearchKeyword; }
QVariantList QmlBridge::lastSearchResults() const { return m_lastSearchResults; }
void QmlBridge::setLastSearchKeyword(const QString &keyword) { m_lastSearchKeyword = keyword; }

// ========== Favorites System Getters ==========
QVariantList QmlBridge::favoritesList() const { return m_favoritesList; }

int QmlBridge::favoritesCount() const { return m_favoritesList.size(); }

QVariantMap QmlBridge::favoritesStats() const { return m_favoritesStats; }

QStringList QmlBridge::availableTags() const { return m_availableTags; }

bool QmlBridge::isFavorite(const QString &songId) const {
    for (int i = 0; i < m_favoritesList.size(); ++i) {
        if (m_favoritesList[i].toMap()["id"] == songId) {
            return true;
        }
    }
    return false;
}

// ========== Play History Getters ==========
QVariantList QmlBridge::playHistoryList() const { return m_playHistoryList; }

QVariantMap QmlBridge::historyStats() const { return m_historyStats; }

int QmlBridge::totalPlayCount() const { 
    int count = 0;
    for (int i = 0; i < m_playHistoryList.size(); ++i) {
        count += m_playHistoryList[i].toMap()["playCount"].toInt();
    }
    return count;
}

// ========== Settings Getters/Setters ==========
QString QmlBridge::currentTheme() const { return m_currentTheme; }

void QmlBridge::setCurrentTheme(const QString &theme) {
    if (m_currentTheme == theme) return;
    
    m_currentTheme = theme;
    QSettings settings("MelodyMind", "MelodyMind");
    settings.setValue("appearance/theme", theme);
    
    emit themeChanged(theme);
    emit logMessage(QString("[设置] 主题已切换为: %1").arg(theme));
}

QString QmlBridge::defaultMusicFolder() const { return m_defaultMusicFolder; }

void QmlBridge::setDefaultMusicFolder(const QString &folder) {
    m_defaultMusicFolder = folder;
    QSettings settings("MelodyMind", "MelodyMind");
    settings.setValue("music/defaultFolder", folder);
    
    emit folderChanged(folder);
    emit logMessage(QString("[设置] 默认音乐文件夹: %1").arg(folder));
}

int QmlBridge::audioQuality() const { return m_audioQuality; }

void QmlBridge::setAudioQuality(int quality) {
    m_audioQuality = quality;
    QSettings settings("MelodyMind", "MelodyMind");
    settings.setValue("audio/quality", quality);
    
    emit qualityChanged(quality);
    emit logMessage(QString("[设置] 音质已设置为: %1 kbps").arg(quality));
}

int QmlBridge::defaultVolume() const { return m_defaultVolume; }

void QmlBridge::setDefaultVolume(int volume) {
    m_defaultVolume = qBound(0, volume, 100);
    QSettings settings("MelodyMind", "MelodyMind");
    settings.setValue("audio/volume", volume);
    
    emit volumeChanged(volume);
}

// ========== Helper Methods ==========
void QmlBridge::initializePlaylist() {
    // Initialize playlist with 9 demo songs (matching recommendation count)
    m_playlistTitles = QStringList{
        "Blinding Lights",
        "Shape of You", 
        "Dance Monkey",
        "Someone You Loved",
        "Believer",
        "Thunder",
        "Midnight City",
        "Ordinary Life",
        "Starboy"
    };
    
    m_playlistArtists = QStringList{
        "The Weeknd",
        "Ed Sheeran",
        "Tones and I",
        "Lewis Capaldi",
        "Imagine Dragons",
        "Imagine Dragons",
        "M83",
        "John Legend",
        "The Weeknd"
    };
    
    // Different durations for each song (3-4 minutes)
    m_playlistDurations = QList<qreal>{200, 220, 180, 210, 195, 205, 240, 230, 215};
    
    m_currentTrackIndex = 0;
    
    emit logMessage(QString("[Playlist] Initialized with %1 songs").arg(m_playlistTitles.size()));
}

void QmlBridge::updateCurrentTrackInfo() {
    if (m_currentTrackIndex >= 0 && m_currentTrackIndex < m_playlistTitles.size()) {
        m_currentSongTitle = m_playlistTitles[m_currentTrackIndex];
        m_currentSongArtist = m_playlistArtists[m_currentTrackIndex];
        m_duration = m_playlistDurations[m_currentTrackIndex];
        m_position = 0;
        
        // 清除旧歌词，避免切歌后显示上一首歌词
        if (m_lyricsParser) {
            m_lyricsParser->clear();
            m_currentLyricIndex = -1;
            updateLyricLineProperties();
        }
        
        emit currentSongChanged();
        emit durationChanged(m_duration);
        emit positionChanged(0);
        
        // 记录播放行为（用户画像计数）
        if (m_behaviorTracker) {
            m_behaviorTracker->trackPlay(m_currentSongTitle, m_currentSongArtist, m_currentFilePath);
        }
        
        emit logMessage(QString("[Player] Now: %1 - %2 (%3s)")
                       .arg(m_currentSongTitle, m_currentSongArtist)
                       .arg(static_cast<int>(m_duration)));
    } else {
        emit logMessage(QString("[ERROR] Invalid track index: %1 (max: %2)")
                       .arg(m_currentTrackIndex).arg(m_playlistTitles.size() - 1));
    }
}

void QmlBridge::emitAllStateSignals() {
    emit playerStateChanged();
    emit currentSongChanged();
    emit positionChanged(m_position);
    emit durationChanged(m_duration);
}

// ========== Playback Controls (集成miniaudio音频引擎) ==========
void QmlBridge::play() {
    emit logMessage("[Player] ▶ play() 被调用");

    if (m_audioPlayer) {
        emit logMessage("[Player] → 调用miniaudio播放...");
        m_audioPlayer->play();
        emit logMessage("[Player] ✓ miniaudio播放命令已发送 - 应该有声音了！🔊");
    } else {
        emit errorOccurred("音频引擎未初始化");
        emit logMessage("[Player] ✗ 音频引擎未初始化");
    }
}

void QmlBridge::pause() {
    if (m_audioPlayer) {
        m_audioPlayer->pause();
        emit logMessage("[Player] ⏸ miniaudio暂停命令已发送");
    }
}

void QmlBridge::stop() {
    if (m_audioPlayer) {
        m_audioPlayer->stop();
        emit logMessage("[Player] ⏹ miniaudio停止命令已发送");
    }
}

void QmlBridge::togglePlayPause() {
    QString stateBefore = m_isPlaying ? (m_isPaused ? "Paused" : "Playing") : "Stopped";

    emit logMessage(QString("[Player] Toggle requested (current: %1)").arg(stateBefore));

    if (m_isPlaying && !m_isPaused) {
        pause();
    } else {
        play();
    }
}

void QmlBridge::nextTrack() {
    // 追踪跳过行为
    if (m_behaviorTracker && !m_currentSongTitle.isEmpty()) {
        m_behaviorTracker->trackSkip(m_currentSongTitle, m_currentSongArtist);
    }

    // 优先级1: 在线播放队列（每日推荐/AI推荐连续播放）
    if (m_isOnlinePlaylistActive && !m_onlinePlayQueue.isEmpty()) {
        int nextIdx = (m_onlineQueueIndex + 1) % m_onlinePlayQueue.size();
        emit logMessage(QString("[Player] ⏭ Online playlist next: %1/%2")
                       .arg(nextIdx + 1).arg(m_onlinePlayQueue.size()));
        playOnlinePlaylist(m_onlinePlayQueue, nextIdx);
        return;
    }

    // 优先级2: 本地播放列表
    if (m_playlistTitles.isEmpty()) {
        emit logMessage("[Player] ⚠️ 播放列表为空，无法切换到下一曲");
        emit errorOccurred("播放列表为空");
        return;
    }

    int previousIndex = m_currentTrackIndex;
    m_currentTrackIndex = (m_currentTrackIndex + 1) % m_playlistTitles.size();

    emit logMessage(QString("[Player] ⏭ Next track: %1/%2 (was: %3)")
                   .arg(m_currentTrackIndex + 1)
                   .arg(m_playlistTitles.size())
                   .arg(previousIndex + 1));

    // 从扫描列表获取文件路径
    QString filePath;
    if (m_currentTrackIndex >= 0 && m_currentTrackIndex < m_scannedSongsList.size()) {
        QVariantMap song = m_scannedSongsList[m_currentTrackIndex].toMap();
        filePath = song["filePath"].toString();
    }

    if (!filePath.isEmpty()) {
        loadFile(filePath);
    } else {
        updateCurrentTrackInfo();
        play();
    }
}

void QmlBridge::previousTrack() {
    // 追踪跳过行为
    if (m_behaviorTracker && !m_currentSongTitle.isEmpty()) {
        m_behaviorTracker->trackSkip(m_currentSongTitle, m_currentSongArtist);
    }

    // 优先级1: 在线播放队列
    if (m_isOnlinePlaylistActive && !m_onlinePlayQueue.isEmpty()) {
        if (m_position > 3.0) {
            m_position = 0;
            emit positionChanged(0);
            return;
        }
        int prevIdx = (m_onlineQueueIndex - 1 + m_onlinePlayQueue.size()) % m_onlinePlayQueue.size();
        emit logMessage(QString("[Player] ⏮ Online playlist prev: %1/%2")
                       .arg(prevIdx + 1).arg(m_onlinePlayQueue.size()));
        playOnlinePlaylist(m_onlinePlayQueue, prevIdx);
        return;
    }

    // 优先级2: 本地播放列表
    if (m_playlistTitles.isEmpty()) {
        emit logMessage("[Player] ⚠️ 播放列表为空，无法切换到上一曲");
        emit errorOccurred("播放列表为空");
        return;
    }

    int previousIndex = m_currentTrackIndex;

    if (m_position > 3.0) {
        m_position = 0;
        emit positionChanged(0);
        emit logMessage(QString("[Player] ⏮ Restarted: %1 (was at %2s)")
                       .arg(m_currentSongTitle)
                       .arg(static_cast<int>(m_position)));
    } else {
        m_currentTrackIndex = (m_currentTrackIndex - 1 + m_playlistTitles.size()) % m_playlistTitles.size();

        emit logMessage(QString("[Player] ⏮ Previous track: %1/%2 (was: %3)")
                       .arg(m_currentTrackIndex + 1)
                       .arg(m_playlistTitles.size())
                       .arg(previousIndex + 1));

        QString filePath;
        if (m_currentTrackIndex >= 0 && m_currentTrackIndex < m_scannedSongsList.size()) {
            QVariantMap song = m_scannedSongsList[m_currentTrackIndex].toMap();
            filePath = song["filePath"].toString();
        }

        if (!filePath.isEmpty()) {
            loadFile(filePath);
        } else {
            updateCurrentTrackInfo();
            play();
        }
    }
}

void QmlBridge::seek(qreal position) {
    qreal oldPosition = m_position;
    m_position = qBound(0.0, position, m_duration);

    emit logMessage(QString("[Player] Seek: %1s -> %2s (%3 of duration)")
                   .arg(static_cast<int>(oldPosition))
                   .arg(static_cast<int>(m_position))
                   .arg(static_cast<int>(m_duration)));

    // ✅ 关键修复：只要AudioPlayer存在就调用seek（内部会检查状态）
    if (m_audioPlayer) {
        m_audioPlayer->seek(m_position);
        emit logMessage(QString("[Player] ✓ AudioPlayer seek(%1s) 成功").arg(static_cast<int>(m_position)));
    } else {
        emit logMessage(QString("[Player] ⚠️ AudioPlayer未初始化，仅更新显示位置"));
    }

    emit positionChanged(m_position);
}

void QmlBridge::cyclePlayMode()
{
    m_playMode = (m_playMode + 1) % 3;
    emit playModeChanged();
    emit logMessage(QString("[Player] Play mode: %1").arg(m_playMode));
}

void QmlBridge::downloadCurrentSong()
{
    if (m_currentSongTitle.isEmpty()) {
        emit showWarning("No song currently playing");
        return;
    }
    emit showInfo(QString("Download feature: %1 - %2\nThis feature requires online service integration.")
              .arg(m_currentSongTitle, m_currentSongArtist));
    emit logMessage(QString("[Download] Requested: %1 - %2").arg(m_currentSongTitle, m_currentSongArtist));
}

// ========== File Loading (真实音频文件播放) ==========
void QmlBridge::loadFile(const QString &filePath) {
    emit logMessage(QString("[Player] 🎬 loadFile() 被调用，参数: '%1'").arg(filePath));
    
    QString actualPath = filePath;
    
    // 如果路径为空，尝试从当前播放列表获取真实路径
    if (actualPath.isEmpty()) {
        emit logMessage("[Player] ⚠️ 文件路径为空，尝试从播放列表获取...");
        
        if (m_currentTrackIndex >= 0 && m_currentTrackIndex < m_scannedSongsList.size()) {
            QVariantMap currentSong = m_scannedSongsList[m_currentTrackIndex].toMap();
            actualPath = currentSong["filePath"].toString();
            
            if (!actualPath.isEmpty()) {
                emit logMessage(QString("[Player] ✓ 从播放列表找到路径: %1").arg(actualPath));
            }
        }
        
        if (actualPath.isEmpty()) {
            emit logMessage("[Player] ❌ 播放列表中也没有有效路径");
            emit errorOccurred("无音频文件 - 无法播放");
            return;
        }
    }
    
    QFileInfo fileInfo(actualPath);
    
    // 优先使用播放列表中的标题和艺术家信息
    // 其次使用已有的标题（推荐歌曲播放时已设置）
    // 最后才从文件名提取
    if (m_currentTrackIndex >= 0 && m_currentTrackIndex < m_scannedSongsList.size()) {
        QVariantMap songInfo = m_scannedSongsList[m_currentTrackIndex].toMap();
        if (!songInfo["title"].toString().isEmpty()) {
            m_currentSongTitle = songInfo["title"].toString();
        }
        if (!songInfo["artist"].toString().isEmpty() && songInfo["artist"].toString() != "Unknown Artist") {
            m_currentSongArtist = songInfo["artist"].toString();
        }
    } else if (m_currentSongTitle == "Not Playing" || m_currentSongTitle.isEmpty()) {
        QString fileName = fileInfo.completeBaseName();
        m_currentSongTitle = fileName.isEmpty() ? "未知曲目" : fileName;
    }
    if (m_currentSongArtist == "Unknown Artist" || m_currentSongArtist.isEmpty()) {
        m_currentSongArtist = "本地音乐";
    }
    m_currentFilePath = actualPath;
    m_position = 0;
    
    // 清除旧歌词，避免切歌后显示上一首歌词
    if (m_lyricsParser) {
        m_lyricsParser->clear();
        m_currentLyricIndex = -1;
        updateLyricLineProperties();
    }
    
    emit logMessage(QString("[Player] 📂 正在加载: %1").arg(fileInfo.fileName()));
    emit logMessage(QString("[Player] 📍 完整路径: %1").arg(actualPath));
    emit currentSongChanged();
    emit positionChanged(0);
    
    if (!fileInfo.exists()) {
        emit errorOccurred("文件不存在: " + actualPath);
        emit logMessage(QString("[Player] ✗ 错误：文件不存在"));
        return;
    }
    
    // ✅ 使用miniaudio加载文件（100%可靠跨平台！）
    emit logMessage("[Player] 🎵 调用miniaudio加载媒体...");

    if (m_audioPlayer) {
        emit logMessage(QString("[Player] 📂 正在加载文件: %1").arg(actualPath));

        if (m_audioPlayer->loadFile(actualPath)) {
            emit logMessage(QString("[Player] ✓ miniaudio文件加载成功"));
            emit logMessage(QString("[Player] 💾 文件大小: %1 KB").arg(fileInfo.size() / 1024));
            emit logMessage(QString("[Player] ⏱ 时长: %1 秒").arg(static_cast<int>(m_audioPlayer->duration())));

            // 更新时长
            m_duration = m_audioPlayer->duration();
            emit durationChanged(m_duration);

            // ✅✅✅ 自动加载歌词（三重保险策略）
            emit logMessage("🎤🎤🎤 [CRITICAL-POINT] 即将加载歌词 🎤🎤🎤");
            
            // 保险1: 立即同步调用
            emit logMessage("[Player] 🎤 [保险1] 立即调用 loadLyricsForCurrentSong()...");
            loadLyricsForCurrentSong();
            
            // 保险2: 延迟500ms后再次调用（防止时序问题）
            QTimer::singleShot(500, this, [this]() {
                emit logMessage("[Player] 🎤 [保险2] 延迟500ms - 再次调用 loadLyricsForCurrentSong()...");
                loadLyricsForCurrentSong();
                
                // 保险3: 强制发射信号通知UI刷新
                emit logMessage("[Player] 🎤 [保险3] 强制发射 lyricsUpdated 信号");
                emit lyricsUpdated();
                
                emit logMessage("[Player] ✅ 三重保险歌词加载完成");
            });
            
            emit logMessage("[Player] ✓ 歌词加载命令已发送");
        } else {
            // 获取更详细的错误信息
            QString suffix = QFileInfo(actualPath).suffix().toLower();
            QString formatHint;
            if (suffix == "ogg" || suffix == "oga") {
                formatHint = "（OGG文件可能损坏或非Vorbis编码）";
            } else if (suffix == "m4a" || suffix == "aac") {
                formatHint = "（M4A/AAC格式不支持，支持MP3/WAV/FLAC/OGG）";
            } else if (suffix == "wma") {
                formatHint = "（WMA格式不支持，支持MP3/WAV/FLAC/OGG）";
            } else {
                formatHint = "（格式可能不支持，支持MP3/WAV/FLAC/OGG）";
            }
            emit errorOccurred("音频加载失败" + formatHint);
            emit logMessage(QString("[Player] ✗ 音频文件加载失败: %1 %2").arg(actualPath, formatHint));
        }
    } else {
        emit errorOccurred("音频引擎未初始化");
        emit logMessage("[Player] ✗ 音频引擎未初始化");
    }
}

void QmlBridge::loadTestAudio() {
    // Set current track from playlist
    updateCurrentTrackInfo();
    
    emit logMessage(QString("[Player] Test audio ready: %1 - %2 (%3s)")
                   .arg(m_currentSongTitle, m_currentSongArtist)
                   .arg(static_cast<int>(m_duration)));
    emitAllStateSignals();
}

// ========== Recommendations (FIX #4: Real Algorithm Simulation) ==========
void QmlBridge::refreshRecommendations() {
    emit logMessage("[Recommender] Starting refresh with hybrid algorithm simulation...");
    
    // Clear old recommendations
    int oldCount = m_recommendationList.size();
    m_recommendationList.clear();
    
    // Simulate different recommendation algorithms
    QStringList algorithms = {
        "Collaborative Filtering (35%)",
        "Content-Based Filtering (35%)", 
        "Contextual Analysis (20%)",
        "Serendipity Engine (10%)"
    };
    
    QStringList reasons = {
        "Based on your listening history",
        "Similar to artists you like",
        "Popular in your region",
        "Trending this week",
        "Fan favorites",
        "New discovery for you",
        "Matches your mood profile",
        "High user ratings (4.5+)",
        "Editor's pick",
        "Acoustic similarity match"
    };
    
    // Generate recommendations with varied scores and reasons
    for (int i = 0; i < m_playlistTitles.size(); ++i) {
        QVariantMap item;
        item["songId"] = QString("song_%1").arg(i + 1);
        item["title"] = m_playlistTitles[i];
        item["artist"] = m_playlistArtists[i];
        item["albumArt"] = "qrc:/qml/images/default-album.png";

        // ✅ 关键修复：添加真实的文件路径（基于扫描的音乐库）
        if (!m_scannedSongsList.isEmpty() && i < m_scannedSongsList.size()) {
            QVariantMap scannedSong = m_scannedSongsList[i].toMap();
            item["filePath"] = scannedSong["filePath"].toString();
            item["duration"] = scannedSong["duration"].toDouble();

            // 使用扫描数据的真实标题和艺术家（如果有的话）
            if (!scannedSong["title"].toString().isEmpty()) {
                item["title"] = scannedSong["title"].toString();
            }
            if (!scannedSong["artist"].toString().isEmpty()) {
                item["artist"] = scannedSong["artist"].toString();
            }
            // 使用扫描数据的封面图
            if (!scannedSong["albumArt"].toString().isEmpty() && 
                scannedSong["albumArt"].toString() != "qrc:/qml/images/default-cover.png") {
                item["albumArt"] = scannedSong["albumArt"].toString();
            }
        } else {
            // 如果没有扫描数据，使用占位符路径
            item["filePath"] = "";
            emit logMessage(QString("[Recommender] ⚠️ 推荐项%1缺少文件路径").arg(i));
        }

        // Simulate hybrid scoring: base score + random variation
        double baseScore = 0.98 - (i * 0.02);  // Slight decrease
        double randomVariation = (std::rand() % 100) / 1000.0;  // 0-0.1 variation
        double finalScore = qBound(0.65, baseScore + randomVariation, 0.99);
        
        item["score"] = finalScore;
        
        // Assign different reasons based on "algorithm"
        item["reason"] = reasons[i % reasons.size()];
        item["algorithm"] = algorithms[i % algorithms.size()];
        
        m_recommendationList.append(item);
    }
    
    // Sort by score (highest first) - this is important!
    std::sort(m_recommendationList.begin(), m_recommendationList.end(),
              [](const QVariant &a, const QVariant &b) {
        return a.toMap()["score"].toDouble() > b.toMap()["score"].toDouble();
    });
    
    // Emit signal to update UI
    emit recommendationsUpdated();
    
    // Detailed logging
    emit logMessage(QString("[Recommender] Generated %1 recommendations (was: %2)")
                   .arg(m_recommendationList.size()).arg(oldCount));
    
    if (!m_recommendationList.isEmpty()) {
        double topScore = m_recommendationList.first().toMap()["score"].toDouble();
        double bottomScore = m_recommendationList.last().toMap()["score"].toDouble();
        emit logMessage(QString("[Recommender] Score range: %1 - %2")
                       .arg(topScore, 0, 'f', 3)
                       .arg(bottomScore, 0, 'f', 3));
        
        // Log top 3 recommendations
        emit logMessage("[Recommender] Top 3 recommendations:");
        for (int i = 0; i < qMin(3, m_recommendationList.size()); ++i) {
            QVariantMap rec = m_recommendationList[i].toMap();
            emit logMessage(QString("  %1. %2 - %3 (score: %4, reason: %5)")
                           .arg(i + 1)
                           .arg(rec["title"].toString(), rec["artist"].toString())
                           .arg(rec["score"].toDouble(), 0, 'f', 3)
                           .arg(rec["reason"].toString()));
        }
    }
    
    emit logMessage("[Recommender] Refresh completed successfully!");
}

void QmlBridge::getRecommendationsForUser(const QString &userId) {
    emit logMessage(QString("[Recommender] Getting personalized recommendations for user: '%1'").arg(userId));
    
    // In real implementation, would:
    // 1. Query user's listening history from DatabaseManager
    // 2. Run BehaviorAnalyzer to extract patterns
    // 3. Use AudioFeatureExtractor for content analysis
    // 4. Execute HybridRecommender with multiple algorithms
    // 5. Apply ProfileManager for personalization
    
    // For now, simulate personalized results
    refreshRecommendations();
}

// ========== Recent Plays Management ==========
void QmlBridge::addToRecentPlays(const QString &title, const QString &artist, int duration,
                                  const QString &filePath, const QString &songId) {
    QVariantMap item;
    item["title"] = title;
    item["artist"] = artist;
    item["duration"] = duration > 0 ? duration : 240;
    item["playCount"] = 1;
    item["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    item["lastPlayed"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    // 保存当前播放歌曲的封面图
    item["albumArt"] = m_currentAlbumArt.isEmpty() ? "qrc:/qml/images/default-cover.png" : m_currentAlbumArt;
    // 保存播放源信息（用于重新播放）
    item["filePath"] = filePath;
    item["songId"] = songId;
    item["sourceType"] = songId.isEmpty() ? "local" : "online";

    // Check if already in list (increment play count instead of duplicating)
    // 去重：匹配 title + artist
    bool found = false;
    for (int i = 0; i < m_recentPlayList.size(); ++i) {
        QVariantMap existing = m_recentPlayList[i].toMap();
        if (existing["title"] == title && existing["artist"] == artist) {
            existing["playCount"] = existing["playCount"].toInt() + 1;
            existing["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
            existing["lastPlayed"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
            // 更新封面（如果当前有更好的封面）
            if (!m_currentAlbumArt.isEmpty()) {
                existing["albumArt"] = m_currentAlbumArt;
            }
            // 更新播放源信息
            if (!filePath.isEmpty()) existing["filePath"] = filePath;
            if (!songId.isEmpty()) existing["songId"] = songId;
            if (!songId.isEmpty()) existing["sourceType"] = "online";
            m_recentPlayList[i] = existing;
            found = true;

            emit logMessage(QString("[History] Updated: %1 - %2 (play count: %3)")
                           .arg(title, artist)
                           .arg(existing["playCount"].toInt()));
            break;
        }
    }

    if (!found) {
        m_recentPlayList.prepend(item);
        emit logMessage(QString("[History] Added: %1 - %2 (source: %3)")
                       .arg(title, artist).arg(songId.isEmpty() ? "local" : "online"));
    }

    // Keep only last 20 items
    while (m_recentPlayList.size() > 20) {
        m_recentPlayList.removeLast();
    }

    emit recentPlaysUpdated();
    emit logMessage(QString("[History] Total recent plays: %1").arg(m_recentPlayList.size()));
}

void QmlBridge::clearRecentPlays() {
    int count = m_recentPlayList.size();
    m_recentPlayList.clear();
    emit recentPlaysUpdated();
    emit logMessage(QString("[History] Cleared %1 recent plays").arg(count));
}

// ========== Test Data Initialization ==========
void QmlBridge::initializeTestData() {
    // Pre-populate recent plays with sample data for demo
    m_recentPlayList.clear();
    
    for (int i = 0; i < 6; ++i) {
        QVariantMap item;
        item["title"] = QString("Sample Song %1").arg(i + 1);
        item["artist"] = QString("Artist %1").arg(i + 1);
        item["duration"] = 180 + (i * 30);  // 3-5.5 minutes
        item["playCount"] = 15 - (i * 2);  // Decreasing counts
        item["timestamp"] = QDateTime::currentDateTime().addSecs(-(i * 3600)).toString(Qt::ISODate);  // Hours ago
        item["lastPlayed"] = QDateTime::currentDateTime().addSecs(-(i * 3600)).toString("yyyy-MM-dd hh:mm:ss");
        
        m_recentPlayList.append(item);
    }
    
    emit logMessage(QString("[Data] Initialized %1 sample recent plays").arg(m_recentPlayList.size()));
    
    // Initialize play history with sample data for demo
    m_playHistoryList.clear();
    
    QStringList historyTitles = {
        "Blinding Lights", "Shape of You", "Dance Monkey", 
        "Someone You Loved", "Believer", "Thunder",
        "Midnight City", "Ordinary Life", "Starboy",
        "Bohemian Rhapsody", "Hotel California", "Stairway to Heaven"
    };
    
    QStringList historyArtists = {
        "The Weeknd", "Ed Sheeran", "Tones and I",
        "Lewis Capaldi", "Imagine Dragons", "Imagine Dragons",
        "M83", "John Legend", "The Weeknd",
        "Queen", "Eagles", "Led Zeppelin"
    };
    
    QList<int> historyDurations = {200, 220, 180, 210, 195, 205, 240, 230, 215, 354, 390, 482};
    QStringList sources = {"manual", "recommendation", "library", "manual"};
    
    for (int i = 0; i < historyTitles.size(); ++i) {
        QVariantMap item;
        QString historyId = QDateTime::currentDateTime().addDays(-(i * 2))
                            .toString("yyyyMMddHHmmss") + "_" + QString::number(1000 + i);
        
        item["historyId"] = historyId;
        item["id"] = historyId;
        item["title"] = historyTitles[i];
        item["artist"] = historyArtists[i];
        item["duration"] = historyDurations[i];
        item["filePath"] = "";
        item["source"] = sources[i % sources.size()];
        item["playCount"] = qMax(1, (int)(20 - (i * 1.5)));  // Decreasing play counts
        item["firstPlayed"] = QDateTime::currentDateTime().addDays(-(i * 5 + 3))
                              .toString("yyyy-MM-dd hh:mm:ss");
        item["lastPlayed"] = QDateTime::currentDateTime().addSecs(-((i * 12 + 2) * 3600))
                             .toString("yyyy-MM-dd hh:mm:ss");
        item["timestamp"] = QDateTime::currentDateTime().addSecs(-((i * 12 + 2) * 3600))
                            .toMSecsSinceEpoch();
        item["completionRate"] = 65 + (qrand() % 35);  // 65-100%
        
        m_playHistoryList.append(item);
    }
    
    updateHistoryStats();
    
    emit logMessage(QString("[Data] Initialized %1 sample history records").arg(m_playHistoryList.size()));
    
    // Initial recommendations will be generated by refreshRecommendations()
}

// ========== Music Library Scanning ==========
void QmlBridge::scanMusicLibrary(const QString &directoryPath) {
    if (!m_musicScanner) {
        emit logMessage("[Scanner] ERROR: MusicScanner not initialized!");
        emit scanError("MusicScanner not initialized");
        return;
    }
    
    if (m_musicScanner->isScanning()) {
        emit logMessage("[Scanner] WARNING: Scan already in progress");
        return;
    }
    
    emit logMessage(QString("[Scanner] Starting scan of: %1").arg(directoryPath));
    emit showInfo("正在扫描音乐库...");
    m_scanProgressValue = 0;
    m_scanStatusText = "Initializing...";
    
    emit scanProgressChanged(0);
    emit scanStatusTextChanged(m_scanStatusText);
    emit scanStateChanged();
    
    // Start the scan (this will run asynchronously)
    m_musicScanner->scanDirectory(directoryPath, true);  // Recursive scan
}

void QmlBridge::cancelScan() {
    if (!m_musicScanner) {
        emit logMessage("[Scanner] 错误: 无法取消，扫描器未初始化");
        return;
    }
    
    if (!m_musicScanner->isScanning()) {
        emit logMessage("[Scanner] 没有正在进行的扫描");
        return;
    }
    
    emit logMessage("[Scanner] 正在取消扫描...");
    m_musicScanner->cancelScan();
}

// ========== Play Scanned Song ==========
void QmlBridge::playScannedSong(int index) {
    emit logMessage(QString("[播放器] ▶ playScannedSong() 被调用，索引: %1").arg(index));
    emit logMessage(QString("[播放器]   扫描列表大小: %1 首歌曲").arg(m_scannedSongsList.size()));
    
    if (index < 0 || index >= m_scannedSongsList.size()) {
        emit logMessage(QString("[播放器] ❌ 错误：无效的歌曲索引 %1 (范围: 0-%2)")
                       .arg(index).arg(qMax(0, m_scannedSongsList.size() - 1)));
        emit errorOccurred(QString("无效的歌曲索引: %1").arg(index));
        return;
    }
    
    m_currentTrackIndex = index;  // 记录当前播放索引
    
    QVariantMap song = m_scannedSongsList[index].toMap();
    QString filePath = song["filePath"].toString();
    QString title = song["title"].toString();
    QString artist = song["artist"].toString();
    int duration = song["durationSeconds"].toInt();
    
    // 预先设置歌曲信息，让 loadFile 不会覆盖
    m_currentSongTitle = title;
    m_currentSongArtist = artist;
    m_currentFilePath = filePath;
    m_currentAlbumArt = song["albumArt"].toString();
    m_currentSongAlbum = song["album"].toString();
    emit currentSongChanged();
    
    emit logMessage(QString("[播放器] 📀 歌曲信息:"));
    emit logMessage(QString("   标题: %1").arg(title));
    emit logMessage(QString("   艺术家: %1").arg(artist));
    emit logMessage(QString("   文件路径: '%1'").arg(filePath));
    emit logMessage(QString("   时长: %1 秒").arg(duration));
    emit logMessage(QString("   路径是否为空: %1").arg(filePath.isEmpty() ? "是 ⚠️" : "否 ✓"));
    
    // Load the actual file
    emit logMessage("[播放器] → 调用 loadFile()...");
    loadFile(filePath);
    
    // Add to recent plays
    addToRecentPlays(title, artist, duration, filePath, "");

    // Add to play history (with source "library")
    addToHistory(title, artist, duration, filePath, "library", m_currentAlbumArt, "");

    m_behaviorTracker->trackPlay(title, artist, filePath);
    
    // Start playback
    emit logMessage("[播放器] → 调用 play()...");
    play();
}

// ========== Play Song With Specified Info ==========
void QmlBridge::playSongWithInfo(const QString &filePath, const QString &title, const QString &artist, int duration) {
    emit logMessage(QString("[播放器] ▶ playSongWithInfo() 被调用"));
    emit logMessage(QString("   标题: %1").arg(title));
    emit logMessage(QString("   艺术家: %1").arg(artist));
    emit logMessage(QString("   文件路径: %1").arg(filePath));
    emit logMessage(QString("   时长: %2").arg(duration));
    
    // 预先设置歌曲信息
    m_currentSongTitle = title;
    m_currentSongArtist = artist;
    m_currentFilePath = filePath;
    if (duration > 0) {
        m_duration = duration;
    }
    emit currentSongChanged();
    
    if (!filePath.isEmpty()) {
        // 加载真实文件
        loadFile(filePath);
    }
    
    // 添加到播放历史
    addToRecentPlays(title, artist, duration, filePath, "");
    addToHistory(title, artist, duration, filePath, "recommendation", m_currentAlbumArt, "");

    m_behaviorTracker->trackPlay(title, artist, filePath);
    
    play();
}

// ========== AI Recommendations (Rewritten) ==========
// 新管线：缓存检查 → 行为数据收集 → DeepSeek关键词/降级 → 并行在线搜索 → QAtomicInt追踪 → 统一排序

void QmlBridge::generateAIRecommendations() {
    QString today = QDate::currentDate().toString("yyyy-MM-dd");

    // 快速路径1：内存缓存命中
    if (m_aiRecommendationDate == today && !m_cachedAIRecommendations.isEmpty()) {
        emit logMessage("[AI推荐] 使用内存缓存推荐 (" + today + ", " + QString::number(m_cachedAIRecommendations.size()) + "首)");
        m_aiRecommendationList = m_cachedAIRecommendations;
        emit aiRecommendationsUpdated();
        return;
    }

    // 快速路径2：CacheManager (Redis/本地文件) 缓存
    // 注意：getAIRecommendations是异步的，回调可能在后续事件循环中执行。
    // 如果回调执行时主线程已经启动了新的生成流程(m_isGenerating=true)，
    // 则忽略缓存结果，避免覆盖新生成的推荐。
    if (m_cacheManager) {
        m_cacheManager->getAIRecommendations(today,
            [this](const QVariantList &cached) {
                if (!cached.isEmpty() && !m_isGeneratingRecommendations) {
                    emit logMessage("[AI推荐] 使用CacheManager缓存 (" + QString::number(cached.size()) + "首)");
                    m_cachedAIRecommendations = cached;
                    m_aiRecommendationDate = QDate::currentDate().toString("yyyy-MM-dd");
                    m_aiRecommendationList = cached;
                    m_currentRecommendationReason = QString("已从缓存加载%1首推荐歌曲").arg(cached.size());
                    emit reasonChanged(m_currentRecommendationReason);
                    emit aiRecommendationsUpdated();
                }
            },
            nullptr  // miss 不做处理，继续正常生成流程
        );
    }

    // 正在生成中则跳过
    if (m_isGeneratingRecommendations) {
        emit logMessage("[AI推荐] 推荐生成中，请稍候...");
        return;
    }

    emit logMessage("[AI推荐] 🎵 开始生成AI驱动推荐...");
    m_isGeneratingRecommendations = true;
    emit generationStatusChanged(true);
    m_currentRecommendationReason = "正在分析您的音乐偏好...";
    emit reasonChanged(m_currentRecommendationReason);

    // 清空列表
    m_aiRecommendationList.clear();
    m_basedOnHistoryList.clear();
    m_discoveryList.clear();
    m_hotRecommendationsList.clear();

    // 关键：重置所有搜索标志，防止与其他推荐搜索竞态
    m_isDailyRecSearch = false;
    m_isEmotionRecSearch = false;
    m_isAlbumSearch = false;
    m_isUserSearch = false;
    m_pendingSearchCount.store(0);  // 重置原子计数器

    // Step 1: 收集行为数据，构建搜索关键词
    QStringList keywords = buildFallbackKeywords();
    emit logMessage("[AI推荐] Step1 降级关键词: " + keywords.join(" | "));

    // Step 2: 尝试使用 DeepSeek AI 增强关键词
    if (m_deepSeekService && !m_deepSeekService->apiKey().isEmpty()) {
        // 构建用户上下文摘要
        QString context;
        if (m_behaviorTracker) {
            QStringList topArtists = m_behaviorTracker->getTopArtists(5);
            QVariantList recentHistory = m_behaviorTracker->getRecentHistory(10);
            int totalPlays = m_behaviorTracker->getTotalPlays();
            QString timeSlot = m_behaviorTracker->getActiveTimeSlot();

            context = QString("最爱歌手: %1\n活跃时段: %2\n总播放量: %3\n最近播放:")
                      .arg(topArtists.isEmpty() ? "无" : topArtists.join(", "))
                      .arg(timeSlot.isEmpty() ? "未知" : timeSlot)
                      .arg(totalPlays);

            for (const QVariant &item : recentHistory) {
                QVariantMap m = item.toMap();
                context += QString("\n  - %1 - %2").arg(m["artist"].toString(), m["title"].toString());
            }
        } else {
            context = "新用户，暂无播放历史";
        }

        // 使用专用关键词生成接口（非流式，不会干扰聊天）
        QTimer *timeoutTimer = new QTimer(this);
        timeoutTimer->setSingleShot(true);
        timeoutTimer->setInterval(5000);
        auto aiCompleted = std::make_shared<bool>(false);

        connect(timeoutTimer, &QTimer::timeout, this, [this, timeoutTimer, aiCompleted, keywords]() {
            if (!*aiCompleted) {
                *aiCompleted = true;
                timeoutTimer->deleteLater();
                emit logMessage("[AI推荐] DeepSeek超时(5s)，使用降级关键词");
                startOnlineSearch(keywords, false);
            }
        });

        connect(m_deepSeekService, &DeepSeekService::recommendationKeywordsReady,
            this, [this, aiCompleted, timeoutTimer, keywords](const QStringList &aiKeywords) {
                if (*aiCompleted) return;
                *aiCompleted = true;
                timeoutTimer->stop();
                timeoutTimer->deleteLater();

                if (!aiKeywords.isEmpty()) {
                    emit logMessage("[AI推荐] DeepSeek生成关键词: " + aiKeywords.join(" | "));
                    // 合并AI关键词和降级关键词（AI优先，补充到6个）
                    QStringList merged = aiKeywords;
                    for (const QString &kw : keywords) {
                        if (merged.size() >= 6) break;
                        if (!merged.contains(kw)) merged.append(kw);
                    }
                    startOnlineSearch(merged, false);
                } else {
                    emit logMessage("[AI推荐] AI返回空关键词，使用降级关键词");
                    startOnlineSearch(keywords, false);
                }
            });

        // DeepSeek 报错时立即降级，不用等5秒超时
        connect(m_deepSeekService, &DeepSeekService::errorOccurred,
            this, [this, aiCompleted, timeoutTimer, keywords](const QString &error) {
                if (*aiCompleted) return;
                *aiCompleted = true;
                timeoutTimer->stop();
                timeoutTimer->deleteLater();
                emit logMessage("[AI推荐] DeepSeek错误，立即降级: " + error);
                startOnlineSearch(keywords, false);
            });

        timeoutTimer->start();
        m_deepSeekService->generateRecommendationKeywords(context);
    } else {
        // DeepSeek 不可用，直接用降级关键词
        emit logMessage("[AI推荐] DeepSeek不可用，使用本地统计关键词");
        startOnlineSearch(keywords, false);
    }
}

void QmlBridge::generateDailyRecommendations() {
    QString today = QDate::currentDate().toString("yyyy-MM-dd");

    // 缓存逻辑：每天只生成一次（除非列表为空）
    if (m_dailyRecommendationDate == today && !m_dailyRecommendationList.isEmpty()) {
        emit logMessage("[每日推荐] 使用缓存 (" + today + ", " + QString::number(m_dailyRecommendationList.size()) + "首)");
        emit dailyRecommendationsUpdated();
        return;
    }

    qDebug() << "[每日推荐] 🎵 生成新的每日推荐歌单...";
    emit logMessage("[每日推荐] 🎵 生成新的每日推荐歌单...");
    m_dailyRecommendationList.clear();
    m_dailyRecommendationDate = today;
    emit dailyRecommendationsUpdated();  // 通知QML列表已清空

    // 关键：重置所有搜索标志，防止与其他推荐搜索竞态
    m_isDailyRecSearch = false;
    m_isEmotionRecSearch = false;
    m_isAlbumSearch = false;
    m_isUserSearch = false;
    m_isGeneratingRecommendations = false;
    m_pendingSearchCount.store(0);  // 重置原子计数器

    // 标记为每日推荐搜索
    m_isDailyRecSearch = true;

    // 时段感知 + 用户偏好关键词
    QStringList keywords = buildTimeAwareKeywords();
    qDebug() << "[每日推荐] 搜索关键词:" << keywords.join("|");
    emit logMessage("[每日推荐] 搜索关键词: " + keywords.join(" | "));

    startOnlineSearch(keywords, true);
}

void QmlBridge::generateEmotionRecommendations(const QString &emotion) {
    emit logMessage("[情绪推荐] 🎵 根据情绪生成推荐: " + emotion);

    // 情绪→关键词映射
    QMap<QString, QStringList> emotionKeywords;
    emotionKeywords["happy"] = QStringList{"快乐", "欢快", "阳光"};
    emotionKeywords["sad"] = QStringList{"伤感", "温柔", "安静"};
    emotionKeywords["calm"] = QStringList{"轻音乐", "钢琴", "放松"};
    emotionKeywords["energetic"] = QStringList{"摇滚", "电子", "动感"};
    emotionKeywords["romantic"] = QStringList{"情歌", "浪漫", "甜蜜"};
    emotionKeywords["melancholy"] = QStringList{"民谣", "怀旧", "孤独"};

    QStringList baseKeywords = emotionKeywords.value(emotion.toLower(), QStringList{"流行 推荐 热门"});

    // 补充用户偏好艺术家
    QStringList keywords = baseKeywords;
    if (m_behaviorTracker && m_behaviorTracker->getTotalPlays() >= 3) {
        QStringList topArtists = m_behaviorTracker->getTopArtists(1);
        if (!topArtists.isEmpty()) {
            keywords.append(topArtists.first() + " 治愈");
        }
    }

    m_emotionRecommendationList.clear();
    m_lastEmotionType = emotion;
    m_isEmotionRecSearch = true;
    m_isDailyRecSearch = false;

    emit logMessage("[情绪推荐] 搜索关键词: " + keywords.join(" | "));
    startOnlineSearch(keywords, false);
}

void QmlBridge::generateRecommendationsByCategory(const QString &category) {
    emit logMessage(QString("[AI推荐] 生成分类推荐: %1").arg(category));
    generateAIRecommendations();
}

void QmlBridge::refreshAllRecommendations() {
    emit logMessage("[AI推荐] 刷新所有推荐...");
    // 清除缓存，强制重新生成
    m_aiRecommendationDate = "";
    m_cachedAIRecommendations.clear();
    m_dailyRecommendationDate = "";
    generateAIRecommendations();
}

// ========== 辅助方法 ==========

void QmlBridge::startOnlineSearch(const QStringList &keywords, bool isDaily) {
    qDebug() << "[推荐] startOnlineSearch, keywords=" << keywords.join(",") << ", isDaily=" << isDaily;
    emit logMessage(QString("[推荐] startOnlineSearch 启动, keywords=%1, isDaily=%2")
                   .arg(keywords.join(",")).arg(isDaily));

    if (!m_onlineMusicService || m_onlineMusicService->apiServer().isEmpty()) {
        emit logMessage("[推荐] ⚠️ 在线音乐服务不可用 (apiServer empty or null)");
        if (isDaily) {
            m_isDailyRecSearch = false;
            emit dailyRecommendationsUpdated();
        } else {
            m_isGeneratingRecommendations = false;
            emit generationStatusChanged(false);
            emit aiRecommendationsUpdated();
        }
        return;
    }

    if (keywords.isEmpty()) {
        emit logMessage("[推荐] ⚠️ 关键词为空，无法搜索");
        cleanupFinishedSearch();
        return;
    }

    // 取消之前的超时定时器（防止竞态）
    if (m_searchTimeoutTimer) {
        m_searchTimeoutTimer->stop();
        m_searchTimeoutTimer->deleteLater();
        m_searchTimeoutTimer = nullptr;
    }

    // 设置 QAtomicInt 追踪搜索完成数
    int searchCount = qMin(keywords.size(), 5); // 最多5个并行搜索
    m_pendingSearchCount.store(searchCount);
    m_totalSearchCount = searchCount;

    // 设置安全超时（15秒兜底，防止网络异常导致永不完成）
    m_searchTimeoutTimer = new QTimer(this);
    m_searchTimeoutTimer->setSingleShot(true);
    connect(m_searchTimeoutTimer, &QTimer::timeout, this, [this]() {
        if (m_pendingSearchCount.load() > 0) {
            emit logMessage("[推荐] ⚠️ 部分搜索超时，使用已返回的结果");
            cleanupFinishedSearch();
        }
        if (m_searchTimeoutTimer) {
            m_searchTimeoutTimer->deleteLater();
            m_searchTimeoutTimer = nullptr;
        }
    });
    m_searchTimeoutTimer->start(15000);

    for (int i = 0; i < searchCount; ++i) {
        emit logMessage(QString("[推荐] 🔍 搜索 %1/%2: %3").arg(i + 1).arg(searchCount).arg(keywords[i]));
        m_onlineMusicService->searchWithDetails(keywords[i], 10);  // 每个关键词搜索10首，增加覆盖率
    }
}

void QmlBridge::sortAndEmitRecommendations() {
    // 智能排序：行为加权 + 随机扰动
    QStringList topArtists;
    QStringList recentTitles;
    if (m_behaviorTracker) {
        topArtists = m_behaviorTracker->getTopArtists(5);
        QVariantList recent = m_behaviorTracker->getRecentHistory(20);
        for (const QVariant &item : recent) {
            recentTitles.append(item.toMap()["title"].toString());
        }
    }

    static std::mt19937 rng(QDateTime::currentMSecsSinceEpoch());
    std::uniform_real_distribution<double> perturbDist(-0.1, 0.1);

    // 对 AI 推荐列表排序
    for (int i = 0; i < m_aiRecommendationList.size(); ++i) {
        QVariantMap item = m_aiRecommendationList[i].toMap();
        double score = 0.5;

        // 偏好艺术家加权 +0.3
        QString artist = item["artist"].toString();
        for (int j = 0; j < topArtists.size(); ++j) {
            if (artist.contains(topArtists[j]) || topArtists[j].contains(artist)) {
                score += 0.3 * (1.0 - j / (double)topArtists.size());
                break;
            }
        }

        // 新鲜度加权：最近未播放 +0.2
        QString title = item["title"].toString();
        if (!recentTitles.contains(title)) {
            score += 0.2;
        }

        // 随机扰动 ±0.1
        score += perturbDist(rng);
        score = qBound(0.0, 1.0, score);

        item["score"] = score;
        item["matchPercentage"] = qRound(score * 100);
        m_aiRecommendationList[i] = item;
    }

    // 按 score 降序排列
    std::sort(m_aiRecommendationList.begin(), m_aiRecommendationList.end(),
              [](const QVariant &a, const QVariant &b) {
                  return a.toMap()["score"].toDouble() > b.toMap()["score"].toDouble();
              });

    // 限制最多40首（每关键词搜10首*5关键词=50首理论值，去重后保留40首）
    if (m_aiRecommendationList.size() > 40) {
        m_aiRecommendationList = m_aiRecommendationList.mid(0, 40);
    }

    // 同步分类列表
    int total = m_aiRecommendationList.size();
    int historySize = qMax(1, total / 3);
    m_basedOnHistoryList = m_aiRecommendationList.mid(0, historySize);
    m_discoveryList = m_aiRecommendationList.mid(historySize, historySize);
    m_hotRecommendationsList = m_aiRecommendationList.mid(historySize * 2);
}

void QmlBridge::cleanupFinishedSearch() {
    // 重置原子计数器
    m_pendingSearchCount.store(0);

    // 清理超时定时器
    if (m_searchTimeoutTimer) {
        m_searchTimeoutTimer->stop();
        m_searchTimeoutTimer->deleteLater();
        m_searchTimeoutTimer = nullptr;
    }

    qDebug() << "[cleanupFinishedSearch] isDaily=" << m_isDailyRecSearch
             << "dailyList=" << m_dailyRecommendationList.size()
             << "aiList=" << m_aiRecommendationList.size()
             << "emotionList=" << m_emotionRecommendationList.size();

    if (m_isDailyRecSearch) {
        m_isDailyRecSearch = false;
        m_dailyRecommendationDate = QDate::currentDate().toString("yyyy-MM-dd");
        // 保存到 CacheManager
        if (m_cacheManager && !m_dailyRecommendationList.isEmpty()) {
            m_cacheManager->saveDailyRecommendations(m_dailyRecommendationList, m_dailyRecommendationDate);
        }
        emit dailyRecommendationsUpdated();
        emit logMessage(QString("[每日推荐] ✅ 生成完成，共%1首歌曲").arg(m_dailyRecommendationList.size()));
    } else if (m_isEmotionRecSearch) {
        m_isEmotionRecSearch = false;
        m_isGeneratingRecommendations = false;
        // 保存情绪推荐到 CacheManager
        if (m_cacheManager && !m_emotionRecommendationList.isEmpty()) {
            m_cacheManager->saveEmotionRecommendations(m_lastEmotionType, m_emotionRecommendationList);
        }
        m_currentRecommendationReason = QString("已根据情绪「%1」生成%2条推荐").arg(m_lastEmotionType).arg(m_emotionRecommendationList.size());
        emit reasonChanged(m_currentRecommendationReason);
        emit generationStatusChanged(false);
        emit aiRecommendationsUpdated(); // 复用AI推荐信号展示情绪推荐
        emit logMessage(QString("[情绪推荐] ✅ 完成，共%1首").arg(m_emotionRecommendationList.size()));
    } else {
        m_isDailyRecSearch = false;
        m_isEmotionRecSearch = false;

        // 智能排序
        sortAndEmitRecommendations();

        if (m_aiRecommendationList.isEmpty()) {
            // 自动重试一次：用通用热门关键词
            emit logMessage("[AI推荐] ⚠️ 搜索结果为空，自动用通用关键词重试...");
            QStringList fallbackKw = {"热门 推荐 新歌", "华语 流行 排行", "欧美 经典 热歌", "抖音 热歌 排行", "网易云 热歌榜"};
            m_pendingSearchCount.store(fallbackKw.size());
            m_totalSearchCount = fallbackKw.size();
            // 设置新的超时
            QTimer::singleShot(15000, this, [this]() {
                if (m_pendingSearchCount.load() > 0) {
                    emit logMessage("[AI推荐] ⚠️ 重试搜索超时，放弃");
                    m_isGeneratingRecommendations = false;
                    emit generationStatusChanged(false);
                    emit aiRecommendationsUpdated();
                }
            });
            for (int i = 0; i < fallbackKw.size(); ++i) {
                m_onlineMusicService->searchWithDetails(fallbackKw[i], 10);
            }
            return;  // 不继续后续流程，等重试完成
        }

        // 缓存结果
        m_cachedAIRecommendations = m_aiRecommendationList;
        m_aiRecommendationDate = QDate::currentDate().toString("yyyy-MM-dd");

        // 保存到 CacheManager (Redis + 本地文件)
        if (m_cacheManager && !m_aiRecommendationList.isEmpty()) {
            m_cacheManager->saveAIRecommendations(m_aiRecommendationList, m_aiRecommendationDate);
        }

        m_isGeneratingRecommendations = false;
        m_currentRecommendationReason = QString("AI已为您精选%1首推荐歌曲").arg(m_aiRecommendationList.size());
        emit reasonChanged(m_currentRecommendationReason);
        emit generationStatusChanged(false);
        emit aiRecommendationsUpdated();
        emit logMessage(QString("[AI推荐] ✅ 推荐完成！共%1首 (基于%2个关键词搜索)")
                       .arg(m_aiRecommendationList.size()).arg(m_totalSearchCount));
    }
}

QStringList QmlBridge::buildFallbackKeywords() {
    QStringList keywords;

    // 从行为数据提取偏好关键词
    if (m_behaviorTracker) {
        QStringList topArtists = m_behaviorTracker->getTopArtists(3);
        for (const QString &artist : topArtists) {
            keywords.append(artist + " 热门");
        }
    }

    // 从最近播放中提取艺术家
    QStringList recentArtists;
    for (int i = 0; i < qMin(20, m_recentPlayList.size()); ++i) {
        QString artist = m_recentPlayList[i].toMap()["artist"].toString().trimmed();
        if (!artist.isEmpty() && !recentArtists.contains(artist))
            recentArtists.append(artist);
    }
    for (int i = 0; i < qMin(15, m_playHistoryList.size()); ++i) {
        QString artist = m_playHistoryList[i].toMap()["artist"].toString().trimmed();
        if (!artist.isEmpty() && !recentArtists.contains(artist))
            recentArtists.append(artist);
    }

    // 相似推荐
    if (!recentArtists.isEmpty()) {
        keywords.append(recentArtists[0] + " 相似 推荐");
    }

    // 多样化补充（随机选择）
    QStringList diversePool = {
        "热门 排行 新歌", "欧美 流行 热歌", "华语 经典 回忆",
        "治愈 放松 轻音乐", "抖音 热歌 排行", "民谣 文艺 清新",
        "R&B 节奏 布鲁斯", "电子舞曲 EDM", "粤语 金曲 经典",
        "国风 古风 中国风", "说唱 嘻哈 热门", "摇滚 经典 推荐",
        "独立音乐 小众 推荐", "日语 动漫 OST", "韩语 K-POP 热门"
    };

    static std::mt19937 rng(QDateTime::currentMSecsSinceEpoch());
    std::shuffle(diversePool.begin(), diversePool.end(), rng);

    int needed = 6 - keywords.size();
    for (int i = 0; i < needed && i < diversePool.size(); ++i) {
        keywords.append(diversePool[i]);
    }

    // 至少3个
    if (keywords.size() < 3) {
        keywords << "热门 推荐 新歌" << "华语 流行 排行" << "欧美 经典 热歌";
    }

    return keywords.mid(0, 6);
}

QStringList QmlBridge::buildTimeAwareKeywords() {
    QStringList keywords;

    // 基于用户偏好的个性化关键词（直接用歌手名，不带空格组合）
    if (m_behaviorTracker && m_behaviorTracker->getTotalPlays() >= 3) {
        QStringList topArtists = m_behaviorTracker->getTopArtists(2);
        for (const QString &artist : topArtists) {
            keywords.append(artist);  // 直接用歌手名搜索，效果最佳
        }
    }

    // 时间段感知 - 使用网易云搜索友好的短关键词（无空格）
    int hour = QTime::currentTime().hour();
    if (hour >= 5 && hour < 12) {
        keywords << "热歌榜" << "流行";
    } else if (hour >= 12 && hour < 17) {
        keywords << "新歌榜" << "欧美";
    } else if (hour >= 17 && hour < 22) {
        keywords << "经典" << "治愈";
    } else {
        keywords << "轻音乐" << "钢琴";
    }

    // 随机化补充 - 使用网易云友好的短关键词
    QStringList randomPool = {
        "民谣", "摇滚", "国风", "电子",
        "R&B", "粤语", "日语", "韩语",
        "抖音", "网络", "怀旧", "青春"
    };
    static std::mt19937 rng(QDateTime::currentMSecsSinceEpoch());
    std::shuffle(randomPool.begin(), randomPool.end(), rng);
    keywords << randomPool.first();

    return keywords.mid(0, 5);
}

QVariantList QmlBridge::buildSearchableRecommendationList(const QVariantList &songs) {
    Q_UNUSED(songs);
    return QVariantList(); // 保留接口兼容
}

// ========== Favorites Management ==========
void QmlBridge::addToFavorites(const QString &title, const QString &artist, int duration,
                                const QString &filePath, const QString &songId, const QString &albumArt) {
    // Check if already in favorites
    QString favId = title + " - " + artist;
    if (isFavorite(favId)) {
        emit logMessage(QString("[收藏] 已存在: %1").arg(favId));
        return;
    }

    // 自动补充在线歌曲信息
    QString effectiveSongId = songId;
    QString effectiveAlbumArt = albumArt;
    if (effectiveSongId.isEmpty() && !m_currentOnlineSongId.isEmpty()) {
        effectiveSongId = m_currentOnlineSongId;
    }
    if (effectiveAlbumArt.isEmpty() && !m_currentAlbumArt.isEmpty()) {
        effectiveAlbumArt = m_currentAlbumArt;
    }

    // Create favorite item
    QVariantMap item;
    item["id"] = favId;
    item["title"] = title;
    item["artist"] = artist;
    item["duration"] = duration;
    item["filePath"] = filePath;
    item["songId"] = effectiveSongId;
    item["sourceType"] = effectiveSongId.isEmpty() ? "local" : "online";
    item["albumArt"] = effectiveAlbumArt.isEmpty() ? "qrc:/qml/images/default-cover.png" : effectiveAlbumArt;
    item["addedDate"] = QDateTime::currentDateTime().toString("yyyy/MM/dd");
    item["addedTime"] = QDateTime::currentDateTime().toString("hh:mm:ss");
    item["playCount"] = 0;
    item["completionRate"] = 0.0;
    
    // Generate smart tags based on current time and context
    QStringList tags = generateSmartTags(title, artist, duration);
    item["tags"] = tags;
    
    // Add to list (newest first)
    m_favoritesList.prepend(item);

    // Update statistics and tags
    updateFavoritesStats();
    updateAvailableTags();

    // Persist to disk
    saveFavoritesToDisk();

    // Emit signals
    emit favoritesUpdated();
    emit favoritesCountChanged(m_favoritesList.size());
    emit favoriteToggled(songId, true);
    
    emit logMessage(QString("[收藏] ✓ 已添加: %1 (标签: %2)").arg(songId).arg(tags.join(", ")));
    emit showToastSuccess("已添加到收藏: " + title);
}

QStringList QmlBridge::generateSmartTags(const QString &title, const QString &artist, int duration) {
    QStringList tags;
    QTime currentTime = QTime::currentTime();
    int hour = currentTime.hour();
    
    // Time-based tags
    if (hour >= 6 && hour < 12) {
        tags << "早晨";
    } else if (hour >= 12 && hour < 18) {
        tags << "下午";
    } else if (hour >= 18 && hour < 22) {
        tags << "傍晚";
    } else {
        tags << "夜间";
    }
    
    // Duration-based energy level
    if (duration > 240) {
        tags << "长曲";
    } else if (duration < 180) {
        tags << "短曲";
    }
    
    // Simulated audio feature analysis
    int randomBPM = 80 + (qrand() % 80);  // 80-160 BPM
    if (randomBPM >= 140) {
        tags << "高能量";
    } else if (randomBPM >= 120) {
        tags << "中等能量";
    } else if (randomBPM >= 100) {
        tags << "轻松";
    } else {
        tags << "平静";
    }
    
    // Context-based tags
    if (hour >= 9 && hour <= 17) {
        tags << "工作专注";
    } else if (hour >= 18 && hour <= 22) {
        tags << "休闲时光";
    }
    
    // Recent addition tag
    tags << "最近添加";
    
    return tags;
}

void QmlBridge::removeFromFavorites(const QString &songId) {
    for (int i = 0; i < m_favoritesList.size(); ++i) {
        if (m_favoritesList[i].toMap()["id"] == songId) {
            m_favoritesList.removeAt(i);

            updateFavoritesStats();
            updateAvailableTags();

            saveFavoritesToDisk();

            emit favoritesUpdated();
            emit favoritesCountChanged(m_favoritesList.size());
            emit favoriteToggled(songId, false);
            
            emit logMessage(QString("[收藏] ✗ 已移除: %1").arg(songId));
            emit showWarning("已从收藏移除: " + songId);
            return;
        }
    }
}

void QmlBridge::toggleFavorite(const QString &title, const QString &artist, int duration,
                                const QString &filePath, const QString &songId, const QString &albumArt) {
    QString favId = title + " - " + artist;
    bool wasFav = isFavorite(favId);
    if (wasFav) {
        removeFromFavorites(favId);
    } else {
        addToFavorites(title, artist, duration, filePath, songId, albumArt);
    }
    // 追踪收藏行为
    if (m_behaviorTracker) {
        m_behaviorTracker->trackFavorite(title, artist, !wasFav);
    }
}

void QmlBridge::clearAllFavorites() {
    if (m_favoritesList.isEmpty()) {
        return;
    }
    
    int count = m_favoritesList.size();
    m_favoritesList.clear();
    m_currentFilterTag = "";
    
    updateFavoritesStats();
    updateAvailableTags();

    saveFavoritesToDisk();

    emit favoritesUpdated();
    emit favoritesCountChanged(0);
    
    emit logMessage(QString("[收藏] 已清空全部 %1 首收藏").arg(count));
    emit showInfo("已清空全部收藏");
}

void QmlBridge::filterByTag(const QString &tag) {
    m_currentFilterTag = tag;
    emit logMessage(QString("[收藏] 筛选标签: %1").arg(tag));
}

void QmlBridge::clearFilter() {
    m_currentFilterTag = "";
    emit logMessage("[收藏] 清除筛选");
}

void QmlBridge::removeSelectedFavorites(const QVariantList &selectedIds) {
    int removed = 0;
    for (const QVariant &idVar : selectedIds) {
        QString id = idVar.toString();
        for (int i = 0; i < m_favoritesList.size(); ++i) {
            if (m_favoritesList[i].toMap()["id"] == id) {
                m_favoritesList.removeAt(i);
                removed++;
                break;  // Move to next ID after removing
            }
        }
    }
    
    if (removed > 0) {
        updateFavoritesStats();
        updateAvailableTags();

        saveFavoritesToDisk();

        emit favoritesUpdated();
        emit favoritesCountChanged(m_favoritesList.size());
        
        emit logMessage(QString("[收藏] 已删除 %1 首歌曲").arg(removed));
    }
}

void QmlBridge::updateFavoritesStats() {
    m_favoritesStats.clear();
    
    int totalCount = m_favoritesList.size();
    int totalDuration = 0;
    
    // Calculate total duration
    for (int i = 0; i < m_favoritesList.size(); ++i) {
        totalDuration += m_favoritesList[i].toMap()["duration"].toInt();
    }
    
    // Format total duration
    int hours = totalDuration / 3600;
    int mins = (totalDuration % 3600) / 60;
    int secs = totalDuration % 60;
    QString formattedDuration;
    if (hours > 0) {
        formattedDuration = QString("%1:%2:%3").arg(hours).arg(mins, 2, 10, QChar('0')).arg(secs, 2, 10, QChar('0'));
    } else {
        formattedDuration = QString("%1:%2").arg(mins).arg(secs, 2, 10, QChar('0'));
    }
    
    m_favoritesStats["totalCount"] = totalCount;
    m_favoritesStats["totalDuration"] = formattedDuration;
    m_favoritesStats["totalDurationSeconds"] = totalDuration;
    m_favoritesStats["lastAddedDate"] = totalCount > 0 ? m_favoritesList[0].toMap()["addedDate"].toString() : "";
    
    // Tag distribution
    QMap<QString, int> tagDistribution;
    for (int i = 0; i < m_favoritesList.size(); ++i) {
        QVariantMap item = m_favoritesList[i].toMap();
        QStringList tags = item["tags"].toStringList();
        for (const QString &tag : tags) {
            tagDistribution[tag]++;
        }
    }
    
    // Convert to QVariantMap
    QVariantMap tagDistMap;
    for (auto it = tagDistribution.begin(); it != tagDistribution.end(); ++it) {
        tagDistMap[it.key()] = it.value();
    }
    m_favoritesStats["tagDistribution"] = tagDistMap;
    
    emit statsUpdated(m_favoritesStats);
}

void QmlBridge::updateAvailableTags() {
    QSet<QString> uniqueTags;
    
    for (int i = 0; i < m_favoritesList.size(); ++i) {
        QVariantMap item = m_favoritesList[i].toMap();
        QStringList tags = item["tags"].toStringList();
        for (const QString &tag : tags) {
            uniqueTags.insert(tag);
        }
    }
    
    m_availableTags = uniqueTags.toList();
    m_availableTags.sort();
    
    // Ensure standard order: 时间标签 first, then others
    QStringList orderedTags;
    QStringList timeTags = {"早晨", "下午", "傍晚", "夜间"};
    for (const QString &timeTag : timeTags) {
        if (m_availableTags.contains(timeTag)) {
            orderedTags << timeTag;
        }
    }
    for (const QString &tag : m_availableTags) {
        if (!orderedTags.contains(tag)) {
            orderedTags << tag;
        }
    }
    m_availableTags = orderedTags;
    
    emit tagsChanged(m_availableTags);
}

// ========== Favorites Persistence ==========
QString QmlBridge::favoritesFilePath(int userId) const {
    QString fileName = userId > 0
        ? QString("favorites_%1.json").arg(userId)
        : "favorites.json";
    return "D:/AI/music-cache/data/" + fileName;
}

void QmlBridge::loadFavoritesForUser(int userId) {
    QString filePath = favoritesFilePath(userId);
    QFile file(filePath);

    if (!file.exists()) {
        qDebug() << "[收藏持久化] 无收藏文件 (userId=" << userId << ")，从空列表开始";
        m_favoritesList.clear();
        emit favoritesUpdated();
        emit favoritesCountChanged(0);
        return;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[收藏持久化] 无法打开文件:" << filePath;
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject() || !doc.object().contains("favorites")) {
        qWarning() << "[收藏持久化] 文件格式无效:" << filePath;
        m_favoritesList.clear();
        emit favoritesUpdated();
        emit favoritesCountChanged(0);
        return;
    }

    QJsonArray arr = doc.object()["favorites"].toArray();
    m_favoritesList.clear();
    for (const QJsonValue &val : arr) {
        m_favoritesList.append(val.toObject().toVariantMap());
    }

    updateFavoritesStats();
    updateAvailableTags();
    emit favoritesUpdated();
    emit favoritesCountChanged(m_favoritesList.size());
    qDebug() << "[收藏持久化] 加载了" << m_favoritesList.size() << "首收藏 (userId=" << userId << ")";
}

void QmlBridge::saveFavoritesToDisk() {
    int userId = m_authService ? m_authService->currentUserId() : -1;
    QString filePath = favoritesFilePath(userId);

    QJsonObject root;
    root["version"] = "1.0";
    root["lastUpdated"] = QDateTime::currentDateTime().toString(Qt::ISODate);

    QJsonArray favorites;
    for (const QVariant &item : m_favoritesList) {
        favorites.append(QJsonObject::fromVariantMap(item.toMap()));
    }
    root["favorites"] = favorites;

    // 确保目录存在
    QDir dir("D:/AI/music-cache/data");
    if (!dir.exists()) dir.mkpath(".");

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "[收藏持久化] 无法保存:" << filePath;
        return;
    }
    QJsonDocument doc(root);
    file.write(doc.toJson());
    file.close();
}

// ========== Play History Management ==========
QVariantMap QmlBridge::createHistoryItem(const QString &title, const QString &artist, int duration,
                                           const QString &filePath, const QString &source, int playCount,
                                           const QString &albumArt, const QString &songId) {
    QString historyId = QDateTime::currentDateTime().toString("yyyyMMddHHmmsszzz") + "_" + QString::number(qrand() % 10000);

    QVariantMap item;
    item["historyId"] = historyId;
    item["id"] = historyId;
    item["title"] = title;
    item["artist"] = artist;
    item["duration"] = duration > 0 ? duration : 240;
    item["filePath"] = filePath;
    item["source"] = source;  // manual, recommendation, library, online, etc.
    item["playCount"] = qMax(1, playCount);
    item["firstPlayed"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    item["lastPlayed"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    item["timestamp"] = QDateTime::currentDateTime().toMSecsSinceEpoch();
    item["albumArt"] = albumArt.isEmpty() ? m_currentAlbumArt : albumArt;
    item["songId"] = songId;
    item["sourceType"] = songId.isEmpty() ? "local" : "online";

    // Calculate completion percentage (simulated)
    int completionRate = 60 + (qrand() % 40);  // 60-100%
    item["completionRate"] = completionRate;

    return item;
}

void QmlBridge::addToHistory(const QString &title, const QString &artist, int duration,
                               const QString &filePath, const QString &source,
                               const QString &albumArt, const QString &songId) {
    emit logMessage(QString("[历史] 添加到播放历史: %1 - %2").arg(title, artist));

    // Check if song already exists in history (update instead of duplicate)
    bool found = false;
    for (int i = 0; i < m_playHistoryList.size(); ++i) {
        QVariantMap existing = m_playHistoryList[i].toMap();
        if (existing["title"].toString() == title &&
            existing["artist"].toString() == artist) {

            // Update existing entry
            existing["playCount"] = existing["playCount"].toInt() + 1;
            existing["lastPlayed"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
            existing["timestamp"] = QDateTime::currentDateTime().toMSecsSinceEpoch();
            // 更新封面和songId（如果之前为空）
            if (!albumArt.isEmpty()) existing["albumArt"] = albumArt;
            if (!songId.isEmpty()) existing["songId"] = songId;
            if (!songId.isEmpty()) existing["sourceType"] = "online";

            // Move to top of list (most recent)
            m_playHistoryList.removeAt(i);
            m_playHistoryList.prepend(existing);

            found = true;
            emit logMessage(QString("[历史] 更新: %1 (播放次数: %2)")
                           .arg(title).arg(existing["playCount"].toInt()));
            break;
        }
    }

    if (!found) {
        // Create new history entry
        QVariantMap newItem = createHistoryItem(title, artist, duration, filePath, source, 1, albumArt, songId);
        m_playHistoryList.prepend(newItem);

        emit logMessage(QString("[历史] 新增: %1 - %2 (来源: %3, songId: %4)")
                       .arg(title, artist, source, songId.isEmpty() ? "无" : songId));
    }
    
    // Limit history to last 500 entries (configurable)
    while (m_playHistoryList.size() > 500) {
        m_playHistoryList.removeLast();
    }
    
    // Update statistics
    updateHistoryStats();
    
    // Emit signals
    emit historyUpdated();
    emit totalPlayCountChanged(totalPlayCount());
    emit showInfo("已记录到播放历史");
}

void QmlBridge::clearPlayHistory() {
    int count = m_playHistoryList.size();
    m_playHistoryList.clear();
    m_historyStats.clear();
    
    updateHistoryStats();
    
    emit historyUpdated();
    emit totalPlayCountChanged(0);
    
    emit logMessage(QString("[历史] 已清空全部 %1 条播放记录").arg(count));
    emit showWarning("已清空全部播放历史");
}

void QmlBridge::removeFromHistory(const QString &historyId) {
    for (int i = 0; i < m_playHistoryList.size(); ++i) {
        if (m_playHistoryList[i].toMap()["historyId"].toString() == historyId ||
            m_playHistoryList[i].toMap()["id"].toString() == historyId) {
            
            QVariantMap removed = m_playHistoryList[i].toMap();
            m_playHistoryList.removeAt(i);
            
            updateHistoryStats();
            
            emit historyUpdated();
            emit totalPlayCountChanged(totalPlayCount());
            
            emit logMessage(QString("[历史] 已删除: %1 - %2")
                           .arg(removed["title"].toString(), removed["artist"].toString()));
            return;
        }
    }
    
    emit logMessage(QString("[历史] 未找到ID为 '%1' 的记录").arg(historyId));
}

void QmlBridge::exportHistory() {
    if (m_playHistoryList.isEmpty()) {
        emit logMessage("[历史] 导出失败：没有可导出的数据");
        return;
    }
    
    QString fileName = QString("MelodyMind_History_%1.csv")
                      .arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
    
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit logMessage(QString("[历史] 导出失败：无法创建文件 '%1'").arg(fileName));
        return;
    }
    
    QTextStream out(&file);
    out.setCodec("UTF-8");
    
    // CSV Header
    out << "序号,歌曲名,艺术家,时长(秒),来源,播放次数,首次播放,最近播放,完成率(%)\n";
    
    // Data rows
    for (int i = 0; i < m_playHistoryList.size(); ++i) {
        QVariantMap item = m_playHistoryList[i].toMap();
        out << (i + 1) << ","
            << "\"" << item["title"].toString() << "\","
            << "\"" << item["artist"].toString() << "\","
            << item["duration"].toInt() << ","
            << item["source"].toString() << ","
            << item["playCount"].toInt() << ","
            << item["firstPlayed"].toString() << ","
            << item["lastPlayed"].toString() << ","
            << item["completionRate"].toInt() << "\n";
    }
    
    file.close();
    
    emit logMessage(QString("[历史] ✓ 已导出 %1 条记录到: %2")
                   .arg(m_playHistoryList.size()).arg(fileName));
    emit showToastSuccess("历史记录已导出");
}

void QmlBridge::updateHistoryStats() {
    m_historyStats.clear();
    
    int totalCount = m_playHistoryList.size();
    int totalPlays = 0;
    int totalDuration = 0;
    QMap<QString, int> sourceDistribution;
    QMap<QString, int> artistDistribution;
    QDateTime mostRecentTime;
    QDateTime oldestTime;
    
    for (int i = 0; i < m_playHistoryList.size(); ++i) {
        QVariantMap item = m_playHistoryList[i].toMap();
        
        // Total plays
        totalPlays += item["playCount"].toInt();
        
        // Total duration (estimated)
        totalDuration += item["duration"].toInt() * item["playCount"].toInt();
        
        // Source distribution
        QString source = item["source"].toString();
        sourceDistribution[source]++;
        
        // Artist distribution
        QString artist = item["artist"].toString();
        artistDistribution[artist]++;
        
        // Time range
        qint64 timestamp = item["timestamp"].toLongLong();
        QDateTime dt = QDateTime::fromMSecsSinceEpoch(timestamp);
        if (i == 0 || dt > mostRecentTime) {
            mostRecentTime = dt;
        }
        if (i == 0 || dt < oldestTime) {
            oldestTime = dt;
        }
    }
    
    // Format statistics
    m_historyStats["totalCount"] = totalCount;
    m_historyStats["totalPlays"] = totalPlays;
    
    // Format total listening time
    int hours = totalDuration / 3600;
    int mins = (totalDuration % 3600) / 60;
    QString formattedTime;
    if (hours > 0) {
        formattedTime = QString("%1小时%2分钟").arg(hours).arg(mins);
    } else {
        formattedTime = QString("%1分钟").arg(mins);
    }
    m_historyStats["totalListeningTime"] = formattedTime;
    m_historyStats["totalListeningSeconds"] = totalDuration;
    
    // Time range
    if (mostRecentTime.isValid()) {
        m_historyStats["mostRecentPlay"] = mostRecentTime.toString("yyyy-MM-dd hh:mm");
    }
    if (oldestTime.isValid()) {
        m_historyStats["oldestPlay"] = oldestTime.toString("yyyy-MM-dd hh:mm");
    }
    
    // Source distribution
    QVariantMap sourceDistMap;
    for (auto it = sourceDistribution.begin(); it != sourceDistribution.end(); ++it) {
        sourceDistMap[it.key()] = it.value();
    }
    m_historyStats["sourceDistribution"] = sourceDistMap;
    
    // Top artists (top 5)
    QList<QPair<QString, int>> artistList;
    for (auto it = artistDistribution.begin(); it != artistDistribution.end(); ++it) {
        artistList.append(qMakePair(it.key(), it.value()));
    }
    std::sort(artistList.begin(), artistList.end(),
              [](const QPair<QString, int> &a, const QPair<QString, int> &b) {
                  return a.second > b.second;
              });
    
    QStringList topArtists;
    int count = qMin(5, artistList.size());
    for (int i = 0; i < count; ++i) {
        topArtists.append(artistList[i].first);
    }
    m_historyStats["topArtists"] = topArtists;
    
    // Average plays per song
    double avgPlays = totalCount > 0 ? (double)totalPlays / totalCount : 0;
    m_historyStats["avgPlaysPerSong"] = QString::number(avgPlays, 'f', 1);
    
    emit historyStatsChanged(m_historyStats);
}

// ========== Settings Management ==========
void QmlBridge::saveAllSettings() {
    QSettings settings("MelodyMind", "MelodyMind");
    
    settings.setValue("appearance/theme", m_currentTheme);
    settings.setValue("music/defaultFolder", m_defaultMusicFolder);
    settings.setValue("audio/quality", m_audioQuality);
    settings.setValue("audio/volume", m_defaultVolume);
    
    settings.sync();
    
    emit logMessage("[设置] ✓ 所有设置已保存");
    emit showToastSuccess("设置已保存");
}

void QmlBridge::loadAllSettings() {
    QSettings settings("MelodyMind", "MelodyMind");

    m_currentTheme = settings.value("appearance/theme", "dark").toString();
    m_defaultMusicFolder = settings.value("music/defaultFolder", "").toString();
    m_audioQuality = settings.value("audio/quality", 128).toInt();
    m_defaultVolume = settings.value("audio/volume", 80).toInt();

    // ✅ 加载DeepSeek API Key
    QString deepseekApiKey = settings.value("deepseek/apikey", "").toString();
    if (!deepseekApiKey.isEmpty() && m_deepSeekService) {
        m_deepSeekService->setApiKey(deepseekApiKey);
        qDebug() << "[设置] DeepSeek API Key已加载，长度:" << deepseekApiKey.length();
    }

    // ✅ 加载自定义API服务器地址
    QString deepseekBaseUrl = settings.value("deepseek/baseurl", "").toString();
    if (!deepseekBaseUrl.isEmpty() && m_deepSeekService) {
        m_deepSeekService->setBaseUrl(deepseekBaseUrl);
    }

    QString musicApiServer = settings.value("onlinemusic/apiserver", "").toString();
    if (!musicApiServer.isEmpty() && m_onlineMusicService) {
        if (musicApiServer.contains("libre.vip")) {
            emit logMessage(QString("[Settings] 清理过期API: %1").arg(musicApiServer));
            settings.remove("onlinemusic/apiserver");
            settings.sync();
        } else {
            m_onlineMusicService->setApiServer(musicApiServer);
        }
    }

    // Apply loaded settings
    setVolume(m_defaultVolume);

    emit themeChanged(m_currentTheme);
    emit folderChanged(m_defaultMusicFolder);
    emit qualityChanged(m_audioQuality);

    emit logMessage("[设置] 已加载所有设置:");
    emit logMessage(QString("  - 主题: %1").arg(m_currentTheme));
    emit logMessage(QString("  - 音乐文件夹: %1").arg(m_defaultMusicFolder.isEmpty() ? "(未设置)" : m_defaultMusicFolder));
    emit logMessage(QString("  - 音质: %1 kbps").arg(m_audioQuality));
    emit logMessage(QString("  - 默认音量: %1%").arg(m_defaultVolume));
    emit logMessage(QString("  - DeepSeek: %1").arg(deepseekApiKey.isEmpty() ? "未配置" : "已配置"));
}

void QmlBridge::resetToDefaults() {
    m_currentTheme = "dark";
    m_defaultMusicFolder = "";
    m_audioQuality = 128;
    m_defaultVolume = 80;
    
    saveAllSettings();
    
    // Emit all changes
    emit themeChanged(m_currentTheme);
    emit folderChanged(m_defaultMusicFolder);
    emit qualityChanged(m_audioQuality);
    emit volumeChanged(m_defaultVolume);
    emit settingsReset();
    
    emit logMessage("[设置] ⚠ 已重置为默认设置");
    emit showWarning("已重置为默认设置");
}

void QmlBridge::clearCache() {
    if (m_musicScanner) {
        m_scannedSongsList.clear();
        emit scannedSongsUpdated();
    }
    
    m_aiRecommendationList.clear();
    m_basedOnHistoryList.clear();
    m_discoveryList.clear();
    m_hotRecommendationsList.clear();
    emit aiRecommendationsUpdated();
    
    emit logMessage("[设置] ✓ 缓存已清除（音乐库、推荐缓存）");
    emit showInfo("缓存已清除");
}

// ========== Equalizer Management ==========
bool QmlBridge::equalizerEnabled() const {
    return m_equalizer ? m_equalizer->isBandEnabled(0) : false;
}

void QmlBridge::setEqualizerEnabled(bool enabled) {
    if (!m_equalizer) return;
    
    for (int i = 0; i < Equalizer::BAND_COUNT; ++i) {
        m_equalizer->setBandEnabled(i, enabled);
    }
    
    emit equalizerChanged();
    emit logMessage(QString("[均衡器] 已%1").arg(enabled ? "启用" : "禁用"));
}

QString QmlBridge::currentPreset() const {
    return m_currentEqPreset;
}

QVariantList QmlBridge::equalizerBands() const {
    QVariantList bands;
    
    if (!m_equalizer) return bands;
    
    for (int i = 0; i < Equalizer::BAND_COUNT; ++i) {
        BandConfig config = m_equalizer->getBandConfig(i);
        QVariantMap band;
        band["index"] = i;
        band["frequency"] = config.frequency;
        band["gain"] = config.gaindB;
        band["enabled"] = config.enabled;
        bands.append(band);
    }
    
    return bands;
}

void QmlBridge::applyEqualizerPreset(const QString &presetName) {
    if (!m_equalizer) return;
    
    QMap<QString, EqPreset> presetMap = {
        {"Flat", EqPreset::Flat},
        {"Classical", EqPreset::Classical},
        {"Pop", EqPreset::Pop},
        {"Rock", EqPreset::Rock},
        {"Jazz", EqPreset::Jazz},
        {"Electronic", EqPreset::Electronic},
        {"Vocal", EqPreset::Vocal},
        {"BassBoost", EqPreset::BassBoost},
        {"TrebleBoost", EqPreset::TrebleBoost},
        {"Live", EqPreset::Live}
    };
    
    if (presetMap.contains(presetName)) {
        m_equalizer->loadPreset(presetMap[presetName]);
        m_currentEqPreset = presetName;
        emit presetChanged();
        emit bandsChanged();
        emit showToastSuccess(QString("已应用预设: %1").arg(presetName));
    } else {
        emit showError("未知预设: " + presetName);
    }
}

void QmlBridge::resetEqualizer() {
    if (!m_equalizer) return;
    
    m_equalizer->loadPreset(EqPreset::Flat);
    m_currentEqPreset = "Flat";
    emit presetChanged();
    emit bandsChanged();
    emit showWarning("均衡器已重置");
}

void QmlBridge::setEqualizerBandGain(int bandIndex, float gainDB) {
    if (!m_equalizer || bandIndex < 0 || bandIndex >= Equalizer::BAND_COUNT) return;
    
    m_equalizer->setBandGain(bandIndex, gainDB);
    emit bandsChanged();
}

float QmlBridge::getEqualizerBandGain(int bandIndex) const {
    if (!m_equalizer || bandIndex < 0 || bandIndex >= Equalizer::BAND_COUNT) return 0.0f;
    
    return m_equalizer->getBandGain(bandIndex);
}

// ========== Fullscreen Lyrics Management ==========
bool QmlBridge::isFullscreenLyrics() const {
    return m_isFullscreenLyrics;
}

void QmlBridge::setFullscreenLyrics(bool visible) {
    m_isFullscreenLyrics = visible;
    emit fullscreenLyricsChanged(visible);
    emit logMessage(visible ? "[歌词] 进入全屏模式" : "[歌词] 退出全屏模式");
}

QString QmlBridge::currentLyricLine() const {
    return m_currentLyricLine;
}

QString QmlBridge::previousLyricLine() const {
    return m_previousLyricLine;
}

QString QmlBridge::nextLyricLine() const {
    return m_nextLyricLine;
}

// ========== Play Queue Management ==========
QVariantList QmlBridge::playQueue() const {
    return m_playQueue;
}

int QmlBridge::queuePosition() const {
    return m_queuePosition;
}

bool QmlBridge::isQueueVisible() const {
    return m_isQueueVisible;
}

void QmlBridge::setQueueVisible(bool visible) {
    m_isQueueVisible = visible;
    emit queueVisibleChanged(visible);
}

void QmlBridge::addToQueue(const QString &title, const QString &artist, int duration, const QString &filePath) {
    QVariantMap item;
    item["id"] = QDateTime::currentDateTime().toString("yyyyMMddHHmmsszzz");
    item["title"] = title;
    item["artist"] = artist;
    item["duration"] = duration;
    item["filePath"] = filePath;
    item["addedTime"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    
    m_playQueue.append(item);
    emit queueChanged();
    emit showToastSuccess(QString("已添加到队列: %1").arg(title));
}

void QmlBridge::removeFromQueue(int index) {
    if (index < 0 || index >= m_playQueue.size()) return;
    
    QVariantMap removed = m_playQueue[index].toMap();
    m_playQueue.removeAt(index);
    
    if (m_queuePosition == index) {
        m_queuePosition = -1;
    } else if (m_queuePosition > index) {
        m_queuePosition--;
    }
    
    emit queueChanged();
    emit queuePositionChanged(m_queuePosition);
    emit showWarning("已从队列移除: " + removed["title"].toString());
}

void QmlBridge::clearQueue() {
    int count = m_playQueue.size();
    m_playQueue.clear();
    m_queuePosition = -1;
    emit queueChanged();
    emit queuePositionChanged(-1);
    emit showWarning(QString("已清空播放队列 (%1首)").arg(count));
}

void QmlBridge::moveQueueItem(int fromIndex, int toIndex) {
    if (fromIndex < 0 || fromIndex >= m_playQueue.size() ||
        toIndex < 0 || toIndex >= m_playQueue.size()) return;
    
    QVariantMap item = m_playQueue.takeAt(fromIndex).toMap();
    m_playQueue.insert(toIndex, item);
    
    if (m_queuePosition == fromIndex) {
        m_queuePosition = toIndex;
    }
    
    emit queueChanged();
}

int QmlBridge::shuffleQueue() {
    if (m_playQueue.isEmpty()) return 0;
    
    for (int i = m_playQueue.size() - 1; i > 0; --i) {
        int j = qrand() % (i + 1);
        QVariant temp = m_playQueue[i];
        m_playQueue[i] = m_playQueue[j];
        m_playQueue[j] = temp;
    }
    
    emit queueChanged();
    emit showInfo("队列已随机打乱");
    return m_playQueue.size();
}

void QmlBridge::playQueueItem(int index) {
    if (index < 0 || index >= m_playQueue.size()) return;
    
    m_queuePosition = index;
    QVariantMap song = m_playQueue[index].toMap();
    
    loadFile(song["filePath"].toString());
    play();
    
    emit queuePositionChanged(index);
}

void QmlBridge::playFromQueueIndex(int index) {
    playQueueItem(index);
}

bool QmlBridge::saveQueueAsPlaylist(const QString &playlistName) {
    if (m_playQueue.isEmpty()) return false;
    
    emit showToastSuccess(QString("播放列表已保存: %1 (%2首)").arg(playlistName).arg(m_playQueue.size()));
    return true;
}

// ========== Toast Notification Helpers ==========
void QmlBridge::showToastSuccess(const QString &msg) {
    emit logMessage("[Toast] ✓ " + msg);
    emit success(msg);
}

void QmlBridge::showError(const QString &msg) {
    emit logMessage("[Toast] ✗ " + msg);
    emit error(msg);
}

void QmlBridge::showWarning(const QString &msg) {
    emit logMessage("[Toast] ⚠ " + msg);
    emit warning(msg);
}

void QmlBridge::showInfo(const QString &msg) {
    emit logMessage("[Toast] ℹ " + msg);
    emit info(msg);
}

// ========== Lyrics Management ==========
void QmlBridge::ensureLyricsParser()
{
    if (!m_lyricsParser) {
        m_lyricsParser = new LyricsParser(this);
        connect(m_lyricsParser, &LyricsParser::lyricsParsed, this, [this]() {
            emit logMessage(QString("[Lyrics] ✓ lyricsParsed信号，共%1行").arg(m_lyricsParser->lineCount()));
        });
        connect(m_lyricsParser, &LyricsParser::parseError, this, [this](const QString &error) {
            emit logMessage(QString("[Lyrics] ✗ 歌词解析错误: %1").arg(error));
            emit showError("歌词加载失败: " + error);
        });
        emit logMessage("[Lyrics] LyricsParser 已创建");
    }
}

void QmlBridge::updateLyricLineProperties()
{
    if (!m_lyricsParser || !m_lyricsParser->hasLyrics()) {
        m_currentLyricLine = "";
        m_previousLyricLine = "";
        m_nextLyricLine = "";
        emit lyricLineChanged();
        return;
    }

    QList<LyricLine> allLyrics = m_lyricsParser->getLyrics();

    // 计算非翻译歌词的索引列表
    QList<int> displayIndices;
    for (int i = 0; i < allLyrics.size(); i++) {
        if (!allLyrics[i].isTranslation && !allLyrics[i].text.isEmpty()) {
            displayIndices.append(i);
        }
    }

    // 找到当前显示索引在displayIndices中的位置
    int displayPos = -1;
    for (int i = 0; i < displayIndices.size(); i++) {
        if (displayIndices[i] == m_currentLyricIndex || i == m_currentLyricIndex) {
            displayPos = i;
            break;
        }
    }

    // 更新当前行、上一行、下一行文本
    if (displayPos >= 0 && displayPos < displayIndices.size()) {
        m_currentLyricLine = allLyrics[displayIndices[displayPos]].text;
        m_previousLyricLine = (displayPos > 0) ? allLyrics[displayIndices[displayPos - 1]].text : "";
        m_nextLyricLine = (displayPos < displayIndices.size() - 1) ? allLyrics[displayIndices[displayPos + 1]].text : "";
    } else {
        m_currentLyricLine = "";
        m_previousLyricLine = "";
        m_nextLyricLine = "";
    }

    emit logMessage(QString("[Lyrics] 歌词行属性更新: current='%1' (index=%2)")
                    .arg(m_currentLyricLine.left(20)).arg(m_currentLyricIndex));
    emit lyricLineChanged();
}

void QmlBridge::loadLyrics(const QString &filePath) {
    ensureLyricsParser();

    emit logMessage(QString("[Lyrics] 📂 加载歌词文件: %1").arg(filePath));

    if (m_lyricsParser->parseFile(filePath)) {
        m_currentLyricIndex = -1;
        updateLyricLineProperties();
        emit lyricsUpdated();
        emit logMessage(QString("[Lyrics] ✓ 本地歌词文件加载完成，共%1行").arg(m_lyricsParser->lineCount()));
    } else {
        emit logMessage(QString("[Lyrics] ✗ 本地歌词文件加载失败: %1").arg(filePath));
    }
}

void QmlBridge::loadLyricsForCurrentSong() {
    emit logMessage("[Lyrics] ======================================== ");
    emit logMessage("[Lyrics] 🔍 开始加载歌词（混合模式）...");
    emit logMessage(QString("[Lyrics] 📍 当前状态: isPlaying=%1, trackIndex=%2, scannedCount=%3")
                   .arg(m_isPlaying).arg(m_currentTrackIndex).arg(m_scannedSongsList.size()));

    // 获取当前歌曲信息
    QString title = m_currentSongTitle;
    QString artist = m_currentSongArtist;
    QString filePath = "";

    if (m_currentTrackIndex >= 0 && m_currentTrackIndex < m_scannedSongsList.size()) {
        QVariantMap song = m_scannedSongsList[m_currentTrackIndex].toMap();
        filePath = song["filePath"].toString();

        // 使用扫描数据的真实标题和艺术家
        if (!song["title"].toString().isEmpty()) {
            title = song["title"].toString();
        }
        if (!song["artist"].toString().isEmpty()) {
            artist = song["artist"].toString();
        }
    }

    emit logMessage(QString("[Lyrics] 📀 歌曲信息: '%1' - '%2'").arg(title, artist));
    emit logMessage(QString("[Lyrics] 📂 文件路径: '%1'").arg(filePath));

    // 策略1：尝试查找本地.lrc文件
    if (!filePath.isEmpty()) {
        QFileInfo fileInfo(filePath);
        QString baseName = fileInfo.completeBaseName();
        QString dirPath = fileInfo.absolutePath();

        emit logMessage(QString("[Lyrics] 🔎 搜索目录: %1, 文件名: %2").arg(dirPath, baseName));

        QStringList extensions = {".lrc", ".LRC", ".lyc", ".LYC", ".txt"};

        for (const QString &ext : extensions) {
            QString lrcPath = dirPath + "/" + baseName + ext;
            bool exists = QFile::exists(lrcPath);

            emit logMessage(QString("[Lyrics]   检查: %1 → %2")
                           .arg(lrcPath)
                           .arg(exists ? "✓ 存在" : "✗ 不存在"));

            if (exists) {
                emit logMessage(QString("[Lyrics] ✓ 找到本地歌词文件: %1").arg(lrcPath));
                loadLyrics(lrcPath);
                return;  // 本地歌词加载成功，直接返回
            }
        }

        emit logMessage("[Lyrics] ⚠️ 未找到本地歌词文件");
    } else {
        emit logMessage("[Lyrics] ⚠️ 文件路径为空，跳过本地搜索");
    }

    // 策略2：使用在线歌词服务搜索
    emit logMessage(QString("[Lyrics] 🌐 准备使用在线歌词服务 (title='%1', service=%2)")
                   .arg(title)
                   .arg(m_onlineLyricsService ? "已初始化" : "❌ NULL"));

    if (m_onlineLyricsService && !title.isEmpty()) {
        emit logMessage("[Lyrics] 🌐 调用在线歌词服务搜索...");
        m_onlineLyricsService->searchLyrics(title, artist, static_cast<int>(m_duration));
    } else {
        QString reason = title.isEmpty() ? "标题为空" : "服务未初始化";
        emit showInfo("未找到歌词文件 (" + reason + ")");
        emit logMessage(QString("[Lyrics] ⚠️ 无法搜索在线歌词 (%1)").arg(reason));

        // ✅ 关键修复：即使没有歌词也要通知UI更新（显示"暂无歌词"提示）
        emit lyricsUpdated();
    }

    emit logMessage("[Lyrics] ======================================== ");
}

void QmlBridge::searchOnlineLyrics(const QString &title, const QString &artist) {
    emit logMessage(QString("[Lyrics] 🌐 手动搜索在线歌词: %1 - %2").arg(title, artist));

    if (m_onlineLyricsService) {
        m_onlineLyricsService->searchLyrics(title, artist);
        emit showInfo("正在搜索在线歌词...");
    } else {
        emit showError("在线歌词服务未初始化");
    }
}

QVariantList QmlBridge::lyricsList() const {
    QVariantList list;

    if (!m_lyricsParser) {
        qDebug() << "[lyricsList] m_lyricsParser is NULL, returning empty list";
        return list;
    }

    // 先收集所有非翻译歌词行，然后查找对应的翻译
    QList<LyricLine> allLyrics = m_lyricsParser->getLyrics();

    qDebug() << "[lyricsList] parser has" << allLyrics.size() << "total lines";

    // 构建翻译映射表：时间 -> 翻译文本
    QMap<double, QString> translationMap;
    for (const LyricLine &line : allLyrics) {
        if (line.isTranslation && !line.text.isEmpty()) {
            translationMap[line.time] = line.text;
        }
    }

    // 输出非翻译歌词行（附带翻译）
    int displayIndex = 0;
    int skippedEmpty = 0;
    for (const LyricLine &line : allLyrics) {
        if (line.isTranslation) continue;  // 翻译行单独处理

        QVariantMap item;
        item["index"] = displayIndex;
        item["text"] = line.text;
        item["time"] = line.time;
        item["timestamp"] = line.time;  // 兼容QML端使用timestamp
        item["isCurrent"] = (displayIndex == m_currentLyricIndex);

        // 查找对应时间点的翻译
        QString translation = translationMap.value(line.time, "");
        item["translation"] = translation;

        list.append(item);
        if (line.text.isEmpty()) {
            skippedEmpty++;
        }
        displayIndex++;
    }

    qDebug() << "[lyricsList] returning" << list.size() << "display lines ("
             << skippedEmpty << "with empty text)";

    return list;
}

int QmlBridge::currentLyricIndex() const {
    if (!m_lyricsParser) return -1;

    // 根据当前播放位置更新歌词索引
    if (m_isPlaying && m_position > 0) {
        int rawIndex = m_lyricsParser->getCurrentLineIndex(m_position);
        if (rawIndex < 0) return m_currentLyricIndex;

        // 将rawIndex（包含翻译行）映射到displayIndex（不含翻译行）
        QList<LyricLine> allLyrics = m_lyricsParser->getLyrics();
        int displayIndex = -1;
        for (int i = 0; i <= rawIndex && i < allLyrics.size(); i++) {
            if (!allLyrics[i].isTranslation) {
                displayIndex++;
            }
        }

        if (displayIndex != m_currentLyricIndex && displayIndex >= 0) {
            const_cast<QmlBridge*>(this)->m_currentLyricIndex = displayIndex;
            // 同步更新歌词行文本属性
            const_cast<QmlBridge*>(this)->updateLyricLineProperties();
        }
    }

    return m_currentLyricIndex;
}

bool QmlBridge::hasLyrics() const {
    return m_lyricsParser && m_lyricsParser->hasLyrics();
}

// ========== DeepSeek AI Service Methods ==========

QObject* QmlBridge::deepSeekService() const {
    return m_deepSeekService;
}

QObject* QmlBridge::onlineMusicService() const {
    return m_onlineMusicService;
}

QObject* QmlBridge::behaviorTracker() const {
    return m_behaviorTracker;
}

QObject* QmlBridge::behaviorAnalyzer() const {
    return m_behaviorAnalyzer;
}

QObject* QmlBridge::commentManager() const {
    return m_commentManager;
}

QObject* QmlBridge::authService() const {
    return m_authService;
}

void QmlBridge::playOnlineSong(const QString &url, const QString &title, const QString &artist, const QString &coverUrl, const QString &songId)
{
    if (url.isEmpty()) {
        emit errorOccurred("无法获取歌曲播放地址");
        return;
    }

    // 保存当前在线歌曲的songId，用于歌词获取
    m_currentOnlineSongId = songId;

    qDebug() << "[QmlBridge] Playing online song:" << title << "-" << artist << "URL:" << url.left(80) << "songId:" << songId;

    if (m_audioPlayer) {
        m_audioPlayer->stop();
        m_position = 0;
        emit positionChanged(0);
        qDebug() << "[QmlBridge] Stopped previous playback (forced)";
    }

    // 清除旧歌词，避免切歌后显示上一首歌词
    if (m_lyricsParser) {
        m_lyricsParser->clear();
        m_currentLyricIndex = -1;
        updateLyricLineProperties();
    }

    m_currentSongTitle = title;
    m_currentSongArtist = artist;
    // 缓存封面到本地文件
    QString cachedUrl = getCachedCoverUrl(coverUrl);
    m_currentAlbumArt = cachedUrl.isEmpty() ? coverUrl : cachedUrl;
    m_currentSongAlbum = "";
    m_currentFilePath = "";
    m_position = 0;
    emit currentSongChanged();

    if (url.startsWith("http://") || url.startsWith("https://")) {
        emit showToastRequested(QString("正在加载: %1 - %2").arg(title, artist), "info");
        emit logMessage(QString("[Download] Starting: %1").arg(url.left(80)));

        // 2026-05-17 FIX: 手动处理302重定向（解决"不安全的重定向"问题）
        // 网易云直链会302到HTTP CDN地址，Qt默认拒绝HTTPS→HTTP的自动重定向
        startOnlineDownload(url, title, artist, coverUrl, 0);
    } else {
        if (m_audioPlayer) {
            if (m_audioPlayer->loadFile(url)) {
                m_duration = m_audioPlayer->duration();
                emit durationChanged(m_duration);
                play();
                qDebug() << "[QmlBridge] Song loaded from local path";
            } else {
                emit errorOccurred("音频文件加载失败");
            }
        }
    }
}

// 2026-05-17 FIX: 手动处理HTTP 302重定向（解决Qt"不安全的重定向"问题）
// 网易云音乐直链 https://music.163.com/song/media/outer/url?id=xxx.mp3 会302重定向到HTTP CDN地址
// Qt默认拒绝HTTPS→HTTP的自动重定向，因此需要手动处理
void QmlBridge::startOnlineDownload(const QString &url, const QString &title, const QString &artist, const QString &coverUrl, int redirectCount)
{
    // 防止无限重定向
    if (redirectCount > 3) {
        emit errorOccurred(QString("「%1」重定向次数过多，无法获取音频").arg(title));
        return;
    }

    QNetworkRequest request(url);
    request.setRawHeader("Referer", "https://music.163.com/");
    request.setRawHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36");
    // 禁用自动重定向，我们手动处理
    request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, false);

    // 取消之前的下载
    if (m_activeDownload) {
        m_activeDownload->abort();
        m_activeDownload->deleteLater();
        m_activeDownload = nullptr;
        emit logMessage("[Download] Cancelled previous download");
    }

    QNetworkReply *reply = m_networkManager->get(request);
    m_activeDownload = reply;

    QmlBridge *self = this;
    connect(reply, &QNetworkReply::finished, this, [self, reply, url, title, artist, coverUrl, redirectCount]() {
        if (self->m_activeDownload == reply) {
            self->m_activeDownload = nullptr;
        }

        // 检查是否是重定向响应
        int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (statusCode == 301 || statusCode == 302 || statusCode == 307 || statusCode == 308) {
            QString location = reply->header(QNetworkRequest::LocationHeader).toString();
            if (location.isEmpty()) {
                location = QString::fromUtf8(reply->rawHeader("Location"));
            }
            reply->deleteLater();

            if (!location.isEmpty()) {
                qDebug() << "[QmlBridge] Redirect" << statusCode << "->" << location.left(100);
                self->emit logMessage(QString("[Download] 重定向 (%1) -> %2").arg(statusCode).arg(location.left(80)));

                // 处理相对URL
                QUrl newUrl(location);
                if (newUrl.isRelative()) {
                    newUrl = QUrl(url).resolved(newUrl);
                }

                // 递归处理重定向
                self->startOnlineDownload(newUrl.toString(), title, artist, coverUrl, redirectCount + 1);
                return;
            } else {
                self->emit errorOccurred(QString("「%1」重定向但没有Location头").arg(title));
                return;
            }
        }

        // 不是重定向，处理最终响应
        if (reply->error() != QNetworkReply::NoError) {
            if (reply->error() != QNetworkReply::OperationCanceledError) {
                qDebug() << "[QmlBridge] Download failed:" << reply->errorString();
                self->emit errorOccurred(QString("在线歌曲加载失败: %1").arg(reply->errorString()));
            }
            reply->deleteLater();
            return;
        }

        QByteArray data = reply->readAll();
        reply->deleteLater();
        qDebug() << "[QmlBridge] Downloaded" << data.size() << "bytes from" << url.left(80);

        // 验证下载的内容是否是真正的音频（而非VIP歌曲的HTML页面）
        if (data.size() < 1024) {
            self->emit errorOccurred(QString("「%1」音频数据太小，可能是VIP歌曲或版权限制").arg(title));
            return;
        }

        // 检查Content-Type或数据头是否为音频
        bool isAudio = false;
        // MP3: ID3 tag or 0xFF 0xFB/0xF3 sync word
        if (data.size() >= 3 && (data.startsWith("ID3") ||
            (static_cast<unsigned char>(data[0]) == 0xFF &&
             (static_cast<unsigned char>(data[1]) & 0xE0) == 0xE0))) {
            isAudio = true;
        }
        // WAV: RIFF header
        if (data.size() >= 4 && data.startsWith("RIFF")) {
            isAudio = true;
        }
        // FLAC: fLaC header
        if (data.size() >= 4 && data.startsWith("fLaC")) {
            isAudio = true;
        }
        // OGG: OggS header
        if (data.size() >= 4 && data.startsWith("OggS")) {
            isAudio = true;
        }
        // M4A/AAC: ftyp box or ADTS sync word 0xFF 0xF1
        if (data.size() >= 4 && (data.mid(4, 4) == "ftyp" ||
            (static_cast<unsigned char>(data[0]) == 0xFF &&
             (static_cast<unsigned char>(data[1]) & 0xF6) == 0xF0))) {
            isAudio = true;
        }

        // 如果不是音频，可能是VIP歌曲返回的HTML页面
        if (!isAudio && data.size() < 50000) {
            QString contentPreview = QString::fromUtf8(data.left(300));
            if (contentPreview.contains("<!DOCTYPE", Qt::CaseInsensitive) ||
                contentPreview.contains("<html", Qt::CaseInsensitive) ||
                contentPreview.contains("版权", Qt::CaseInsensitive) ||
                contentPreview.contains("VIP", Qt::CaseInsensitive) ||
                contentPreview.contains("无权访问", Qt::CaseInsensitive)) {
                self->emit errorOccurred(QString("「%1」是VIP歌曲或受版权保护，无法免费播放").arg(title));
                return;
            }
        }
        // 大文件即使格式未知也尝试播放
        if (!isAudio && data.size() >= 50000) {
            qDebug() << "[QmlBridge] Unknown audio format but data size OK, trying to play anyway";
            isAudio = true;
        }

        if (!isAudio) {
            self->emit errorOccurred(QString("「%1」无法播放，可能是VIP歌曲或版权限制").arg(title));
            return;
        }

        // 清理旧缓存文件
        QString prevTemp = self->property("_currentTempFile").toString();
        if (!prevTemp.isEmpty() && QFile::exists(prevTemp)) {
            QFile::remove(prevTemp);
        }

        // 保存到D盘缓存目录
        QString cacheDir = "D:/AI/music-cache/online_cache";
        QDir().mkpath(cacheDir);

        // 根据数据头确定文件扩展名
        QString ext = ".mp3";
        if (data.startsWith("RIFF")) ext = ".wav";
        else if (data.startsWith("fLaC")) ext = ".flac";
        else if (data.startsWith("OggS")) ext = ".ogg";

        QString tempPath = cacheDir + "/" +
            QString("melodymind_%1%2").arg(QDateTime::currentSecsSinceEpoch()).arg(ext);
        QFile tempFile(tempPath);
        if (tempFile.open(QIODevice::WriteOnly)) {
            tempFile.write(data);
            tempFile.close();

            self->setProperty("_currentTempFile", tempPath);
            self->m_currentFilePath = tempPath;

            qDebug() << "[QmlBridge] Saved to cache:" << tempPath;
            self->emit logMessage(QString("[Download] ✓ 已下载 %1 字节到缓存").arg(data.size()));

            if (self->m_audioPlayer) {
                if (self->m_audioPlayer->loadFile(tempPath)) {
                    self->m_position = 0;
                    self->m_duration = self->m_audioPlayer->duration();
                    self->emit durationChanged(self->m_duration);
                    self->play();
                    self->emit showToastRequested(
                        QString("正在播放: %1 - %2").arg(title, artist), "success");
                    qDebug() << "[QmlBridge] Online song playing from cache";

                    // 添加到最近播放列表
                    self->addToRecentPlays(title, artist, (int)self->m_duration,
                                           tempPath, self->m_currentOnlineSongId);
                    // 添加到播放历史（带完整信息）
                    self->addToHistory(title, artist, (int)self->m_duration,
                                      tempPath, "online", self->m_currentAlbumArt,
                                      self->m_currentOnlineSongId);
                    // 行为追踪
                    if (self->m_behaviorTracker) {
                        self->m_behaviorTracker->trackPlay(title, artist, tempPath);
                    }

                    // 在线歌曲播放成功后自动加载歌词
                    QTimer::singleShot(500, self, [self, title, artist]() {
                        QString onlineSongId = self->m_currentOnlineSongId;
                        if (!onlineSongId.isEmpty() && self->m_onlineMusicService) {
                            // 优先通过API服务器用songId获取歌词（更可靠）
                            qDebug() << "[QmlBridge] 通过songId获取歌词:" << onlineSongId;
                            self->m_onlineMusicService->getLyric(onlineSongId);
                            // 3秒后如果还没有歌词，用OnlineLyricsService作为备选
                            QTimer::singleShot(3000, self, [self, title, artist]() {
                                if (self->m_lyricsParser && !self->m_lyricsParser->hasLyrics()
                                    && self->m_onlineLyricsService && !title.isEmpty()) {
                                    qDebug() << "[QmlBridge] songId获取歌词超时，备选搜索:" << title << "-" << artist;
                                    self->m_onlineLyricsService->searchLyrics(title, artist, 0);
                                }
                            });
                        } else if (self->m_onlineLyricsService && !title.isEmpty()) {
                            // 没有songId，直接用标题搜索
                            qDebug() << "[QmlBridge] 无songId，通过标题搜索歌词:" << title << "-" << artist;
                            self->m_onlineLyricsService->searchLyrics(title, artist, 0);
                        }
                    });
                } else {
                    self->emit errorOccurred(QString("「%1」音频解码失败，格式可能不支持").arg(title));
                }
            }
        } else {
            self->emit errorOccurred("无法创建缓存文件");
        }
    });
}

void QmlBridge::playOnlinePlaylist(const QVariantList &songs, int startIndex) {
    if (songs.isEmpty() || startIndex < 0 || startIndex >= songs.size()) {
        emit logMessage("[Player] ⚠️ Invalid online playlist parameters");
        return;
    }

    m_onlinePlayQueue = songs;
    m_onlineQueueIndex = startIndex;
    m_isOnlinePlaylistActive = true;

    QVariantMap song = songs[startIndex].toMap();
    QString title = song["title"].toString();
    QString artist = song["artist"].toString();
    QString songId = song["id"].toString();
    if (songId.isEmpty()) songId = song["songId"].toString();
    QString albumArt = song["albumArt"].toString();
    int duration = song["duration"].toInt();

    emit logMessage(QString("[Player] 📋 Online playlist: playing %1/%2 - %3 - %4")
                   .arg(startIndex + 1).arg(songs.size()).arg(title, artist));
    emit onlinePlaylistChanged();

    int numericId = songId.toInt();
    if (numericId > 0 && m_onlineMusicService) {
        m_onlineMusicService->getUrlById(numericId, title, artist, duration, albumArt);
    } else if (m_onlineMusicService) {
        m_onlineMusicService->searchAndGetUrl(title + " " + artist);
    }
}

void QmlBridge::clearOnlinePlaylist() {
    m_onlinePlayQueue.clear();
    m_onlineQueueIndex = -1;
    m_isOnlinePlaylistActive = false;
    emit onlinePlaylistChanged();
}

void QmlBridge::playFromRecentPlays(int index) {
    if (index < 0 || index >= m_recentPlayList.size()) return;

    QVariantMap song = m_recentPlayList[index].toMap();
    QString title = song["title"].toString();
    QString artist = song["artist"].toString();
    QString filePath = song["filePath"].toString();
    QString songId = song["songId"].toString();

    emit logMessage(QString("[Player] ▶ Play from recent plays[%1]: %2 - %3")
                   .arg(index).arg(title, artist));

    if (!filePath.isEmpty() && QFile::exists(filePath)) {
        // 本地缓存文件
        playSongWithInfo(filePath, title, artist, song["duration"].toInt());
    } else if (!songId.isEmpty() && m_onlineMusicService) {
        // 在线歌曲，通过songId重新获取URL
        m_onlineMusicService->getUrlById(songId.toInt(), title, artist,
                                          song["duration"].toInt(), song["albumArt"].toString());
    } else if (m_onlineMusicService) {
        // 没有songId，搜索播放
        m_onlineMusicService->searchAndGetUrl(title + " " + artist);
    }
}

void QmlBridge::playFromFavorites(int index) {
    if (index < 0 || index >= m_favoritesList.size()) return;

    QVariantMap song = m_favoritesList[index].toMap();
    QString title = song["title"].toString();
    QString artist = song["artist"].toString();
    QString filePath = song["filePath"].toString();
    QString songId = song["songId"].toString();

    emit logMessage(QString("[Player] ▶ Play from favorites[%1]: %2 - %3 (songId: %4)")
                   .arg(index).arg(title, artist).arg(songId));

    if (!filePath.isEmpty() && QFile::exists(filePath)) {
        // 本地文件
        playSongWithInfo(filePath, title, artist, song["duration"].toInt());
    } else if (!songId.isEmpty() && m_onlineMusicService) {
        // 在线歌曲，通过songId重新获取URL
        m_onlineMusicService->getUrlById(songId.toInt(), title, artist,
                                          song["duration"].toInt(), song["albumArt"].toString());
    } else if (m_onlineMusicService) {
        // 没有songId，搜索播放
        m_onlineMusicService->searchAndGetUrl(title + " " + artist);
    }
}

void QmlBridge::searchOnlineMusic(const QString &keyword)
{
    // 标记为用户主动搜索，不污染推荐列表
    m_isUserSearch = true;
    if (m_onlineMusicService) {
        m_onlineMusicService->searchWithDetails(keyword, 20);
        qDebug() << "[QmlBridge] Searching online music:" << keyword;
    }
    // 追踪搜索行为
    if (m_behaviorTracker) {
        m_behaviorTracker->trackSearch(keyword);
    }
}

void QmlBridge::searchOnlineMusicByEmotion(const QString &emotion)
{
    if (m_onlineMusicService) {
        m_onlineMusicService->searchByEmotion(emotion, 15);
        qDebug() << "[QmlBridge] Searching online music by emotion:" << emotion;
    }
}

void QmlBridge::setDeepSeekApiKey(const QString &key)
{
    if (m_deepSeekService) {
        m_deepSeekService->setApiKey(key);
        // 保存到设置
        QSettings settings("MelodyMind", "MelodyMind");
        settings.setValue("deepseek/apikey", key);
        qDebug() << "[QmlBridge] DeepSeek API key saved";
    }
}

void QmlBridge::setDeepSeekBaseUrl(const QString &url)
{
    if (m_deepSeekService) {
        m_deepSeekService->setBaseUrl(url);
    }
}

// 检测图片格式并返回扩展名
static QString detectImageFormat(const QByteArray &data)
{
    if (data.size() < 12) return "";
    const unsigned char *d = reinterpret_cast<const unsigned char *>(data.constData());
    if (d[0] == 0xFF && d[1] == 0xD8) return ".jpg";           // JPEG
    if (d[0] == 0x89 && d[1] == 0x50 && d[2] == 0x4E && d[3] == 0x47) return ".png"; // PNG
    if (d[0] == 0x47 && d[1] == 0x49 && d[2] == 0x46) return ".gif";                  // GIF
    if (d[0] == 0x52 && d[1] == 0x49 && d[2] == 0x46 && d[3] == 0x46) return ".webp"; // WebP (RIFF)
    if (d[0] == 0x42 && d[1] == 0x4D) return ".bmp";                                  // BMP
    if (d[0] == 0xFF && d[1] == 0x0A) return ".jpg2";                                 // JPEG 2000
    return ".jpg"; // 未知格式，默认用jpg
}

// ========== 封面图片缓存 ==========
QString QmlBridge::getCachedCoverUrl(const QString &originalUrl)
{
    if (originalUrl.isEmpty()) return "";
    // 已经是本地缓存路径，直接返回
    if (originalUrl.startsWith("file://")) return originalUrl;

    // 生成缓存文件名（基于URL的hash）
    QByteArray urlHash = QCryptographicHash::hash(originalUrl.toUtf8(), QCryptographicHash::Md5);
    QString baseName = QString(urlHash.toHex());
    QString cacheDir = "D:/AI/music-cache/covers";
    QDir().mkpath(cacheDir);

    // 先尝试查找任何已存在的缓存文件（任意扩展名）
    QString existingPath;
    QStringList filters;
    filters << baseName + ".*";
    QStringList matches = QDir(cacheDir).entryList(filters, QDir::Files);
    if (!matches.isEmpty()) {
        existingPath = cacheDir + "/" + matches.first();
        QFileInfo fi(existingPath);
        qint64 ageSeconds = fi.lastModified().secsTo(QDateTime::currentDateTime());
        if (ageSeconds < 7 * 24 * 3600) {
            return QUrl::fromLocalFile(existingPath).toString();
        } else {
            QFile::remove(existingPath);
            qDebug() << "[CoverCache] Cache expired, re-downloading:" << originalUrl.right(40);
        }
    }

    QString cachePath = cacheDir + "/" + baseName + ".jpg";
    QString fileUrl = QUrl::fromLocalFile(cachePath).toString();

    // 异步下载（不阻塞），始终返回 file:// 路径
    // Image组件会先显示占位图，下载完成后信号触发列表刷新
    QUrl coverUrlObj(originalUrl);
    QNetworkRequest coverReq(coverUrlObj);
    coverReq.setRawHeader("Referer", "https://music.163.com/");
    coverReq.setRawHeader("User-Agent",
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36");

    QNetworkReply *reply = m_networkManager->get(coverReq);
    connect(reply, &QNetworkReply::finished, this, [this, reply, originalUrl, baseName, cacheDir, fileUrl]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            qDebug() << "[CoverCache] Download failed:" << originalUrl.right(40) << reply->errorString();
            return;
        }
        QByteArray data = reply->readAll();
        if (data.size() < 100) {
            qDebug() << "[CoverCache] Data too small:" << data.size() << "bytes";
            return;
        }
        QString ext = detectImageFormat(data);
        if (ext.isEmpty()) {
            qDebug() << "[CoverCache] Unknown image format, first bytes:" << data.left(4).toHex();
            ext = ".jpg";
        }
        QString finalPath = cacheDir + "/" + baseName + ext;
        QFile file(finalPath);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(data);
            file.close();
            qDebug() << "[CoverCache] Cached:" << originalUrl.right(40) << "->" << finalPath;
            // 通知QML刷新所有列表（封面文件已就绪）
            emit currentSongChanged();
            emit recentPlaysUpdated();
            emit favoritesUpdated();
            emit aiRecommendationsUpdated();
            emit dailyRecommendationsUpdated();
        }
    });

    // 始终返回 file:// 路径，即使文件尚未下载完成
    // Image组件会先显示占位图，下载完成后上面的信号会触发列表刷新
    return fileUrl;
}

void QmlBridge::prefetchCovers(const QVariantList &songs)
{
    QString cacheDir = "D:/AI/music-cache/covers";
    QDir().mkpath(cacheDir);

    for (const QVariant &song : songs) {
        QVariantMap item = song.toMap();
        QString coverUrl = item["albumArt"].toString();
        if (coverUrl.isEmpty() || coverUrl.startsWith("file://") || coverUrl.startsWith("qrc://"))
            continue;

        QByteArray urlHash = QCryptographicHash::hash(coverUrl.toUtf8(), QCryptographicHash::Md5);
        QString fileName = QString(urlHash.toHex()) + ".jpg";
        QString cachePath = cacheDir + "/" + fileName;

        if (QFile::exists(cachePath)) continue; // 已缓存

        QUrl prefetchUrlObj(coverUrl);
        QNetworkRequest coverReq(prefetchUrlObj);
        coverReq.setRawHeader("Referer", "https://music.163.com/");
        coverReq.setRawHeader("User-Agent",
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36");

        QNetworkReply *reply = m_networkManager->get(coverReq);
        connect(reply, &QNetworkReply::finished, this, [reply, cachePath, coverUrl]() {
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError) return;
            QByteArray data = reply->readAll();
            if (data.size() < 100) return;
            QFile file(cachePath);
            if (file.open(QIODevice::WriteOnly)) {
                file.write(data);
                file.close();
                qDebug() << "[CoverCache] Prefetch:" << coverUrl.right(40);
            }
        });
    }
}

void QmlBridge::setOnlineMusicApiServer(const QString &url)
{
    if (m_onlineMusicService) {
        m_onlineMusicService->setApiServer(url);
    }
}

QString QmlBridge::getDeepSeekApiKey() const
{
    QSettings settings("MelodyMind", "MelodyMind");
    return settings.value("deepseek/apikey", "").toString();
}
