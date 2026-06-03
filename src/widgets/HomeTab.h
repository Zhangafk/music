#ifndef HOMETAB_H
#define HOMETAB_H

#include <QWidget>
#include <QLabel>
#include <QSlider>
#include "../models/MusicItem.h"
#include "core/AudioPlayer_qt5.h"
#include "core/DataManager.h"

class HomeTab : public QWidget
{
    Q_OBJECT

public:
    explicit HomeTab(QWidget *parent = nullptr);

    void setAudioPlayer(AudioPlayer *player);
    void setDataManager(DataManager *manager);
    void displaySong(const MusicItem &song);
    void clearDisplay();

signals:
    void requestPlay();
    void requestPause();
    void requestStop();
    void seekRequested(float position);

private slots:
    void onPositionChanged(float position);
    void onDurationChanged(float duration);

private:
    void setupUI();
    void applyStyles();

    AudioPlayer *m_audioPlayer = nullptr;
    DataManager *m_dataManager = nullptr;

    QLabel *m_coverLabel = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_artistLabel = nullptr;
    QLabel *m_genreLabel = nullptr;
    QSlider *m_progressSlider = nullptr;
    QLabel *m_currentTimeLabel = nullptr;
    QLabel *m_totalTimeLabel = nullptr;
};

#endif // HOMETAB_H
