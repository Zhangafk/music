#include "PlayerControlBar.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>

PlayerControlBar::PlayerControlBar(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    applyStyles();
}

void PlayerControlBar::setAudioPlayer(AudioPlayer *player)
{
    m_audioPlayer = player;
    if (m_audioPlayer) {
        connect(m_audioPlayer, &AudioPlayer::stateChanged, this, &PlayerControlBar::onAudioStateChanged);
        connect(m_audioPlayer, &AudioPlayer::positionChanged, this, &PlayerControlBar::onPositionChanged);
        connect(m_audioPlayer, &AudioPlayer::durationChanged, this, &PlayerControlBar::onDurationChanged);
    }
}

void PlayerControlBar::updateSongInfo(const MusicItem &song)
{
    if (m_titleLabel) m_titleLabel->setText(song.title());
    if (m_artistLabel) m_artistLabel->setText(song.artist());
}

void PlayerControlBar::updatePlaybackState(PlaybackState state)
{
    if (!m_playPauseBtn) return;

    switch (state) {
        case PlaybackState::PlayingState:
            m_playPauseBtn->setText(QStringLiteral("\xE2\x8F\xB8"));
            break;
        case PlaybackState::PausedState:
        case PlaybackState::StoppedState:
            m_playPauseBtn->setText(QStringLiteral("\x25B6"));
            break;
    }
}

void PlayerControlBar::updatePosition(float position, float duration)
{
    if (m_progressSlider && duration > 0) {
        m_progressSlider->blockSignals(true);
        m_progressSlider->setValue(static_cast<int>(position / duration * 1000.0f));
        m_progressSlider->blockSignals(false);
    }
    if (m_currentTimeLabel) {
        int secs = static_cast<int>(position);
        m_currentTimeLabel->setText(QString("%1:%2").arg(secs / 60, 2, 10, QChar('0')).arg(secs % 60, 2, 10, QChar('0')));
    }
    if (m_totalTimeLabel && duration > 0) {
        int secs = static_cast<int>(duration);
        m_totalTimeLabel->setText(QString("%1:%2").arg(secs / 60, 2, 10, QChar('0')).arg(secs % 60, 2, 10, QChar('0')));
    }
}

void PlayerControlBar::onAudioStateChanged(PlaybackState state)
{
    updatePlaybackState(state);
}

void PlayerControlBar::onPositionChanged(float position)
{
    if (m_audioPlayer) {
        updatePosition(position, m_audioPlayer->duration());
    }
}

void PlayerControlBar::onDurationChanged(float duration)
{
    if (m_audioPlayer) {
        updatePosition(m_audioPlayer->currentPosition(), duration);
    }
}

