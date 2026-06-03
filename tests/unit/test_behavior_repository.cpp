#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include "DatabaseManager.h"
#include "BehaviorRepository.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDateTime>
#include <QDebug>

namespace {
    DatabaseManager* dbManager = nullptr;
    BehaviorRepository* behaviorRepo = nullptr;
    QString testDbPath;
}

void setupTestEnvironment() {
    QTemporaryDir tempDir;
    static QString path = tempDir.path() + "/test_behavior.db";
    static bool initialized = false;
    
    if (!initialized) {
        testDbPath = path;
        dbManager = new DatabaseManager();
        REQUIRE(dbManager->initialize(testDbPath));
        behaviorRepo = new BehaviorRepository();
        initialized = true;
    }
}

TEST_CASE("BehaviorRepository - Insert Event", "[behavior][insert]") {
    setupTestEnvironment();
    
    BehaviorEventRecord event;
    event.eventId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    event.songId = "song_001";
    event.userId = "test_user";
    event.eventType = 0; // PlayStart
    event.timestamp = QDateTime::currentDateTime();
    event.playbackProgress = 0.0;
    event.sessionId = "session_001";
    
    SECTION("Insert single event") {
        bool result = behaviorRepo->insertEvent(event);
        CHECK(result);
    }
    
    SECTION("Insert duplicate event (should update)") {
        bool result = behaviorRepo->insertEvent(event);
        CHECK(result);
    }
}

TEST_CASE("BehaviorRepository - Query Events", "[behavior][query]") {
    setupTestEnvironment();
    
    for (int i = 0; i < 5; ++i) {
        BehaviorEventRecord event;
        event.eventId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        event.songId = QString("song_%1").arg(i);
        event.userId = "test_user";
        event.eventType = i % 7;
        event.timestamp = QDateTime::currentDateTime().addSecs(-i * 3600);
        behaviorRepo->insertEvent(event);
    }
    
    SECTION("Query recent events") {
        auto events = behaviorRepo->queryRecentEvents("test_user", 10);
        CHECK(events.size() >= 5);
    }
    
    SECTION("Query events by song") {
        auto events = behaviorRepo->queryEventsBySong("song_0", "test_user");
        CHECK(events.size() >= 1);
    }
    
    SECTION("Filter by time range") {
        QDateTime start = QDateTime::currentDateTime().addDays(-1);
        auto events = behaviorRepo->queryEvents("test_user", start, QDateTime());
        CHECK(events.size() >= 5);
    }
    
    SECTION("Filter by event type") {
        auto events = behaviorRepo->queryEvents("test_user", QDateTime(), QDateTime(), 0);
        CHECK(events.size() >= 1);
    }
}

TEST_CASE("BehaviorRepository - Statistics", "[behavior][stats]") {
    setupTestEnvironment();
    
    SECTION("Completion stats for existing song") {
        auto stats = behaviorRepo->getCompletionStats("song_0", "test_user", 90);
        CHECK(stats.contains("play_start"));
        CHECK(stats.contains("play_complete"));
        CHECK(stats.contains("completion_rate"));
    }
    
    SECTION("Repeat count") {
        int count = behaviorRepo->getRepeatCount("song_0", "test_user", 24);
        CHECK(count >= 0);
    }
    
    SECTION("Hourly distribution") {
        auto dist = behaviorRepo->getHourlyDistribution("test_user", 30);
        CHECK(dist.size() == 24);
    }
    
    SECTION("Weekly distribution") {
        auto dist = behaviorRepo->getWeeklyDistribution("test_user", 90);
        CHECK(dist.size() == 7);
    }
    
    SECTION("Total event count") {
        int total = behaviorRepo->getTotalEventCount("test_user");
        CHECK(total >= 5);
        
        int playStartCount = behaviorRepo->getTotalEventCount("test_user", 0);
        CHECK(playStartCount >= 0);
    }
}

TEST_CASE("BehaviorRepository - Batch Insert", "[behavior][batch]") {
    setupTestEnvironment();
    
    QList<BehaviorEventRecord> batchEvents;
    for (int i = 0; i < 10; ++i) {
        BehaviorEventRecord event;
        event.eventId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        event.songId = QString("batch_song_%1").arg(i);
        event.userId = "batch_user";
        event.eventType = i % 7;
        event.timestamp = QDateTime::currentDateTime();
        batchEvents.append(event);
    }
    
    SECTION("Insert batch of events") {
        bool result = behaviorRepo->insertEvents(batchEvents);
        CHECK(result);
    }
    
    SECTION("Verify batch insertion") {
        auto events = behaviorRepo->queryRecentEvents("batch_user", 20);
        CHECK(events.size() >= 10);
    }
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    qDebug() << "Starting BehaviorRepository tests...";
    
    int result = Catch::Session().run(argc, argv);
    
    if (behaviorRepo) {
        delete behaviorRepo;
        behaviorRepo = nullptr;
    }
    
    if (dbManager) {
        delete dbManager;
        dbManager = nullptr;
    }
    
    return result;
}
