#ifndef QMLBRIDGE_H
#define QMLBRIDGE_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QTimer>
#include <QDateTime>

class QmlBridge : public QObject {
    Q_OBJECT
    
    // Player properties
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY playerStateChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY playerStateChanged)
    Q_PROPERTY(qreal position READ position NOTIFY positionChanged)
    Q_PROPERTY(qreal duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(QString currentSongTitle READ currentSongTitle NOTIFY currentSongChanged)
    Q_PROPERTY(QString currentSongArtist READ currentSongArtist NOTIFY currentSongChanged)
    
    // Recommendation properties
    Q_PROPERTY(QVariantList recommendationList READ recommendationList NOTIFY recommendationsUpdated)
    Q_PROPERTY(QVariantList recentPlayList READ recentPlayList NOTIFY recentPlaysUpdated)

public:
    explicit QmlBridge(QObject *parent = nullptr);
    ~QmlBridge();

    // Player state getters
    bool isPlaying() const;
    bool isPaused() const;
    qreal position() const;
    qreal duration() const;
    int volume() const;
    void setVolume(int vol);
    QString currentSongTitle() const;
    QString currentSongArtist() const;
    
    // Data model getters
    QVariantList recommendationList() const;
    QVariantList recentPlayList() const;

public slots:
    // Playback controls
    void play();
    void pause();
    void stop();
    void togglePlayPause();
    void nextTrack();
    void previousTrack();
    void seek(qreal position);
    
    // File loading
    void loadFile(const QString &filePath);
    void loadTestAudio();  // For testing without real files
    
    // Recommendations
    void refreshRecommendations();
    void getRecommendationsForUser(const QString &userId);
    
    // Recent plays
    void addToRecentPlays(const QString &title, const QString &artist, int duration);
    void clearRecentPlays();

signals:
    void playerStateChanged();
    void positionChanged(qreal position);
    void durationChanged(qreal duration);
    void volumeChanged(int volume);
    void currentSongChanged();
    void recommendationsUpdated();
    void recentPlaysUpdated();
    void errorOccurred(const QString &errorMessage);
    void logMessage(const QString &message);

private:
    bool m_isPlaying = false;
    bool m_isPaused = false;
    qreal m_position = 0;
    qreal m_duration = 240;  // Default 4 minutes demo
    int m_volume = 70;
    QString m_currentSongTitle = "Not Playing";
    QString m_currentSongArtist = "Unknown Artist";
    
    QVariantList m_recommendationList;
    QVariantList m_recentPlayList;
    
    QTimer *m_positionTimer = nullptr;
    
    void initializeTestData();
};

#endif // QMLBRIDGE_H
