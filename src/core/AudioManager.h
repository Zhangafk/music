#ifndef AUDIOMANAGER_H
#define AUDIOMANAGER_H

#include <QObject>
#include <QString>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif

class AudioManagerPrivate;

class AudioManager : public QObject {
    Q_OBJECT
    
    Q_PROPERTY(qreal position READ position NOTIFY positionChanged)
    Q_PROPERTY(qreal duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY playbackStateChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(QString currentFile READ currentFile NOTIFY fileChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorOccurred)
    
public:
    explicit AudioManager(QObject *parent = nullptr);
    ~AudioManager();
    
    qreal position() const { return m_position; }
    qreal duration() const { return m_duration; }
    bool isPlaying() const { return m_isPlaying; }
    int volume() const { return m_volume; }
    QString currentFile() const { return m_currentFile; }
    QString errorString() const { return m_errorString; }
    
public slots:
    void playFile(const QString &filePath);
    void play();
    void pause();
    void stop();
    void setVolume(int volume);
    void seek(qreal positionSeconds);
    void togglePlayPause();
    
signals:
    void positionChanged(qreal position);
    void durationChanged(qreal duration);
    void playbackStateChanged(bool playing);
    void playbackFinished();
    void volumeChanged(int volume);
    void fileChanged(const QString &filePath);
    void errorOccurred(const QString &errorString);
    
private:
    void setupWaveDevice();
    void fillBuffer(void* pHdr);
    void decodeMP3ToPCM();
    void setupWAVFormat();
    void fillBufferFromPCM(char* buffer, int bufferSize);
    void fillBufferFromMP3(char* buffer, int bufferSize);
    
#ifdef _WIN32
    static void CALLBACK waveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2);
#endif
    
    AudioManagerPrivate* d;
    
    qreal m_position = 0;
    qreal m_duration = 0;
    int m_volume = 70;
    bool m_isPlaying = false;
    QString m_currentFile;
    QString m_errorString;
};

#endif // AUDIOMANAGER_H
