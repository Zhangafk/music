#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

#include <QObject>
#include <QString>
#include <QTimer>

enum class PlaybackState {
    Stopped,
    Playing,
    Paused
};

class AudioPlayer : public QObject
{
    Q_OBJECT

public:
    explicit AudioPlayer(QObject *parent = nullptr);
    ~AudioPlayer();

    bool initialize();
    void cleanup();

    bool loadFile(const QString &filePath);
    void play();
    void pause();
    void stop();
    void seek(float positionInSeconds);

    PlaybackState state() const;
    float currentPosition() const;
    float duration() const;
    float volume() const;
    void setVolume(float volume);

    bool isPlaying() const;
    bool isPaused() const;
    bool isStopped() const;

signals:
    void stateChanged(PlaybackState newState);
    void positionChanged(float position);
    void durationChanged(float duration);
    void volumeChanged(float volume);
    void errorOccurred(const QString &message);
    void playbackFinished();

private slots:
    void updatePosition();

private:
    void setState(PlaybackState newState);
    void emitError(const QString &message);

    void *m_engine = nullptr;
    void *m_currentSound = nullptr;
    PlaybackState m_state = PlaybackState::Stopped;
    QTimer *m_positionTimer = nullptr;
    float m_volume = 0.8f;
    float m_duration = 0.0f;
    bool m_initialized = false;
};

#endif // AUDIOPLAYER_H
