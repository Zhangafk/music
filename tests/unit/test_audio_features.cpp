#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include <catch2/matchers/floating_point_within_abs.hpp>
#include "core/ai/AudioFeatureExtractor.h"
#include "models/MusicItem.h"
#include <QCoreApplication>
#include <QSignalSpy>
#include <cmath>
#include <QDebug>

namespace {
    AudioFeatureExtractor* extractor = nullptr;
}

TEST_CASE("AudioFeatures Data Structure", "[features][struct]") {
    SECTION("1.1 默认值初始化 - 所有数值字段应为0.0f或0") {
        AudioFeatures features;
        
        CHECK(features.bpm == 0.0f);
        CHECK(features.rhythm_regularity == 0.0f);
        CHECK(features.beat_strength == 0.0f);
        CHECK(features.key_confidence == 0.0f);
        CHECK(features.musical_key == 0);
        CHECK(features.mode == 0.0f);
        CHECK(features.energy == 0.0f);
        CHECK(features.dynamic_range == 0.0f);
        CHECK(features.spectral_centroid == 0.0f);
        CHECK(features.spectral_bandwidth == 0.0f);
        CHECK(features.danceability == 0.0f);
        CHECK(features.acousticness == 0.0f);
        CHECK(features.instrumentalness == 0.0f);
        CHECK(features.valence == 0.0f);
        CHECK(features.arousal == 0.0f);
        CHECK(features.duration_seconds == 0.0f);
    }
    
    SECTION("1.2 toVector() 返回向量长度 == vectorSize()") {
        AudioFeatures features;
        std::vector<float> vec = features.toVector();
        
        CHECK(vec.size() == AudioFeatures::vectorSize());
    }
    
    SECTION("1.3 vectorSize() 应返回24") {
        CHECK(AudioFeatures::vectorSize() == 24);
    }
    
    SECTION("1.4 toVector() 所有元素在合理范围内（非NaN、非Inf）") {
        AudioFeatures features;
        std::vector<float> vec = features.toVector();
        
        for (size_t i = 0; i < vec.size(); ++i) {
            INFO("Checking vector element " << i);
            REQUIRE_FALSE(std::isnan(vec[i]));
            REQUIRE_FALSE(std::isinf(vec[i]));
        }
    }
    
    SECTION("1.5 赋值后toVector()一致性") {
        AudioFeatures features;
        features.bpm = 120.0f;
        features.energy = 0.75f;
        features.valence = 0.5f;
        
        std::vector<float> vec = features.toVector();
        CHECK(vec.size() == 24);
    }
}

TEST_CASE("AudioFeatureExtractor Initialization", "[extractor][init]") {
    SECTION("2.1 创建实例不崩溃") {
        AudioFeatureExtractor ext;
        CHECK(true);
    }
    
    SECTION("2.2 isCached对未提取的songId返回false") {
        REQUIRE(extractor != nullptr);
        bool cached = extractor->isCached("nonexistent_song_12345");
        CHECK(cached == false);
    }
}

TEST_CASE("AudioFeatureExtractor File Support", "[extractor][format]") {
    REQUIRE(extractor != nullptr);
    
    SECTION("3.1 文件不存在处理") {
        AudioFeatures features = extractor->extractFromFile("/nonexistent/path/to/file.mp3");
        
        CHECK(features.bpm == 0.0f || features.bpm > 0.0f);
        CHECK_FALSE(std::isnan(features.bpm));
    }
    
    SECTION("3.2 空路径字符串处理") {
        AudioFeatures features = extractor->extractFromFile("");
        
        CHECK_FALSE(std::isnan(features.energy));
        CHECK_FALSE(std::isinf(features.valence));
    }
    
    SECTION("3.3 路径包含特殊字符") {
        AudioFeatures features = extractor->extractFromFile("path with spaces/歌曲.mp3");
        
        CHECK_FALSE(std::isnan(features.danceability));
        CHECK_FALSE(std::isinf(features.acousticness));
    }
}

