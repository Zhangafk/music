#include "AudioPlayer.h"
#include <QDebug>
#include <QFile>
#include <QFileInfo>

// ✅ 在miniaudio.h之前包含 stb_vorbis 以启用 OGG Vorbis 解码
// STB_VORBIS_NO_INTEGER_CONVERSION: 禁用整数转换功能，避免 L/C/R 宏与 C++ 冲突
// miniaudio 使用 float 解码路径，不需要整数转换
// stb_vorbis 是纯C库，用 extern "C" 包裹避免 C++ name mangling 问题
extern "C" {
#define STB_VORBIS_NO_INTEGER_CONVERSION
#define STB_VORBIS_IMPLEMENTATION
#include "../stb_vorbis.c"
}

// ✅ 必须在miniaudio.h之前定义实现宏
#define MINIAUDIO_IMPLEMENTATION
// ✅ 使用根目录的完整版miniaudio.h
#include "../miniaudio.h"

AudioPlayer::AudioPlayer(QObject *parent)
    : QObject(parent)
{
    m_positionTimer = new QTimer(this);
    connect(m_positionTimer, &QTimer::timeout, this, &AudioPlayer::updatePosition);
}

AudioPlayer::~AudioPlayer()
{
    cleanup();
}

bool AudioPlayer::initialize()
{
    if (m_initialized) {
        return true;
    }

#ifdef MINIAUDIO_IMPLEMENTATION
    m_engine = new ma_engine;
    
    ma_result result = ma_engine_init(NULL, (ma_engine*)m_engine);
    if (result != MA_SUCCESS) {
        qWarning() << "AudioPlayer: ma_engine_init failed with error code:" << result;
        emitError(QStringLiteral("Failed to initialize audio engine"));
        delete (ma_engine*)m_engine;
        m_engine = nullptr;
        return false;
    }

    m_initialized = true;
    m_positionTimer->start(100);  // 100ms 精度，歌词滚动更流畅
    qDebug() << "AudioPlayer: Audio engine initialized successfully";
#else
    qWarning() << "AudioPlayer: miniaudio not defined, audio will not work";
#endif

    return true;
}

void AudioPlayer::cleanup()
{
    if (m_positionTimer) {
        m_positionTimer->stop();
    }

    stop();

#ifdef MINIAUDIO_IMPLEMENTATION
    if (m_currentSound) {
        ma_sound_uninit((ma_sound*)m_currentSound);
        delete (ma_sound*)m_currentSound;
        m_currentSound = nullptr;
    }

    if (m_engine) {
        ma_engine_uninit((ma_engine*)m_engine);
        delete (ma_engine*)m_engine;
        m_engine = nullptr;
    }
#endif

    m_initialized = false;
}

bool AudioPlayer::loadFile(const QString &filePath)
{
    if (!m_initialized) {
        emitError(QStringLiteral("Audio engine not initialized"));
        return false;
    }

#ifdef MINIAUDIO_IMPLEMENTATION
    stop();

    if (m_currentSound) {
        ma_sound_uninit((ma_sound*)m_currentSound);
        delete (ma_sound*)m_currentSound;
        m_currentSound = nullptr;
    }
    
    qDebug() << "=== AudioPlayer: Loading file ===";
    qDebug() << "Original path:" << filePath;
    qDebug() << "Path length:" << filePath.length();
    qDebug() << "Path exists:" << QFile::exists(filePath);

    QByteArray pathUtf8 = filePath.toUtf8();
    std::wstring pathWide = filePath.toStdWString();

    bool isHttpUrl = filePath.startsWith("http://") || filePath.startsWith("https://");
    qDebug() << "Is HTTP URL:" << isHttpUrl;
    
    m_currentSound = new ma_sound;
    
    ma_result result;
    
#if defined(_WIN32)
    if (isHttpUrl) {
        qDebug() << "Using ma_sound_init_from_file (UTF-8) for HTTP URL";
        result = ma_sound_init_from_file(
            (ma_engine*)m_engine,
            pathUtf8.constData(),
            0,
            nullptr,
            nullptr,
            (ma_sound*)m_currentSound
        );
    } else {
        qDebug() << "Using ma_sound_init_from_file_w (wide char) for local path";
        result = ma_sound_init_from_file_w(
            (ma_engine*)m_engine,
            pathWide.c_str(),
            0,
            nullptr,
            nullptr,
            (ma_sound*)m_currentSound
        );
    }
#else
    result = ma_sound_init_from_file(
        (ma_engine*)m_engine,
        pathUtf8.constData(),
        0,
        nullptr,
        nullptr,
        (ma_sound*)m_currentSound
    );
#endif
    
    qDebug() << "ma_result code:" << result;

    if (result != MA_SUCCESS) {
        // 检测文件格式，给出更有用的错误提示
        QString suffix = QFileInfo(filePath).suffix().toLower();
        QString errorMsg;
        if (suffix == "m4a" || suffix == "aac") {
            errorMsg = QStringLiteral("M4A/AAC格式不支持（需要AAC解码器）: ") + filePath;
        } else if (suffix == "wma") {
            errorMsg = QStringLiteral("WMA格式不支持: ") + filePath;
        } else if (suffix == "opus") {
            errorMsg = QStringLiteral("Opus格式不支持（需要Opus解码器）: ") + filePath;
        } else if (suffix == "ogg" || suffix == "oga") {
            // OGG 理论上已通过 stb_vorbis 支持，如果仍然失败可能是文件损坏或非 Vorbis 编码
            errorMsg = QStringLiteral("OGG文件加载失败（可能文件损坏或非Vorbis编码，错误码=%1）: ").arg(result) + filePath;
        } else {
            errorMsg = QStringLiteral("音频文件加载失败（格式可能不支持，错误码=%1）: ").arg(result) + filePath;
        }
        qWarning() << "[AudioPlayer]" << errorMsg;
        emitError(errorMsg);
        delete (ma_sound*)m_currentSound;
        m_currentSound = nullptr;
        return false;
    }

    ma_uint64 lengthInFrames;
    if (ma_sound_get_length_in_pcm_frames((ma_sound*)m_currentSound, &lengthInFrames) == MA_SUCCESS) {
        ma_uint32 channels, sampleRate;
        ma_data_source_get_data_format(
            ma_sound_get_data_source((ma_sound*)m_currentSound), 
            nullptr, 
            &channels, 
            &sampleRate, 
            nullptr, 
            0
        );
        m_duration = static_cast<float>(lengthInFrames) / sampleRate;
    } else {
        m_duration = 0.0f;
    }

    emit durationChanged(m_duration);
    qDebug() << "AudioPlayer: Loaded file" << filePath << "duration:" << m_duration << "s";
#else
    Q_UNUSED(filePath);
#endif

    return true;
}

