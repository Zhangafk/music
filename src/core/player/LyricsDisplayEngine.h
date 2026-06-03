#ifndef LYRICSDISPLAYENGINE_H
#define LYRICSDISPLAYENGINE_H

#include <QObject>
#include <QString>
#include <QList>
#include <QTimer>
#include "LrcParser.h"

enum class DisplayMode {
    Standard,
    Fullscreen,
    Floating,
    Bilingual
};

struct HighlightConfig {
    QColor activeColor = QColor(255, 100, 100);
    QColor inactiveColor = QColor(200, 200, 200);
    int activeFontSizeDelta = 4;
    float activeOpacity = 1.0f;
    float inactiveOpacity = 0.5f;
};

class LyricsDisplayEngine : public QObject {
    Q_OBJECT
    
    Q_PROPERTY(int currentLineIndex READ currentLineIndex NOTIFY currentLineChanged)
    Q_PROPERTY(QString currentText READ currentText NOTIFY currentLineChanged)
    Q_PROPERTY(qint64 currentPositionMs READ currentPositionMs WRITE seekToPosition NOTIFY positionChanged)
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY playbackStateChanged)
    
public:
    explicit LyricsDisplayEngine(QObject *parent = nullptr);
    
    bool loadLyrics(const QString &filePath);
    bool loadLyricsContent(const QByteArray &content, const QString &encoding = "");
    
    LrcParser* parser() { return &m_parser; }
    const QList<LrcLine>& lines() const { return m_parser.lines(); }
    
    void startPlayback();
    void pausePlayback();
    void stopPlayback();
    void seekToPosition(qint64 positionMs);
    
    int currentLineIndex() const { return m_currentLineIndex; }
    QString currentText() const;
    qint64 currentPositionMs() const { return m_currentPosition; }
    bool isPlaying() const { return m_isPlaying; }
    
    void setDisplayMode(DisplayMode mode);
    DisplayMode displayMode() const { return m_displayMode; }
    
    void setHighlightConfig(const HighlightConfig &config);
    HighlightConfig highlightConfig() const { return m_highlightConfig; }
    
    struct VisibleLines {
        int previousLineIndex = -1;
        int currentLineIndex = -1;
        int nextLineIndex = -1;
        
        QString previousText;
        QString currentText;
        QString nextText;
        
        double currentProgress = 0.0;
    };
    
    VisibleLines getVisibleLines(int contextLines = 1) const;
    
    static constexpr int SYNC_INTERVAL_MS = 50;

signals:
    void lyricsLoaded(bool success);
    void currentLineChanged(int index, const QString &text);
    void positionChanged(qint64 positionMs);
    void playbackStateChanged(bool playing);

private slots:
    void onSyncTimer();

private:
    LrcParser m_parser;
    QTimer *m_syncTimer = nullptr;
    
    int m_currentLineIndex = -1;
    qint64 m_currentPosition = 0;
    bool m_isPlaying = false;
    DisplayMode m_displayMode = DisplayMode::Standard;
    HighlightConfig m_highlightConfig;
    
    int findCurrentLineByBinarySearch(qint64 position) const;
    void updateCurrentLine(int newIndex);
};

#endif // LYRICSDISPLAYENGINE_H
