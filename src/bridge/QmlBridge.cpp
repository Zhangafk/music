#include "QmlBridge.h"
#include <QDebug>
#include <QTimer>
#include <QDateTime>

QmlBridge::QmlBridge(QObject *parent)
    : QObject(parent) {
    
    // Initialize AudioPlayer
    m_audioPlayer = new AudioPlayer(this);
    
    // Connect player signals
    connect(m_audioPlayer, &AudioPlayer::stateChanged, this, &QmlBridge::playerStateChanged);
    connect(m_audioPlayer, &AudioPlayer::positionChanged, [this](float pos) {
        emit positionChanged(pos);
    });
    connect(m_audioPlayer, &AudioPlayer::durationChanged, [this](float dur) {
        emit durationChanged(dur);
    });
    connect(m_audioPlayer, &AudioPlayer::volumeChanged, this, &QmlBridge::volumeChanged);
    connect(m_audioPlayer, &AudioPlayer::errorOccurred, [this](const QString &err) {
        emit errorOccurred(err);
        emit logMessage("[Player Error] " + err);
    });

    // Recommender has been removed (HybridRecommender dead code deleted)

    // Initialize Database
    m_dbManager = new DatabaseManager(this);
    
    // Initialize test data
    initializeTestData();
    
    emit logMessage("[QmlBridge] Initialized successfully");
}

QmlBridge::~QmlBridge() {}

// ========== Player State Getters ==========
bool QmlBridge::isPlaying() const {
    return m_audioPlayer && m_audioPlayer->isPlaying();
}

bool QmlBridge::isPaused() const {
    return m_audioPlayer && m_audioPlayer->isPaused();
}

qreal QmlBridge::position() const {
    return m_audioPlayer ? m_audioPlayer->position() : 0;
}

qreal QmlBridge::duration() const {
    return m_audioPlayer ? m_audioPlayer->duration() : 0;
}

int QmlBridge::volume() const {
    return m_audioPlayer ? m_audioPlayer->volume() : 70;
}

void QmlBridge::setVolume(int vol) {
    if (m_audioPlayer) {
        m_audioPlayer->setVolume(vol);
        emit volumeChanged(vol);
    }
}

QString QmlBridge::currentSongTitle() const {
    QString source = m_audioPlayer ? m_audioPlayer->currentSource() : "";
    if (source.isEmpty()) return "Not Playing";
    return source.split("/").last().split(".").first();
}

QString QmlBridge::currentSongArtist() const {
    return "Unknown Artist";
}

// ========== Data Model Getters ==========
QVariantList QmlBridge::recommendationList() const {
    return m_recommendationList;
}

QVariantList QmlBridge::recentPlayList() const {
    return m_recentPlayList;
}

// ========== Playback Controls ==========
void QmlBridge::play() {
    if (m_audioPlayer) {
        m_audioPlayer->play();
        emit logMessage("[Player] Play");
        emit playerStateChanged();
    }
}

void QmlBridge::pause() {
    if (m_audioPlayer) {
        m_audioPlayer->pause();
        emit logMessage("[Player] Pause");
        emit playerStateChanged();
    }
}

void QmlBridge::stop() {
    if (m_audioPlayer) {
        m_audioPlayer->stop();
        emit logMessage("[Player] Stop");
        emit playerStateChanged();
    }
}

void QmlBridge::togglePlayPause() {
    if (m_audioPlayer) {
        if (m_audioPlayer->isPlaying()) {
            pause();
        } else {
            play();
        }
    }
}

void QmlBridge::nextTrack() {
    emit logMessage("[Player] Next track (demo)");
    // Demo: just log for now
}

void QmlBridge::previousTrack() {
    emit logMessage("[Player] Previous track (demo)");
    // Demo: just log for now
}

void QmlBridge::seek(qreal position) {
    if (m_audioPlayer) {
        m_audioPlayer->setPosition(static_cast<qint64>(position));
        emit logMessage(QString("[Player] Seek to %1s").arg(position));
    }
}

// ========== File Loading ==========
void QmlBridge::loadFile(const QString &filePath) {
    if (m_audioPlayer) {
        bool success = m_audioPlayer->loadFile(filePath);
        if (success) {
            emit currentSongChanged();
            emit logMessage(QString("[Player] Loaded: %1").arg(filePath));
        } else {
            emit errorOccurred("Failed to load file: " + filePath);
        }
    }
}

void QmlBridge::loadTestAudio() {
    // Simulate loading a test song
    emit logMessage("[Player] Loading test audio (simulated)");
    emit currentSongChanged();
    emit durationChanged(240.0);  // 4 minutes demo
    emit playerStateChanged();
}

// ========== Recommendations ==========
void QmlBridge::refreshRecommendations() {
    emit logMessage("[Recommender] Refreshing recommendations...");
    
    // Generate demo recommendations
    initializeTestData();
    
    emit recommendationsUpdated();
    emit logMessage("[Recommender] Recommendations updated");
}

void QmlBridge::getRecommendationsForUser(const QString &userId) {
    emit logMessage(QString("[Recommender] Getting recommendations for user: %1").arg(userId));
    refreshRecommendations();
}

// ========== Recent Plays ==========
void QmlBridge::addToRecentPlays(const QString &title, const QString &artist, int duration) {
    QVariantMap item;
    item["title"] = title;
    item["artist"] = artist;
    item["duration"] = duration;
    item["playCount"] = 1;
    item["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    
    m_recentPlayList.prepend(item);
    if (m_recentPlayList.size() > 20) {
        m_recentPlayList.removeLast();
    }
    
    emit recentPlaysUpdated();
    emit logMessage(QString("[History] Added to recent plays: %1 - %2").arg(title, artist));
}

void QmlBridge::clearRecentPlays() {
    m_recentPlayList.clear();
    emit recentPlaysUpdated();
    emit logMessage("[History] Recent plays cleared");
}

// ========== Private Helpers ==========
void QmlBridge::initializeTestData() {
    // Sample recommendation data
    m_recommendationList.clear();
    
    QStringList songs = {
        "Midnight City", "Ordinary Life", "Blinding Lights",
        "Starboy", "Shape of You", "Dance Monkey",
        "Someone You Loved", "Believer", "Thunder"
    };
    
    QStringList artists = {
        "M83", "John Legend", "The Weeknd",
        "The Weeknd", "Ed Sheeran", "Tones and I",
        "Lewis Capaldi", "Imagine Dragons", "Imagine Dragons"
    };
    
    QStringList reasons = {
        "Based on your taste", "Popular in your area",
        "Similar to recent plays", "Trending now",
        "Fan favorite", "New discovery"
    };
    
    for (int i = 0; i < songs.size(); ++i) {
        QVariantMap item;
        item["songId"] = QString("song_%1").arg(i + 1);
        item["title"] = songs[i];
        item["artist"] = artists[i];
        item["albumArt"] = "qrc:/images/default-album.png";
        item["score"] = 0.95 - (i * 0.05);
        item["reason"] = reasons[i % reasons.size()];
        
        m_recommendationList.append(item);
    }
    
    // Sample recent play data
    m_recentPlayList.clear();
    
    for (int i = 0; i < 6; ++i) {
        QVariantMap item;
        item["title"] = songs[i];
        item["artist"] = artists[i];
        item["duration"] = 180 + (i * 30);  // 3-5.5 minutes
        item["playCount"] = 10 + (i * 5);
        
        m_recentPlayList.append(item);
    }
}
