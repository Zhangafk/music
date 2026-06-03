#ifndef PLAYERCONTROLBAR_H
#define PLAYERCONTROLBAR_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include "../models/MusicItem.h"
#include "core/AudioPlayer_qt5.h"

class PlayerControlBar : public QWidget
{
    Q_OBJECT

public:
    explicit PlayerControlBar(QWidget *parent = nullptr);

    void setAudioPlayer(AudioPlayer *player);
    void updateSongInfo(const MusicItem &song);
    void updatePlaybackState(PlaybackState state);
    void updatePosition(float position, float duration);

signals:
    void playPauseClicked();
    void stopClicked();
    void nextClicked();
    void previousClicked();
    void seekRequested(float position);

private slots:
    void onAudioStateChanged(PlaybackState state);
    void onPositionChanged(float position);
    void onDurationChanged(float duration);

private:
    void setupUI();
    void applyStyles();

    AudioPlayer *m_audioPlayer = nullptr;

    QLabel *m_coverLabel = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_artistLabel = nullptr;

    QPushButton *m_playPauseBtn = nullptr;
    QPushButton *m_prevBtn = nullptr;
    QPushButton *m_nextBtn = nullptr;

    QWidget *m_progressContainer = nullptr;
    QSlider *m_progressSlider = nullptr;
    QLabel *m_currentTimeLabel = nullptr;
    QLabel *m_totalTimeLabel = nullptr;

    QPushButton *m_volumeBtn = nullptr;
    QPushButton *m_playlistBtn = nullptr;
};

#endif // PLAYERCONTROLBAR_H