void PlayerControlBar::setupUI()
{
    setFixedHeight(72);

    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(24, 12, 24, 12);
    mainLayout->setSpacing(16);

    QWidget *leftWidget = new QWidget(this);
    QHBoxLayout *leftLayout = new QHBoxLayout(leftWidget);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(10);

    m_coverLabel = new QLabel(leftWidget);
    m_coverLabel->setFixedSize(42, 42);
    m_coverLabel->setStyleSheet(
        QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, ")
        + QStringLiteral("stop:0 #E8DCC8, stop:1 #D4C4A8); border-radius: 6px; font-size: 18px;")
    );
    m_coverLabel->setAlignment(Qt::AlignCenter);
    m_coverLabel->setText(QStringLiteral("\xF0\x9F\x8E\xB5"));
    leftLayout->addWidget(m_coverLabel);

    QWidget *textWidget = new QWidget(leftWidget);
    QVBoxLayout *textLayout = new QVBoxLayout(textWidget);
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(2);

    m_titleLabel = new QLabel(QStringLiteral("未在播放"), textWidget);
    m_titleLabel->setStyleSheet(QStringLiteral("color: #2C2C2C; font-size: 13px;"));
    textLayout->addWidget(m_titleLabel);

    m_artistLabel = new QLabel(textWidget);
    m_artistLabel->setStyleSheet(QStringLiteral("color: #999999; font-size: 11px;"));
    textLayout->addWidget(m_artistLabel);

    leftLayout->addWidget(textWidget, 1);
    mainLayout->addWidget(leftWidget, 1);

    QWidget *centerWidget = new QWidget(this);
    QVBoxLayout *centerLayout = new QVBoxLayout(centerWidget);
    centerLayout->setContentsMargins(0, 0, 0, 0);
    centerLayout->setSpacing(8);
    centerLayout->setAlignment(Qt::AlignCenter);

    QWidget *btnRow = new QWidget(centerWidget);
    QHBoxLayout *btnLayout = new QHBoxLayout(btnRow);
    btnLayout->setContentsMargins(0, 0, 0, 0);
    btnLayout->setSpacing(14);

    m_prevBtn = new QPushButton(QStringLiteral("\xE2\x8F\xAE"), btnRow);
    m_prevBtn->setFixedSize(34, 34);
    m_prevBtn->setCursor(Qt::PointingHandCursor);

    m_playPauseBtn = new QPushButton(QStringLiteral("\x25B6"), btnRow);
    m_playPauseBtn->setFixedSize(42, 42);
    m_playPauseBtn->setCursor(Qt::PointingHandCursor);

    m_nextBtn = new QPushButton(QStringLiteral("\xE2\x8F\xAD"), btnRow);
    m_nextBtn->setFixedSize(34, 34);
    m_nextBtn->setCursor(Qt::PointingHandCursor);

    btnLayout->addWidget(m_prevBtn);
    btnLayout->addWidget(m_playPauseBtn);
    btnLayout->addWidget(m_nextBtn);
    btnLayout->setAlignment(Qt::AlignCenter);

    centerLayout->addWidget(btnRow);

    m_progressContainer = new QWidget(centerWidget);
    QHBoxLayout *progressLayout = new QHBoxLayout(m_progressContainer);
    progressLayout->setContentsMargins(0, 0, 0, 0);
    progressLayout->setSpacing(8);

    m_currentTimeLabel = new QLabel(QStringLiteral("0:00"), m_progressContainer);
    m_currentTimeLabel->setStyleSheet(QStringLiteral("color: #999999; font-size: 11px;"));
    m_currentTimeLabel->setFixedWidth(35);

    m_progressSlider = new QSlider(Qt::Horizontal, m_progressContainer);
    m_progressSlider->setRange(0, 1000);
    m_progressSlider->setValue(0);
    m_progressSlider->setFixedWidth(250);
    m_progressSlider->setCursor(Qt::PointingHandCursor);

    m_totalTimeLabel = new QLabel(QStringLiteral("0:00"), m_progressContainer);
    m_totalTimeLabel->setStyleSheet(QStringLiteral("color: #999999; font-size: 11px;"));
    m_totalTimeLabel->setFixedWidth(35);

    progressLayout->addWidget(m_currentTimeLabel);
    progressLayout->addWidget(m_progressSlider, 1);
    progressLayout->addWidget(m_totalTimeLabel);
    progressLayout->setAlignment(Qt::AlignCenter);

    centerLayout->addWidget(m_progressContainer);
    mainLayout->addWidget(centerWidget, 1);

    QWidget *rightWidget = new QWidget(this);
    QHBoxLayout *rightLayout = new QHBoxLayout(rightWidget);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(10);

    m_volumeBtn = new QPushButton(QStringLiteral("\xF0\x9F\x94\x8A"), rightWidget);
    m_volumeBtn->setFixedSize(30, 30);
    m_volumeBtn->setCursor(Qt::PointingHandCursor);

    m_playlistBtn = new QPushButton(QStringLiteral("\xF0\x9F\x93\x8B"), rightWidget);
    m_playlistBtn->setFixedSize(30, 30);
    m_playlistBtn->setCursor(Qt::PointingHandCursor);

    rightLayout->addWidget(m_volumeBtn);
    rightLayout->addWidget(m_playlistBtn);
    rightLayout->setAlignment(Qt::AlignRight);

    mainLayout->addWidget(rightWidget, 1);

    connect(m_playPauseBtn, &QPushButton::clicked, this, &PlayerControlBar::playPauseClicked);
    connect(m_prevBtn, &QPushButton::clicked, this, &PlayerControlBar::previousClicked);
    connect(m_nextBtn, &QPushButton::clicked, this, &PlayerControlBar::nextClicked);

    connect(m_progressSlider, &QSlider::sliderMoved, this, [this](int value) {
        if (m_audioPlayer) {
            float pos = (value / 1000.0f) * m_audioPlayer->duration();
            emit seekRequested(pos);
        }
    });
}

void PlayerControlBar::applyStyles()
{
    setStyleSheet(QStringLiteral("background: #FFFFFF; border-radius: 12px 12px 0 0;"));

    QString controlStyle = R"(
        QPushButton {
            border: none;
            border-radius: 17px;
            background: transparent;
            color: #B8956A;
            font-size: 15px;
        }
        QPushButton:hover { background: #F5F1E8; }
        QPushButton:pressed { background: #EDE7DC; }
    )";

    QString playStyle = R"(
        QPushButton {
            border: none;
            border-radius: 21px;
            background: #B8956A;
            color: #FFFFFF;
            font-size: 18px;
            font-weight: bold;
        }
        QPushButton:hover { background: #D4A574; }
        QPushButton:pressed { background: #A07D50; }
    )";

    QString sideStyle = R"(
        QPushButton {
            border: none;
            border-radius: 6px;
            background: transparent;
            color: #999999;
            font-size: 13px;
        }
        QPushButton:hover { background: #F5F1E8; color: #777777; }
    )";

    QString sliderStyle = R"(
        QSlider::groove:horizontal {
            height: 6px;
            background: #EDE7DC;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            width: 14px;
            height: 14px;
            margin: -4px 0;
            background: #FFFFFF;
            border: 3px solid #B8956A;
            border-radius: 7px;
        }
        QSlider::sub-page:horizontal {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #B8956A, stop:1 #D4A574);
            border-radius: 3px;
        }
    )";

    if (m_prevBtn) m_prevBtn->setStyleSheet(controlStyle);
    if (m_nextBtn) m_nextBtn->setStyleSheet(controlStyle);
    if (m_playPauseBtn) m_playPauseBtn->setStyleSheet(playStyle);
    if (m_volumeBtn) m_volumeBtn->setStyleSheet(sideStyle);
    if (m_playlistBtn) m_playlistBtn->setStyleSheet(sideStyle);
    if (m_progressSlider) m_progressSlider->setStyleSheet(sliderStyle);
}
