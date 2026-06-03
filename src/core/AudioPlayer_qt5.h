#ifndef AUDIOPLAYER_QT5_H
#define AUDIOPLAYER_QT5_H

#include <QObject>
#include <QMediaPlayer>
#include <QMediaPlaylist>
#include <QUrl>
#include <QMediaContent>

// 全局枚举（兼容旧版 AudioPlayer.h 接口）
enum class PlaybackState {
    StoppedState,
    PlayingState,
    PausedState
};

class AudioPlayer : public QObject {
    Q_OBJECT

    Q_PROPERTY(qreal position READ position NOTIFY positionChanged)
    Q_PROPERTY(qreal duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString currentSource READ currentSource NOTIFY sourceChanged)

public:
    typedef PlaybackState State;  // 新代码兼容

    explicit AudioPlayer(QObject *parent = nullptr);
    ~AudioPlayer();

    bool initialize();
    void cleanup();

    bool loadFile(const QString &filePath);
    void loadFiles(const QStringList &filePaths);

    void play();
    void pause();
    void stop();

    qint64 position() const;
    qint64 currentPosition() const;
    qint64 duration() const;
    int volume() const;
    void setVolume(int vol);
    State state() const;

    bool isPlaying() const;
    bool isPaused() const;

    QString currentSource() const;

    void setPosition(qint64 pos);

    bool isMuted() const;
    void setMuted(bool muted);

    qreal playbackRate() const;
    void setPlaybackRate(qreal rate);

signals:
    void positionChanged(float position);
    void durationChanged(float duration);
    void volumeChanged(int volume);
    void stateChanged(PlaybackState state);
    void sourceChanged(const QString &source);
    void errorOccurred(const QString &errorString);
    void mediaStatusChanged(QMediaPlayer::MediaStatus status);

private:
    QMediaPlayer *m_player;
    QMediaPlaylist *m_playlist;
    int m_volume;
    bool m_muted;
};

#endif // AUDIOPLAYER_QT5_H
