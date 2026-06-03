#include "LyricsDisplayEngine.h"
#include <QTimer>
#include <QDebug>
#include <algorithm>

LyricsDisplayEngine::LyricsDisplayEngine(QObject *parent)
    : QObject(parent), m_syncTimer(new QTimer(this)) {
    
    connect(m_syncTimer, &QTimer::timeout, this, &LyricsDisplayEngine::onSyncTimer);
    m_syncTimer->setInterval(SYNC_INTERVAL_MS);
}

bool LyricsDisplayEngine::loadLyrics(const QString &filePath) {
    stopPlayback();
    
    bool success = m_parser.parseFile(filePath);
    
    if (success && m_parser.isValid()) {
        m_currentLineIndex = 0;
        emit lyricsLoaded(true);
        qDebug() << "[LyricsDisplay] Loaded:" << filePath 
                 << "(" << m_parser.lineCount() << "lines)";
    } else {
        emit lyricsLoaded(false);
        qWarning() << "[LyricsDisplay] Failed to load:" << filePath;
    }
    
    return success;
}

bool LyricsDisplayEngine::loadLyricsContent(const QByteArray &content, const QString &encoding) {
    stopPlayback();
    
    bool success = m_parser.parseContent(content, encoding);
    
    if (success && m_parser.isValid()) {
        m_currentLineIndex = 0;
        emit lyricsLoaded(true);
    } else {
        emit lyricsLoaded(false);
    }
    
    return success;
}

void LyricsDisplayEngine::startPlayback() {
    if (!m_parser.isValid()) {
        qWarning() << "[LyricsDisplay] No lyrics loaded";
        return;
    }
    
    m_isPlaying = true;
    m_syncTimer->start();
    
    emit playbackStateChanged(true);
    qDebug() << "[LyricsDisplay] Playback started at" << m_currentPosition << "ms";
}

void LyricsDisplayEngine::pausePlayback() {
    m_isPlaying = false;
    m_syncTimer->stop();
    
    emit playbackStateChanged(false);
}

void LyricsDisplayEngine::stopPlayback() {
    m_isPlaying = false;
    m_syncTimer->stop();
    m_currentPosition = 0;
    m_currentLineIndex = (m_parser.lineCount() > 0) ? 0 : -1;
    
    emit playbackStateChanged(false);
}

void LyricsDisplayEngine::seekToPosition(qint64 positionMs) {
    m_currentPosition = qMax(0LL, positionMs);
    
    int newLineIndex = findCurrentLineByBinarySearch(m_currentPosition);
    updateCurrentLine(newLineIndex);
    
    emit positionChanged(m_currentPosition);
}

void LyricsDisplayEngine::setDisplayMode(DisplayMode mode) {
    m_displayMode = mode;
}

void LyricsDisplayEngine::setHighlightConfig(const HighlightConfig &config) {
    m_highlightConfig = config;
}

QString LyricsDisplayEngine::currentText() const {
    if (m_currentLineIndex >= 0 && m_currentLineIndex < m_parser.lines().size()) {
        return m_parser.lines()[m_currentLineIndex].text;
    }
    return QString();
}

LyricsDisplayEngine::VisibleLines LyricsDisplayEngine::getVisibleLines(int contextLines) const {
    VisibleLines visible;
    
    if (m_currentLineIndex >= 0 && m_currentLineIndex < m_parser.lines().size()) {
        visible.currentLineIndex = m_currentLineIndex;
        visible.currentText = m_parser.lines()[m_currentLineIndex].text;
        
        int prevIdx = m_currentLineIndex - contextLines;
        if (prevIdx >= 0) {
            visible.previousLineIndex = prevIdx;
            visible.previousText = m_parser.lines()[prevIdx].text;
        }
        
        int nextIdx = m_currentLineIndex + contextLines;
        if (nextIdx < m_parser.lines().size()) {
            visible.nextLineIndex = nextIdx;
            visible.nextText = m_parser.lines()[nextIdx].text;
        }
        
        if (m_currentLineIndex > 0 && m_currentLineIndex < m_parser.lines().size()) {
            qint64 lineStart = m_parser.lines()[m_currentLineIndex].timestampMs;
            qint64 lineEnd = (m_currentLineIndex + 1 < m_parser.lines().size())
                ? m_parser.lines()[m_currentLineIndex + 1].timestampMs
                : lineStart + 5000;
            
            qint64 duration = lineEnd - lineStart;
            if (duration > 0) {
                visible.currentProgress = static_cast<double>(m_currentPosition - lineStart) / duration;
                visible.currentProgress = qBound(0.0, visible.currentProgress, 1.0);
            }
        }
    }
    
    return visible;
}

void LyricsDisplayEngine::onSyncTimer() {
    if (!m_isPlaying || !m_parser.isValid()) return;
    
    m_currentPosition += SYNC_INTERVAL_MS;
    
    int newLineIndex = findCurrentLineByBinarySearch(m_currentPosition);
    
    if (newLineIndex != m_currentLineIndex) {
        updateCurrentLine(newLineIndex);
    } else {
        emit positionChanged(m_currentPosition);
    }
}

int LyricsDisplayEngine::findCurrentLineByBinarySearch(qint64 position) const {
    const auto &lines = m_parser.lines();
    
    if (lines.isEmpty()) return -1;
    
    if (position <= lines.first().timestampMs) return 0;
    if (position >= lines.last().timestampMs) return lines.size() - 1;
    
    int left = 0;
    int right = lines.size() - 1;
    
    while (left <= right) {
        int mid = left + (right - left) / 2;
        
        if (mid == lines.size() - 1 || 
            (lines[mid].timestampMs <= position && 
             lines[mid + 1].timestampMs > position)) {
            return mid;
        }
        
        if (lines[mid].timestampMs < position) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    
    return left;
}

void LyricsDisplayEngine::updateCurrentLine(int newIndex) {
    m_currentLineIndex = newIndex;
    
    QString text = currentText();
    emit currentLineChanged(m_currentLineIndex, text);
    emit positionChanged(m_currentPosition);
}