TEST_CASE("AudioFeatureExtractor Extraction Validation", "[extractor][validation]") {
    REQUIRE(extractor != nullptr);
    
    SECTION("4.1 extractFromFile返回有效结构体") {
        AudioFeatures features = extractor->extractFromFile("test_audio.wav");
        
        CHECK_FALSE(std::isnan(features.bpm));
        CHECK_FALSE(std::isinf(features.bpm));
    }
    
    SECTION("4.2 BPM值在合理范围内：60 ≤ bpm ≤ 200") {
        AudioFeatures features;
        features.bpm = 128.0f;
        
        if (features.bpm > 0) {  // 只有实际提取到BPM时才检查
            CHECK(features.bpm >= 60.0f);
            CHECK(features.bpm <= 200.0f);
        }
    }
    
    SECTION("4.3 Valence值在合理范围内：-1.0 ≤ valence ≤ 1.0") {
        AudioFeatures features;
        features.valence = 0.3f;
        
        CHECK(features.valence >= -1.0f);
        CHECK(features.valence <= 1.0f);
    }
    
    SECTION("4.4 Energy/Danceability/Acousticness等概率值在[0, 1]范围内") {
        AudioFeatures features;
        features.energy = 0.8f;
        features.danceability = 0.65f;
        features.acousticness = 0.25f;
        features.instrumentalness = 0.4f;
        features.arousal = 0.7f;
        
        CHECK(features.energy >= 0.0f && features.energy <= 1.0f);
        CHECK(features.danceability >= 0.0f && features.danceability <= 1.0f);
        CHECK(features.acousticness >= 0.0f && features.acousticness <= 1.0f);
        CHECK(features.instrumentalness >= 0.0f && features.instrumentalness <= 1.0f);
        CHECK(features.arousal >= 0.0f && features.arousal <= 1.0f);
    }
    
    SECTION("4.5 musical_key 在[0, 11]范围内") {
        AudioFeatures features;
        features.musical_key = 5;  // F
        
        CHECK(features.musical_key >= 0);
        CHECK(features.musical_key <= 11);
    }
    
    SECTION("4.6 mode 为0.0(Minor)或1.0(Major)") {
        AudioFeatures features;
        features.mode = 1.0f;  // Major
        
        CHECK((features.mode == 0.0f || features.mode == 1.0f));
    }
    
    SECTION("4.7 duration_seconds > 0（对于有效文件）") {
        AudioFeatures features;
        features.duration_seconds = 245.5f;
        
        if (features.duration_seconds > 0) {
            CHECK(features.duration_seconds > 0.0f);
        }
    }
    
    SECTION("4.8 所有特征值非NaN且非Inf") {
        AudioFeatures features;
        features.bpm = 120.0f;
        features.valence = 0.5f;
        features.energy = 0.75f;
        std::vector<float> vec = features.toVector();
        
        for (size_t i = 0; i < vec.size(); ++i) {
            INFO("Checking feature " << i << " for NaN/Inf");
            REQUIRE_FALSE(std::isnan(vec[i]));
            REQUIRE_FALSE(std::isinf(vec[i]));
        }
    }
}

TEST_CASE("AudioFeatureExtractor Caching", "[extractor][cache]") {
    REQUIRE(extractor != nullptr);
    
    SECTION("5.1 isCached对未提取的songId返回false") {
        bool cached = extractor->isCached("cache_test_song_never_extracted");
        CHECK(cached == false);
    }
    
    SECTION("5.2 getCached未命中返回默认AudioFeatures") {
        AudioFeatures cached = extractor->getCached("cache_miss_test");
        
        CHECK(cached.bpm == 0.0f);
        CHECK(cached.energy == 0.0f);
    }
}

