#include "AudioPlayer_qt5.h"
#include <QDebug>

AudioPlayer::AudioPlayer(QObject *parent)
    : QObject(parent)
    , m_player(new QMediaPlayer(this))
    , m_playlist(new QMediaPlaylist(this))
    , m_volume(70)
    , m_muted(false)
{
    m_player->setPlaylist(m_playlist);

    connect(m_player, &QMediaPlayer::positionChanged,
            this, [this](qint64 pos) {
        emit positionChanged(static_cast<float>(pos));
    });
    connect(m_player, &QMediaPlayer::durationChanged,
            this, [this](qint64 dur) {
        emit durationChanged(static_cast<float>(dur));
    });

    connect(m_player, QOverload<QMediaPlayer::State>::of(&QMediaPlayer::stateChanged),
            this, [this](QMediaPlayer::State state) {
        State newState;
        switch (state) {
        case QMediaPlayer::PlayingState:
            newState = PlaybackState::PlayingState;
            break;
        case QMediaPlayer::PausedState:
            newState = PlaybackState::PausedState;
            break;
        default:
            newState = PlaybackState::StoppedState;
            break;
        }
        emit stateChanged(newState);
    });

    connect(m_player, QOverload<QMediaPlayer::Error>::of(&QMediaPlayer::error),
            this, [this](QMediaPlayer::Error) {
        emit errorOccurred(m_player->errorString());
    });

    connect(m_player, &QMediaPlayer::mediaStatusChanged,
            this, &AudioPlayer::mediaStatusChanged);

    connect(m_playlist, &QMediaPlaylist::currentIndexChanged,
            this, [this](int index) {
        if (index >= 0 && index < m_playlist->mediaCount()) {
            emit sourceChanged(m_playlist->media(index).canonicalUrl().toLocalFile());
        }
    });

    setVolume(m_volume);
}

AudioPlayer::~AudioPlayer()
{
    cleanup();
}

bool AudioPlayer::initialize()
{
    if (!m_player) {
        m_player = new QMediaPlayer(this);
        m_playlist = new QMediaPlaylist(this);
        m_player->setPlaylist(m_playlist);

        connect(m_player, &QMediaPlayer::positionChanged,
                this, [this](qint64 pos) {
            emit positionChanged(static_cast<float>(pos));
        });
        connect(m_player, &QMediaPlayer::durationChanged,
                this, [this](qint64 dur) {
            emit durationChanged(static_cast<float>(dur));
        });

        connect(m_player, QOverload<QMediaPlayer::State>::of(&QMediaPlayer::stateChanged),
                this, [this](QMediaPlayer::State state) {
            State newState;
            switch (state) {
            case QMediaPlayer::PlayingState:
                newState = PlaybackState::PlayingState;
                break;
            case QMediaPlayer::PausedState:
                newState = PlaybackState::PausedState;
                break;
            default:
                newState = PlaybackState::StoppedState;
                break;
            }
            emit stateChanged(newState);
        });

        setVolume(m_volume);
    }

    return (m_player != nullptr);
}

void AudioPlayer::cleanup()
{
    if (m_player) {
        stop();
        delete m_player;
        m_player = nullptr;
    }
}

bool AudioPlayer::loadFile(const QString &filePath)
{
    if (filePath.isEmpty()) return false;

    m_playlist->clear();
    bool success = m_playlist->addMedia(QUrl::fromLocalFile(filePath));
    if (success) {
        m_playlist->setCurrentIndex(0);
    }
    return success;
}

void AudioPlayer::loadFiles(const QStringList &filePaths)
{
    if (filePaths.isEmpty()) return;

    m_playlist->clear();

    for (const auto &path : filePaths) {
        if (!path.isEmpty()) {
            m_playlist->addMedia(QUrl::fromLocalFile(path));
        }
    }

    m_playlist->setCurrentIndex(0);
}

void AudioPlayer::play()
{
    if (m_player->state() != QMediaPlayer::PlayingState) {
        m_player->play();
    }
}

void AudioPlayer::pause()
{
    if (m_player->state() == QMediaPlayer::PlayingState) {
        m_player->pause();
    }
}

void AudioPlayer::stop()
{
    m_player->stop();
}

qint64 AudioPlayer::position() const
{
    return m_player ? m_player->position() : 0;
}

qint64 AudioPlayer::currentPosition() const
{
    return position();
}

qint64 AudioPlayer::duration() const
{
    return m_player ? m_player->duration() : 0;
}

int AudioPlayer::volume() const
{
    return m_volume;
}

void AudioPlayer::setVolume(int vol)
{
    m_volume = qBound(0, vol, 100);
    
    if (!m_muted) {
        m_player->setVolume(m_volume);
    }
    
    emit volumeChanged(m_volume);
}

AudioPlayer::State AudioPlayer::state() const
{
    if (!m_player) return PlaybackState::StoppedState;

    switch (m_player->state()) {
    case QMediaPlayer::PlayingState:
        return PlaybackState::PlayingState;
    case QMediaPlayer::PausedState:
        return PlaybackState::PausedState;
    default:
        return PlaybackState::StoppedState;
    }
}

bool AudioPlayer::isPlaying() const
{
    return state() == PlaybackState::PlayingState;
}

bool AudioPlayer::isPaused() const
{
    return state() == PlaybackState::PausedState;
}

QString AudioPlayer::currentSource() const
{
    int currentIndex = m_playlist->currentIndex();
    if (currentIndex >= 0 && currentIndex < m_playlist->mediaCount()) {
        return m_playlist->media(currentIndex).canonicalUrl().toLocalFile();
    }
    return QString();
}

void AudioPlayer::setPosition(qint64 pos)
{
    m_player->setPosition(pos);
}

bool AudioPlayer::isMuted() const
{
    return m_muted;
}

void AudioPlayer::setMuted(bool muted)
{
    m_muted = muted;

    if (muted) {
        m_player->setVolume(0);
    } else {
        m_player->setVolume(m_volume);
    }
}

qreal AudioPlayer::playbackRate() const
{
    return m_player->playbackRate();
}

void AudioPlayer::setPlaybackRate(qreal rate)
{
    m_player->setPlaybackRate(qBound(0.1, rate, 3.0));
}
