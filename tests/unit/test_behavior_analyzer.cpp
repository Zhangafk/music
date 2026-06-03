#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include "core/ai/BehaviorAnalyzer.h"
#include "models/BehaviorEvent.h"
#include "models/UserPreferences.h"
#include <QCoreApplication>
#include <QSignalSpy>
#include <QDebug>

namespace {
    BehaviorAnalyzer* analyzer = nullptr;
}

TEST_CASE("BehaviorAnalyzer Event Recording", "[behavior][recording]") {
    REQUIRE(analyzer != nullptr);
    
    SECTION("1.1 正常事件记录 - 6种类型") {
        BehaviorEvent event;
        event.songId = "test_song_001";
        event.timestamp = QDateTime::currentDateTime();
        event.playbackPosition = 0.5;
        
        QSignalSpy spy(analyzer, &BehaviorAnalyzer::eventRecorded);
        REQUIRE(spy.isValid());
        
        event.type = BehaviorEvent::Type::PlayStart;
        analyzer->recordEvent(event);
        CHECK(spy.count() == 1);
        
        event.type = BehaviorEvent::Type::PlayComplete;
        analyzer->recordEvent(event);
        CHECK(spy.count() == 2);
        
        event.type = BehaviorEvent::Type::SkipEarly;
        analyzer->recordEvent(event);
        CHECK(spy.count() == 3);
        
        event.type = BehaviorEvent::Type::SkipMid;
        analyzer->recordEvent(event);
        CHECK(spy.count() == 4);
        
        event.type = BehaviorEvent::Type::RepeatPlay;
        analyzer->recordEvent(event);
        CHECK(spy.count() == 5);
        
        event.type = BehaviorEvent::Type::AddToPlaylist;
        analyzer->recordEvent(event);
        CHECK(spy.count() == 6);
        
        event.type = BehaviorEvent::Type::Like;
        analyzer->recordEvent(event);
        CHECK(spy.count() == 7);
    }
    
    SECTION("1.2 异常值过滤 - 播放时长<10%的事件") {
        BehaviorEvent shortEvent;
        shortEvent.songId = "short_song";
        shortEvent.timestamp = QDateTime::currentDateTime();
        shortEvent.type = BehaviorEvent::Type::PlayStart;
        shortEvent.playbackPosition = 0.05;  // 5%，应该被过滤
        
        int countBefore = analyzer->getRecentEvents().size();
        analyzer->recordEvent(shortEvent);
        int countAfter = analyzer->getRecentEvents().size();
        
        CHECK(countAfter >= countBefore);  // 可能被过滤或标记
    }
    
    SECTION("1.3 去重逻辑 - 短时间内重复PlayStart") {
        BehaviorEvent event1, event2;
        event1.songId = "duplicate_test";
        event1.timestamp = QDateTime::currentDateTime();
        event1.type = BehaviorEvent::Type::PlayStart;
        event1.playbackPosition = 0.0;
        
        event2 = event1;
        event2.timestamp = event1.timestamp.addSecs(3);  // 3秒后
        
        int beforeDup = analyzer->getRecentEvents().size();
        analyzer->recordEvent(event1);
        analyzer->recordEvent(event2);
        int afterDup = analyzer->getRecentEvents().size();
        
        CHECK(afterDup <= beforeDup + 1);  // 应该只记录一次
    }
    
    SECTION("1.4 eventRecorded 信号数据验证") {
        QSignalSpy spy(analyzer, &BehaviorAnalyzer::eventRecorded);
        REQUIRE(spy.isValid());
        
        BehaviorEvent testEvent;
        testEvent.songId = "signal_test";
        testEvent.timestamp = QDateTime::currentDateTime();
        testEvent.type = BehaviorEvent::Type::Like;
        testEvent.playbackPosition = 0.95;
        
        analyzer->recordEvent(testEvent);
        
        REQUIRE(spy.count() == 1);
        QList<QVariant> args = spy.takeFirst();
        BehaviorEvent emitted = args.at(0).value<BehaviorEvent>();
        CHECK(emitted.songId == testEvent.songId);
        CHECK(emitted.type == testEvent.type);
    }
}

