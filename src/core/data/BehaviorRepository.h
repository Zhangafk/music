#ifndef BEHAVIORREPOSITORY_H
#define BEHAVIORREPOSITORY_H

#include <QObject>
#include <QString>
#include <QList>
#include <QMap>
#include <QDateTime>
#include <QVariantMap>
#include <QSqlQuery>

struct BehaviorEventRecord {
    QString eventId;
    QString songId;
    QString userId;
    int eventType;
    QDateTime timestamp;
    double playbackProgress;
    QString sessionId;
    QVariantMap metadata;
};

class BehaviorRepository : public QObject {
    Q_OBJECT
public:
    explicit BehaviorRepository(QObject *parent = nullptr);
    
    bool insertEvent(const BehaviorEventRecord &event);
    bool insertEvents(const QList<BehaviorEventRecord> &events);
    
    QList<BehaviorEventRecord> queryEvents(
        const QString &userId = "default",
        const QDateTime &startTime = QDateTime(),
        const QDateTime &endTime = QDateTime(),
        int eventType = -1,
        int limit = 100,
        int offset = 0
    );
    
    QList<BehaviorEventRecord> queryRecentEvents(
        const QString &userId = "default",
        int limit = 100
    );
    
    QList<BehaviorEventRecord> queryEventsBySong(
        const QString &songId,
        const QString &userId = "default",
        int limit = 50
    );
    
    QMap<QString, double> getCompletionStats(
        const QString &songId,
        const QString &userId = "default",
        int days = 90
    );
    
    int getRepeatCount(
        const QString &songId,
        const QString &userId = "default",
        qint64 windowHours = 24
    );
    
    QMap<int, int> getHourlyDistribution(
        const QString &userId = "default",
        int days = 30
    );
    
    QMap<int, int> getWeeklyDistribution(
        const QString &userId = "default",
        int days = 90
    );
    
    int getTotalEventCount(
        const QString &userId = "default",
        int eventType = -1
    );
    
    bool deleteOldEvents(int olderThanDays);

signals:
    void eventInserted(const QString &eventId);
    void errorOccurred(const QString &error);

private:
    BehaviorEventRecord recordToEvent(const QSqlQuery &query) const;
};

#endif // BEHAVIORREPOSITORY_H
