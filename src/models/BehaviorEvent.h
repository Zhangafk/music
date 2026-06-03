#ifndef BEHAVIOREVENT_H
#define BEHAVIOREVENT_H

#include <QString>
#include <QDateTime>
#include <QVariantMap>

enum class EventType {
    PlayStart = 0,
    PlayComplete = 1,
    SkipEarly = 2,
    SkipMid = 3,
    RepeatPlay = 4,
    AddToPlaylist = 5,
    Like = 6,
    Share = 7
};

class BehaviorEvent {
public:
    BehaviorEvent() = default;
    
    QString eventId;
    QString songId;
    QString userId;
    EventType type = EventType::PlayStart;
    QDateTime timestamp;
    double playbackProgress = 0.0;
    QString sessionId;
    QString source;
    QString deviceInfo;
    QVariantMap metadata;
    
    QString getEventId() const { return eventId; }
    void setEventId(const QString &id) { eventId = id; }
    
    QString getSongId() const { return songId; }
    void setSongId(const QString &id) { songId = id; }
    
    int getEventType() const { return static_cast<int>(type); }
    void setEventType(int type) { this->type = static_cast<EventType>(type); }
    
    QDateTime getTimestamp() const { return timestamp; }
    void setTimestamp(const QDateTime &ts) { timestamp = ts; }
    
    double getPlaybackProgress() const { return playbackProgress; }
    void setPlaybackProgress(double progress) { playbackProgress = progress; }
    
    QString getSessionId() const { return sessionId; }
    void setSessionId(const QString &id) { sessionId = id; }
    
    QString getSource() const { return source; }
    void setSource(const QString &s) { source = s; }
    
    QString getDeviceInfo() const { return deviceInfo; }
    void setDeviceInfo(const QString &info) { deviceInfo = info; }
    
    QVariantMap getMetadata() const { return metadata; }
    void setMetadata(const QVariantMap &data) { metadata = data; }
};

#endif