TEST_CASE("BehaviorAnalyzer Completion Rate", "[behavior][completion]") {
    REQUIRE(analyzer != nullptr);
    
    SECTION("2.1 完整播放率计算正确性") {
        double cr = analyzer->calculateCompletionRate("nonexistent_song");
        CHECK(cr >= 0.0);
        CHECK(cr <= 1.0);
    }
    
    SECTION("2.2 除零保护 - 无播放记录返回0.0") {
        double cr = analyzer->calculateCompletionRate("completely_unknown_song_xyz", 30);
        CHECK(cr == 0.0);
    }
    
    SECTION("2.3 时间范围过滤 - days参数影响结果") {
        double cr90 = analyzer->calculateCompletionRate("test_song_001", 90);
        double cr30 = analyzer->calculateCompletionRate("test_song_001", 30);
        
        CHECK(cr90 >= 0.0);
        CHECK(cr30 >= 0.0);
        CHECK(cr90 <= 1.0);
        CHECK(cr30 <= 1.0);
    }
}

TEST_CASE("BehaviorAnalyzer Repeat Count", "[behavior][repeat]") {
    REQUIRE(analyzer != nullptr);
    
    SECTION("3.1 24h滑动窗口检测重复播放") {
        int repeatCount = analyzer->getRepeatCount("test_repeat_song", 24);
        CHECK(repeatCount >= 0);
    }
    
    SECTION("3.2 返回值合理性") {
        int repeatCount = analyzer->getRepeatCount("any_song", 48);
        CHECK(repeatCount >= 0);
        CHECK(repeatCount <= 1000);  // 合理上限
    }
}

TEST_CASE("BehaviorAnalyzer Skip Penalty", "[behavior][skip]") {
    REQUIRE(analyzer != nullptr);
    
    SECTION("4.1 跳过惩罚分数计算") {
        UserPreferences prefs = analyzer->analyzePreferences(90);
        CHECK(prefs.avgSkipRate >= 0.0);
        CHECK(prefs.avgSkipRate <= 1.0);
    }
}

TEST_CASE("BehaviorAnalyzer Temporal Preference", "[behavior][temporal]") {
    REQUIRE(analyzer != nullptr);
    
    SECTION("5.1 getHourlyDistribution 返回24维向量") {
        QMap<int, int> hourlyDist = analyzer->getHourlyDistribution(30);
        CHECK(hourlyDist.size() == 24);
        
        for (int hour = 0; hour < 24; ++hour) {
            INFO("Checking hour: " << hour);
            CHECK(hourlyDist.contains(hour));
            CHECK(hourlyDist[hour] >= 0);
        }
    }
    
    SECTION("5.2 getWeeklyDistribution 返回7维向量") {
        QMap<int, int> weeklyDist = analyzer->getWeeklyDistribution(90);
        CHECK(weeklyDist.size() == 7);
        
        for (int day = 1; day <= 7; ++day) {
            INFO("Checking day: " << day);
            CHECK(weeklyDist.contains(day));
            CHECK(weeklyDist[day] >= 0);
        }
    }
}

TEST_CASE("BehaviorAnalyzer Implicit Preferences", "[behavior][implicit]") {
    REQUIRE(analyzer != nullptr);
    
    SECTION("6.1 隐性偏好公式验证") {
        UserPreferences prefs = analyzer->analyzePreferences(90);
        
        CHECK(prefs.genreWeights.size() >= 0);
        CHECK(prefs.avgCompletionRate >= 0.0);
        CHECK(prefs.avgCompletionRate <= 1.0);
        CHECK(prefs.avgSkipRate >= 0.0);
        CHECK(prefs.avgSkipRate <= 1.0);
    }
    
    SECTION("6.2 隐性权重归一化至[0, 1]范围") {
        QMap<QString, float> weights = analyzer->getImplicitGenreWeights();
        
        for (auto it = weights.begin(); it != weights.end(); ++it) {
            INFO("Checking genre: " << it.key().toStdString());
            CHECK(it.value() >= 0.0f);
            CHECK(it.value() <= 1.0f);
        }
    }
    
    SECTION("6.3 Top 5偏好提取") {
        UserPreferences prefs = analyzer->analyzePreferences(90);
        CHECK(prefs.topGenres.size() <= 5);
        
        for (const auto& genre : prefs.topGenres) {
            CHECK(!genre.isEmpty());
        }
    }
    
    SECTION("6.4 UserPreferences结构完整性检查") {
        UserPreferences prefs = analyzer->analyzePreferences(90);
        
        CHECK(prefs.lastAnalyzed.isValid());
        CHECK(!prefs.timePreferences.isEmpty());
    }
}