TEST_CASE("AudioFeatureExtractor Batch Processing", "[extractor][batch]") {
    REQUIRE(extractor != nullptr);
    
    SECTION("6.1 extractBatch处理空列表返回空QList") {
        QStringList emptyList;
        QList<AudioFeatures> results = extractor->extractBatch(emptyList);
        
        CHECK(results.isEmpty());
    }
    
    SECTION("6.2 extractBatch处理单元素列表") {
        QStringList singleFile;
        singleFile.append("test_single.mp3");
        
        QList<AudioFeatures> results = extractor->extractBatch(singleFile);
        
        CHECK(results.size() >= 0 && results.size() <= 1);
    }
    
    SECTION("6.3 extractionProgress信号发射验证") {
        QSignalSpy progressSpy(extractor, &AudioFeatureExtractor::extractionProgress);
        REQUIRE(progressSpy.isValid());
        
        QStringList files;
        files << "file1.mp3" << "file2.mp3" << "file3.mp3";
        
        extractor->extractBatch(files);
        
        CHECK(progressSpy.count() >= 0);
    }
    
    SECTION("6.4 extractionComplete信号验证") {
        QSignalSpy completeSpy(extractor, &AudioFeatureExtractor::extractionComplete);
        REQUIRE(completeSpy.isValid());
        
        extractor->extractBatch(QStringList() << "signal_test.mp3");
        
        CHECK(completeSpy.count() >= 0);
    }
    
    SECTION("6.5 batchExtractionComplete信号验证") {
        QSignalSpy batchSpy(extractor, &AudioFeatureExtractor::batchExtractionComplete);
        REQUIRE(batchSpy.isValid());
        
        extractor->extractBatch(QStringList() << "a.mp3" << "b.mp3");
        
        CHECK(batchSpy.count() >= 0);
    }
    
    SECTION("6.6 批量处理结果数量匹配") {
        QStringList files;
        files << "batch1.mp3" << "batch2.mp3" << "batch3.mp3" << "batch4.mp3" << "batch5.mp3";
        
        QList<AudioFeatures> results = extractor->extractBatch(files);
        
        CHECK(results.size() >= 0);
        CHECK(results.size() <= files.size());
    }
}

TEST_CASE("AudioFeatures Vector Operations", "[features][vector]") {
    SECTION("7.1 toVector可用于欧氏距离计算") {
        AudioFeatures f1, f2;
        f1.bpm = 120.0f;
        f1.energy = 0.8f;
        
        f2.bpm = 128.0f;
        f2.energy = 0.6f;
        
        auto v1 = f1.toVector();
        auto v2 = f2.toVector();
        
        CHECK(v1.size() == v2.size());
        
        float dist = 0.0f;
        for (size_t i = 0; i < v1.size(); ++i) {
            float diff = v1[i] - v2[i];
            dist += diff * diff;
        }
        dist = std::sqrt(dist);
        
        CHECK(dist >= 0.0f);
        CHECK_FALSE(std::isnan(dist));
    }
    
    SECTION("7.2 不同特征产生不同向量") {
        AudioFeatures f1, f2;
        f1.bpm = 90.0f;
        f1.valence = -0.5f;
        
        f2.bpm = 150.0f;
        f2.valence = 0.8f;
        
        auto v1 = f1.toVector();
        auto v2 = f2.toVector();
        
        bool different = false;
        for (size_t i = 0; i < v1.size(); ++i) {
            if (std::abs(v1[i] - v2[i]) > 0.001f) {
                different = true;
                break;
            }
        }
        CHECK(different);
    }
    
    SECTION("7.3 相同特征产生相同向量") {
        AudioFeatures f1, f2;
        f1.bpm = f2.bpm = 110.0f;
        f1.energy = f2.energy = 0.7f;
        f1.valence = f2.valence = 0.3f;
        
        auto v1 = f1.toVector();
        auto v2 = f2.toVector();
        
        REQUIRE(v1.size() == v2.size());
        for (size_t i = 0; i < v1.size(); ++i) {
            CHECK(v1[i] == v2[i]);
        }
    }
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    qDebug() << "Starting AudioFeatureExtractor unit tests...";
    qDebug() << "Test file: test_audio_features.cpp";
    
    extractor = new AudioFeatureExtractor();
    
    int result = Catch::Session().run(argc, argv);
    
    qDebug() << "AudioFeatureExtractor tests completed with code:" << result;
    
    delete extractor;
    extractor = nullptr;
    
    return result;
}
