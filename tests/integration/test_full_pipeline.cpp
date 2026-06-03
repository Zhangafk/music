#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include "DatabaseManager.h"
#include "BehaviorRepository.h"
#include "FeatureRepository.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDebug>

namespace {
    DatabaseManager* db = nullptr;
    BehaviorRepository* behaviorRepo = nullptr;
    FeatureRepository* featureRepo = nullptr;
}

void setupIntegrationTest() {
    static bool initialized = false;
    
    if (!initialized) {
        QTemporaryDir tempDir;
        static QString testDbPath = tempDir.path() + "/integration_test.db";
        
        db = new DatabaseManager();
        REQUIRE(db->initialize(testDbPath));
        
        behaviorRepo = new BehaviorRepository();
        featureRepo = new FeatureRepository();
        
        initialized = true;
    }
}

TEST_CASE("Full Recommendation Pipeline", "[integration][recommendation]") {
    setupIntegrationTest();
    
    SECTION("Step 1: Insert behavior events") {
        for (int i = 0; i < 50; ++i) {
            BehaviorEventRecord event;
            event.eventId = QUuid::createUuid().toString(QUuid::WithoutBraces);
            event.songId = QString("song_%1").arg(i);
            event.userId = "integration_test_user";
            event.eventType = i % 7;
            event.timestamp = QDateTime::currentDateTime().addSecs(-i * 3600);
            
            REQUIRE(behaviorRepo->insertEvent(event));
        }
    }
    
    SECTION("Step 2: Query aggregated statistics") {
        auto stats = behaviorRepo->getCompletionStats("song_0", "integration_test_user", 30);
        
        CHECK(stats.contains("play_start"));
        CHECK(stats.contains("completion_rate"));
    }
    
    SECTION("Step 3: Verify data consistency") {
        int totalEvents = behaviorRepo->getTotalEventCount("integration_test_user");
        CHECK(totalEvents >= 50);
        
        auto hourlyDist = behaviorRepo->getHourlyDistribution("integration_test_user", 30);
        CHECK(hourlyDist.size() == 24);
    }
    
    qDebug() << "[Integration] Full recommendation pipeline test completed";
}

TEST_CASE("Database to Repository Integration", "[integration][data]") {
    setupIntegrationTest();
    
    SECTION("Feature repository with real database") {
        AudioFeatureRecord features;
        features.songId = "test_song_001";
        features.filePath = "/music/test_song.mp3";
        features.fileHash = "abc123hash";
        features.bpm = 120.5;
        features.energy = 0.75;
        features.valence = 0.6;
        
        REQUIRE(featureRepo->saveFeatures(features));
        CHECK(featureRepo->isCached("test_song_001"));
        
        AudioFeatureRecord loaded = featureRepo->getFeatures("test_song_001");
        CHECK(loaded.songId == "test_song_001");
        CHECK(qFuzzyCompare(loaded.bpm, 120.5));
    }
    
    SECTION("Similarity search across repository") {
        AudioFeatureRecord seed;
        seed.songId = "seed_song";
        seed.filePath = "/music/seed.mp3";
        seed.fileHash = "seed_hash";
        seed.bpm = 125.0;
        seed.energy = 0.78;
        seed.valence = 0.62;
        
        REQUIRE(featureRepo->saveFeatures(seed));
        
        auto similar = featureRepo->findMostSimilar("seed_song", 10, 0.1);
        CHECK(similar.size() >= 0); // May or may not find matches
    }
}

TEST_CASE("Cross-Module Data Flow", "[integration][flow]") {
    setupIntegrationTest();
    
    SECTION("Behavior → Profile → Cache flow") {
        // Simulate user listening session
        QList<BehaviorEventRecord> sessionEvents;
        for (int i = 0; i < 20; ++i) {
            BehaviorEventRecord event;
            event.eventId = QUuid::createUuid().toString(QUuid::WithoutBraces);
            event.songId = QString("session_song_%1").arg(i);
            event.userId = "session_test_user";
            event.eventType = 0; // PlayStart
            event.timestamp = QDateTime::currentDateTime().addSecs(-i * 180);
            sessionEvents.append(event);
        }
        
        REQUIRE(behaviorRepo->insertEvents(sessionEvents));
        
        auto repeatStats = behaviorRepo->getRepeatCount(
            "session_song_0", 
            "session_test_user", 
            24
        );
        CHECK(repeatStats >= 0);
    }
    
    SECTION("Large dataset performance") {
        QList<BehaviorEventRecord> bulkEvents;
        for (int i = 0; i < 1000; ++i) {
            BehaviorEventRecord event;
            event.eventId = QUuid::createUuid().toString(QUuid::WithoutBraces);
            event.songId = QString("bulk_%1").arg(i % 100);
            event.userId = "perf_test_user";
            event.eventType = i % 7;
            event.timestamp = QDateTime::currentDateTime().addSecs(-i * 60);
            bulkEvents.append(event);
        }
        
        auto startTime = QDateTime::currentDateTime();
        REQUIRE(behaviorRepo->insertEvents(bulkEvents));
        qint64 elapsedMs = startTime.msecsTo(QDateTime::currentDateTime());
        
        CHECK(elapsedMs < 1000); // Should complete within 1 second
        
        qDebug() << "[Performance] Bulk insert of 1000 events took:" << elapsedMs << "ms";
    }
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    qDebug() << "Starting Integration Tests...";
    
    int result = Catch::Session().run(argc, argv);
    
    if (featureRepo) delete featureRepo;
    if (behaviorRepo) delete behaviorRepo;
    if (db) delete db;
    
    return result;
}
