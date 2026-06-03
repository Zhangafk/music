#include "QmlBridge_simple.h"
#include <QDebug>

QmlBridge::QmlBridge(QObject *parent)
    : QObject(parent) {
    
    // Create position update timer
    m_positionTimer = new QTimer(this);
    connect(m_positionTimer, &QTimer::timeout, [this]() {
        if (m_isPlaying && !m_isPaused) {
            m_position += 1.0;  // Update every second
            if (m_position >= m_duration) {
                m_position = 0;
                m_isPlaying = false;
                emit playerStateChanged();
            }
            emit positionChanged(m_position);
        }
    });
    
    // Initialize test data
    initializeTestData();
    
    emit logMessage("[QmlBridge] Initialized successfully (simplified version)");
}

QmlBridge::~QmlBridge() {}

// ========== Player State Getters ==========
bool QmlBridge::isPlaying() const { return m_isPlaying; }
bool QmlBridge::isPaused() const { return m_isPaused; }
qreal QmlBridge::position() const { return m_position; }
qreal QmlBridge::duration() const { return m_duration; }
int QmlBridge::volume() const { return m_volume; }

void QmlBridge::setVolume(int vol) {
    m_volume = qBound(0, vol, 100);
    emit volumeChanged(m_volume);
}

QString QmlBridge::currentSongTitle() const { return m_currentSongTitle; }
QString QmlBridge::currentSongArtist() const { return m_currentSongArtist; }

// ========== Data Model Getters ==========
QVariantList QmlBridge::recommendationList() const { return m_recommendationList; }
QVariantList QmlBridge::recentPlayList() const { return m_recentPlayList; }

// ========== Playback Controls ==========
void QmlBridge::play() {
    if (!m_isPlaying) {
        m_isPlaying = true;
        m_isPaused = false;
        m_positionTimer->start(1000);  // Update every second
        emit logMessage(QString("[Player] \u25B6 Play: %1 - %2").arg(m_currentSongTitle, m_currentSongArtist));
        emit playerStateChanged();
    }
}

void QmlBridge::pause() {
    if (m_isPlaying) {
        m_isPaused = true;
        emit logMessage("[Player] \u23F8 Pause");
        emit playerStateChanged();
    }
}

void QmlBridge::stop() {
    m_isPlaying = false;
    m_isPaused = false;
    m_position = 0;
    m_positionTimer->stop();
    emit logMessage("[Player] \u23F9 Stop");
    emit playerStateChanged();
    emit positionChanged(0);
}

void QmlBridge::togglePlayPause() {
    if (m_isPlaying && !m_isPaused) {
        pause();
    } else {
        play();
    }
}

void QmlBridge::nextTrack() {
    // Simulate next track in playlist
    static int trackIndex = 0;
    QStringList songs = {"Blinding Lights", "Shape of You", "Dance Monkey", 
                         "Someone You Loved", "Believer", "Thunder"};
    QStringList artists = {"The Weeknd", "Ed Sheeran", "Tones and I",
                          "Lewis Capaldi", "Imagine Dragons", "Imagine Dragons"};
    
    trackIndex = (trackIndex + 1) % songs.size();
    
    m_currentSongTitle = songs[trackIndex];
    m_currentSongArtist = artists[trackIndex];
    m_position = 0;
    m_duration = 200 + (trackIndex * 20);  // Different durations
    
    emit logMessage(QString("[Player] \u23ED Next track: %1 - %2").arg(m_currentSongTitle, m_currentSongArtist));
    emit currentSongChanged();
    emit durationChanged(m_duration);
    emit positionChanged(0);
    
    // Auto-play next track
    if (!m_isPlaying) {
        play();
    }
}

void QmlBridge::previousTrack() {
    // Simulate previous track
    static int trackIndex = 0;
    QStringList songs = {"Blinding Lights", "Shape of You", "Dance Monkey", 
                         "Someone You Loved", "Believer", "Thunder"};
    QStringList artists = {"The Weeknd", "Ed Sheeran", "Tones and I",
                          "Lewis Capaldi", "Imagine Dragons", "Imagine Dragons"};
    
    trackIndex = (trackIndex - 1 + songs.size()) % songs.size();
    
    m_currentSongTitle = songs[trackIndex];
    m_currentSongArtist = artists[trackIndex];
    m_position = 0;
    m_duration = 200 + (trackIndex * 20);
    
    emit logMessage(QString("[Player] \u23EE Previous track: %1 - %2").arg(m_currentSongTitle, m_currentSongArtist));
    emit currentSongChanged();
    emit durationChanged(m_duration);
    emit positionChanged(0);
    
    // Auto-play previous track
    if (!m_isPlaying) {
        play();
    }
}

void QmlBridge::seek(qreal position) {
    m_position = qBound(0.0, position, m_duration);
    emit logMessage(QString("[Player] Seek to %1s").arg(position));
    emit positionChanged(m_position);
}

// ========== File Loading ==========
void QmlBridge::loadFile(const QString &filePath) {
    // Simulate loading
    m_currentSongTitle = filePath.split("/").last().split(".").first();
    m_currentSongArtist = "Unknown Artist";
    m_duration = 240.0;  // Default 4 minutes
    m_position = 0;
    
    emit currentSongChanged();
    emit durationChanged(m_duration);
    emit logMessage(QString("[Player] Loaded: %1").arg(filePath));
}

void QmlBridge::loadTestAudio() {
    // Simulate loading a test song
    m_currentSongTitle = "Test Song";
    m_currentSongArtist = "Test Artist";
    m_duration = 240.0;  // 4 minutes demo
    m_position = 0;
    
    emit logMessage("[Player] Loading test audio (simulated)");
    emit currentSongChanged();
    emit durationChanged(m_duration);
    emit playerStateChanged();
}

// ========== Recommendations ==========
void QmlBridge::refreshRecommendations() {
    emit logMessage("[Recommender] Refreshing recommendations...");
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
        item["albumArt"] = "qrc:/qml/images/default-album.png";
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