void AudioPlayer::play()
{
    if (!m_initialized || !m_currentSound) {
        return;
    }

#ifdef MINIAUDIO_IMPLEMENTATION
    ma_result result = ma_sound_start((ma_sound*)m_currentSound);
    if (result == MA_SUCCESS) {
        setState(PlaybackState::Playing);
    } else {
        emitError(QStringLiteral("Playback failed"));
    }
#endif
}

void AudioPlayer::pause()
{
    if (!m_initialized || !m_currentSound) {
        return;
    }

#ifdef MINIAUDIO_IMPLEMENTATION
    ma_result result = ma_sound_stop((ma_sound*)m_currentSound);
    if (result == MA_SUCCESS) {
        setState(PlaybackState::Paused);
    }
#endif
}

void AudioPlayer::stop()
{
    if (!m_initialized || !m_currentSound) {
        return;
    }

#ifdef MINIAUDIO_IMPLEMENTATION
    ma_sound_stop((ma_sound*)m_currentSound);
    ma_sound_seek_to_pcm_frame((ma_sound*)m_currentSound, 0);
#endif

    setState(PlaybackState::Stopped);
    emit positionChanged(0.0f);
}

void AudioPlayer::seek(float positionInSeconds)
{
    if (!m_initialized || !m_currentSound) {
        return;
    }

#ifdef MINIAUDIO_IMPLEMENTATION
    ma_uint32 channels, sampleRate;
    ma_data_source_get_data_format(
        ma_sound_get_data_source((ma_sound*)m_currentSound), 
        nullptr, 
        &channels, 
        &sampleRate, 
        nullptr, 
        0
    );
    
    ma_uint64 framePosition = static_cast<ma_uint64>(positionInSeconds * sampleRate);
    ma_sound_seek_to_pcm_frame((ma_sound*)m_currentSound, framePosition);
    emit positionChanged(positionInSeconds);
#endif
}

PlaybackState AudioPlayer::state() const
{
    return m_state;
}

float AudioPlayer::currentPosition() const
{
    if (!m_initialized || !m_currentSound) {
        return 0.0f;
    }

#ifdef MINIAUDIO_IMPLEMENTATION
    ma_uint64 framePosition;
    if (ma_sound_get_cursor_in_pcm_frames((ma_sound*)m_currentSound, &framePosition) == MA_SUCCESS) {
        ma_uint32 channels, sampleRate;
        ma_data_source_get_data_format(
            ma_sound_get_data_source((ma_sound*)m_currentSound), 
            nullptr, 
            &channels, 
            &sampleRate, 
            nullptr, 
            0
        );
        return static_cast<float>(framePosition) / sampleRate;
    }
    return 0.0f;
#else
    return 0.0f;
#endif
}

float AudioPlayer::duration() const
{
    return m_duration;
}

float AudioPlayer::volume() const
{
    return m_volume;
}

void AudioPlayer::setVolume(float volume)
{
    m_volume = qBound(0.0f, volume, 1.0f);

#ifdef MINIAUDIO_IMPLEMENTATION
    if (m_initialized && m_currentSound) {
        ma_sound_set_volume((ma_sound*)m_currentSound, m_volume);
    }
#endif

    emit volumeChanged(m_volume);
}

bool AudioPlayer::isPlaying() const
{
    return m_state == PlaybackState::Playing;
}

bool AudioPlayer::isPaused() const
{
    return m_state == PlaybackState::Paused;
}

bool AudioPlayer::isStopped() const
{
    return m_state == PlaybackState::Stopped;
}

void AudioPlayer::updatePosition()
{
    if (m_state == PlaybackState::Playing) {
        float pos = currentPosition();
        emit positionChanged(pos);

        if (pos >= m_duration && m_duration > 0) {
            stop();
            emit playbackFinished();
        }
    }
}

void AudioPlayer::setState(PlaybackState newState)
{
    if (m_state != newState) {
        m_state = newState;
        emit stateChanged(newState);
    }
}

void AudioPlayer::emitError(const QString &message)
{
    qWarning() << "AudioPlayer Error:" << message;
    emit errorOccurred(message);
}