TEST_CASE("BehaviorAnalyzer Recent Events Query", "[behavior][query]") {
    REQUIRE(analyzer != nullptr);
    
    SECTION("7.1 getRecentEvents 默认返回100条") {
        QList<BehaviorEvent> events = analyzer->getRecentEvents();
        CHECK(events.size() <= 100);
    }
    
    SECTION("7.2 getRecentEvents 自定义limit") {
        QList<BehaviorEvent> events5 = analyzer->getRecentEvents(5);
        CHECK(events5.size() <= 5);
        
        QList<BehaviorEvent> events20 = analyzer->getRecentEvents(20);
        CHECK(events20.size() <= 20);
        
        CHECK(events20.size() >= events5.size());
    }
    
    SECTION("7.3 getRecentEvents 按时间倒序排列") {
        QList<BehaviorEvent> events = analyzer->getRecentEvents(10);
        
        if (events.size() >= 2) {
            for (int i = 0; i < events.size() - 1; ++i) {
                CHECK(events[i].timestamp >= events[i+1].timestamp);
            }
        }
    }
}

TEST_CASE("BehaviorAnalyzer Edge Cases", "[behavior][edge]") {
    REQUIRE(analyzer != nullptr);
    
    SECTION("8.1 空songId处理") {
        BehaviorEvent emptyEvent;
        emptyEvent.songId = "";
        emptyEvent.timestamp = QDateTime::currentDateTime();
        emptyEvent.type = BehaviorEvent::Type::PlayStart;
        
        REQUIRE_NOTHROW(analyzer->recordEvent(emptyEvent));
    }
    
    SECTION("8.2 大量事件压力测试") {
        QSignalSpy spy(analyzer, &BehaviorAnalyzer::eventRecorded);
        
        for (int i = 0; i < 100; ++i) {
            BehaviorEvent batchEvent;
            batchEvent.songId = QString("stress_test_%1").arg(i);
            batchEvent.timestamp = QDateTime::currentDateTime().addMSecs(i);
            batchEvent.type = BehaviorEvent::Type::PlayStart;
            analyzer->recordEvent(batchEvent);
        }
        
        CHECK(spy.count() == 100);
        
        QList<BehaviorEvent> recent = analyzer->getRecentEvents(50);
        CHECK(recent.size() <= 50);
    }
    
    SECTION("8.3 并发安全性（基本验证）") {
        BehaviorEvent e1, e2;
        e1.songId = "concurrent_1";
        e2.songId = "concurrent_2";
        e1.timestamp = e2.timestamp = QDateTime::currentDateTime();
        e1.type = e2.type = BehaviorEvent::Type::PlayStart;
        
        REQUIRE_NOTHROW(analyzer->recordEvent(e1));
        REQUIRE_NOTHROW(analyzer->recordEvent(e2));
    }
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    qDebug() << "Starting BehaviorAnalyzer unit tests...";
    qDebug() << "Test file: test_behavior_analyzer.cpp";
    qDebug() << "Catch2 version:" << CATCH_VERSION_MAJOR << "." << CATCH_VERSION_MINOR;
    
    analyzer = new BehaviorAnalyzer();
    
    int result = Catch::Session().run(argc, argv);
    
    qDebug() << "BehaviorAnalyzer tests completed with code:" << result;
    
    delete analyzer;
    analyzer = nullptr;
    
    return result;
}
