#include "HomeTab.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

HomeTab::HomeTab(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    applyStyles();
}

void HomeTab::setAudioPlayer(AudioPlayer *player)
{
    m_audioPlayer = player;
    if (m_audioPlayer) {
        connect(m_audioPlayer, &AudioPlayer::positionChanged,
                this, &HomeTab::onPositionChanged);
        connect(m_audioPlayer, &AudioPlayer::durationChanged,
                this, &HomeTab::onDurationChanged);
    }
}

void HomeTab::setDataManager(DataManager *manager)
{
    m_dataManager = manager;
}

void HomeTab::displaySong(const MusicItem &song)
{
    if (m_titleLabel) {
        m_titleLabel->setText(song.title());
    }
    if (m_artistLabel) {
        m_artistLabel->setText(song.artist());
    }
    if (m_genreLabel) {
        if (song.genre().isEmpty()) {
            m_genreLabel->hide();
        } else {
            m_genreLabel->setText(song.genre());
            m_genreLabel->show();
        }
    }
}

void HomeTab::clearDisplay()
{
    if (m_titleLabel) m_titleLabel->setText(QStringLiteral("未在播放"));
    if (m_artistLabel) m_artistLabel->setText(QString());
    if (m_genreLabel) m_genreLabel->hide();
    if (m_progressSlider) m_progressSlider->setValue(0);
    if (m_currentTimeLabel) m_currentTimeLabel->setText(QStringLiteral("0:00"));
    if (m_totalTimeLabel) m_totalTimeLabel->setText(QStringLiteral("0:00"));
}

void HomeTab::onPositionChanged(float position)
{
    if (m_progressSlider && m_audioPlayer) {
        float duration = m_audioPlayer->duration();
        if (duration > 0) {
            m_progressSlider->blockSignals(true);
            m_progressSlider->setValue(static_cast<int>(position / duration * 1000.0f));
            m_progressSlider->blockSignals(false);
        }
    }
    if (m_currentTimeLabel) {
        int secs = static_cast<int>(position);
        m_currentTimeLabel->setText(QString("%1:%2")
            .arg(secs / 60, 2, 10, QChar('0'))
            .arg(secs % 60, 2, 10, QChar('0')));
    }
}

void HomeTab::onDurationChanged(float duration)
{
    if (m_totalTimeLabel) {
        int secs = static_cast<int>(duration);
        m_totalTimeLabel->setText(QString("%1:%2")
            .arg(secs / 60, 2, 10, QChar('0'))
            .arg(secs % 60, 2, 10, QChar('0')));
    }
}

void HomeTab::setupUI()
{
    setStyleSheet(QStringLiteral("background-color: #F5F1E8;"));

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);
    mainLayout->setAlignment(Qt::AlignCenter);

    mainLayout->addStretch();

    QWidget *centerWidget = new QWidget(this);
    QVBoxLayout *centerLayout = new QVBoxLayout(centerWidget);
    centerLayout->setContentsMargins(0, 0, 0, 0);
    centerLayout->setAlignment(Qt::AlignCenter);
    centerLayout->setSpacing(24);

    m_coverLabel = new QLabel(centerWidget);
    m_coverLabel->setFixedSize(220, 220);
    m_coverLabel->setAlignment(Qt::AlignCenter);
    m_coverLabel->setStyleSheet(
        QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, ")
        + QStringLiteral("stop:0 #E8DCC8, stop:1 #D4C4A8); ")
        + QStringLiteral("border-radius: 16px; font-size: 72px;")
    );
    m_coverLabel->setText(QStringLiteral("\xF0\x9F\x8E\xB5"));
    centerLayout->addWidget(m_coverLabel, 0, Qt::AlignCenter);

    QWidget *textWidget = new QWidget(centerWidget);
    QVBoxLayout *textLayout = new QVBoxLayout(textWidget);
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setAlignment(Qt::AlignCenter);
    textLayout->setSpacing(12);

    m_titleLabel = new QLabel(QStringLiteral("未在播放"), textWidget);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        QStringLiteral("color: #2C2C2C; font-size: 24px; font-weight: 600; ")
        + QStringLiteral("background: transparent;")
    );
    textLayout->addWidget(m_titleLabel);

    m_artistLabel = new QLabel(textWidget);
    m_artistLabel->setAlignment(Qt::AlignCenter);
    m_artistLabel->setStyleSheet(
        QStringLiteral("color: #777777; font-size: 15px; background: transparent;")
    );
    textLayout->addWidget(m_artistLabel);

    m_genreLabel = new QLabel(textWidget);
    m_genreLabel->setAlignment(Qt::AlignCenter);
    m_genreLabel->setStyleSheet(
        QStringLiteral("color: #B8956A; font-size: 12px; font-weight: 500; ")
        + QStringLiteral("background-color: #EDE7DC; padding: 4px 12px; border-radius: 12px;")
    );
    m_genreLabel->hide();
    textLayout->addWidget(m_genreLabel, 0, Qt::AlignCenter);

    centerLayout->addWidget(textWidget);

    QWidget *progressWidget = new QWidget(centerWidget);
    QHBoxLayout *progressLayout = new QHBoxLayout(progressWidget);
    progressLayout->setContentsMargins(20, 0, 20, 0);
    progressLayout->setSpacing(8);

    m_currentTimeLabel = new QLabel(QStringLiteral("0:00"), progressWidget);
    m_currentTimeLabel->setStyleSheet(QStringLiteral("color: #999999; font-size: 12px;"));
    m_currentTimeLabel->setFixedWidth(40);

    m_progressSlider = new QSlider(Qt::Horizontal, progressWidget);
    m_progressSlider->setRange(0, 1000);
    m_progressSlider->setValue(0);
    m_progressSlider->setFixedWidth(300);
    m_progressSlider->setCursor(Qt::PointingHandCursor);
    m_progressSlider->setStyleSheet(R"(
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
    )");

    m_totalTimeLabel = new QLabel(QStringLiteral("0:00"), progressWidget);
    m_totalTimeLabel->setStyleSheet(QStringLiteral("color: #999999; font-size: 12px;"));
    m_totalTimeLabel->setFixedWidth(40);

    progressLayout->addWidget(m_currentTimeLabel);
    progressLayout->addWidget(m_progressSlider, 1);
    progressLayout->addWidget(m_totalTimeLabel);

    centerLayout->addWidget(progressWidget);

    mainLayout->addWidget(centerWidget);
    mainLayout->addStretch();

    connect(m_progressSlider, &QSlider::sliderMoved, this, [this](int value) {
        if (m_audioPlayer) {
            float pos = (value / 1000.0f) * m_audioPlayer->duration();
            emit seekRequested(pos);
        }
    });
}

void HomeTab::applyStyles()
{
}
