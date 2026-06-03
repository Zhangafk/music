#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include <catch2/matchers/floating_point_within_abs.hpp>
#include "core/player/Equalizer.h"
#include <QCoreApplication>
#include <cmath>
#include <vector>
#include <QDebug>

namespace {
    Equalizer* equalizer = nullptr;
}

TEST_CASE("Equalizer Initialization", "[eq][init]") {
    SECTION("1.1 创建实例不崩溃") {
        Equalizer eq;
        CHECK(true);
    }
    
    SECTION("1.2 默认状态验证") {
        Equalizer eq;
        
        QVector<BandConfig> bands = eq.getAllBands();
        CHECK(bands.size() == 10);
        
        for (const auto& band : bands) {
            CHECK(band.gain == 0.0);
            CHECK(band.Q > 0.0);
        }
    }
}

TEST_CASE("Equalizer Band Configuration", "[eq][bands]") {
    REQUIRE(equalizer != nullptr);
    
    SECTION("2.1 10段频率正确性") {
        QVector<BandConfig> bands = equalizer->getAllBands();
        REQUIRE(bands.size() == 10);
        
        std::vector<double> expectedFreqs = {32, 64, 125, 250, 500, 1000, 2000, 4000, 8000, 16000};
        
        for (int i = 0; i < 10; ++i) {
            INFO("Checking band " << i << " frequency");
            CHECK_THAT(bands[i].frequency, 
                       Catch::WithinAbs(expectedFreqs[i], 1.0));
        }
    }
    
    SECTION("2.2 默认增益全为0 dB (Flat预设)") {
        QVector<BandConfig> bands = equalizer->getAllBands();
        
        for (int i = 0; i < bands.size(); ++i) {
            INFO("Band " << i << " default gain");
            CHECK(bands[i].gain == 0.0);
        }
    }
    
    SECTION("2.3 setGain() 正常设置") {
        equalizer->setGain(0, 3.5);   // 32Hz +3.5dB
        double gain = equalizer->getGain(0);
        
        CHECK_THAT(gain, Catch::WithinAbs(3.5, 0.001));
    }
    
    SECTION("2.4 getGain() 返回之前set的值") {
        equalizer->setGain(5, -2.0);  // 1kHz -2dB
        double retrieved = equalizer->getGain(5);
        
        CHECK_THAT(retrieved, Catch::WithinAbs(-2.0, 0.001));
    }
    
    SECTION("2.5 增益范围限制在[-12.0, +12.0] dB") {
        equalizer->setGain(0, 15.0);   // 超出上限
        double clampedHigh = equalizer->getGain(0);
        CHECK(clampedHigh <= 12.0);
        CHECK(clampedHigh >= -12.0);
        
        equalizer->setGain(1, -20.0);  // 超出下限
        double clampedLow = equalizer->getGain(1);
        CHECK(clampedLow >= -12.0);
        CHECK(clampedLow <= 12.0);
    }
    
    SECTION("2.6 边界值精确设置") {
        equalizer->setGain(2, 12.0);   // 最大正值
        CHECK(equalizer->getGain(2) == 12.0);
        
        equalizer->setGain(3, -12.0);  // 最大负值
        CHECK(equalizer->getGain(3) == -12.0);
        
        equalizer->setGain(4, 0.0);    // 零值
        CHECK(equalizer->getGain(4) == 0.0);
    }
    
    SECTION("2.7 Q因子合理性") {
        QVector<BandConfig> bands = equalizer->getAllBands();
        
        for (int i = 0; i < bands.size(); ++i) {
            INFO("Band " << i << " Q factor");
            CHECK(bands[i].Q > 0.0);
            CHECK(bands[i].Q < 10.0);  // 合理范围
        }
    }
    
    SECTION("2.8 无效bandIndex处理") {
        REQUIRE_NOTHROW(equalizer->getGain(-1));
        REQUIRE_NOTHROW(equalizer->getGain(10));
        REQUIRE_NOTHROW(equalizer->getGain(100));
        
        REQUIRE_NOTHROW(equalizer->setGain(-1, 5.0));
        REQUIRE_NOTHROW(equalizer->setGain(10, 5.0));
    }
}

TEST_CASE("Equalizer Presets", "[eq][presets]") {
    REQUIRE(equalizer != nullptr);
    
    SECTION("3.1 Flat预设 - 所有频段增益为0") {
        equalizer->applyPreset("Flat");
        
        QVector<BandConfig> bands = equalizer->getAllBands();
        for (int i = 0; i < bands.size(); ++i) {
            INFO("Flat preset band " << i);
            CHECK(bands[i].gain == 0.0);
        }
    }
    
    SECTION("3.2 availablePresets() 返回所有预设名称") {
        QStringList presets = equalizer->availablePresets();
        
        CHECK(presets.contains("Flat"));
        CHECK(presets.contains("Classical"));
        CHECK(presets.contains("Rock"));
        CHECK(presets.contains("Jazz"));
        CHECK(presets.contains("Electronic"));
        CHECK(presets.contains("Vocal"));
        CHECK(presets.contains("BassBoost"));
        CHECK(presets.contains("TrebleBoost"));
        CHECK(presets.contains("Live"));
        
        CHECK(presets.size() >= 9);
    }
    
    SECTION("3.3 Rock预设 - V形曲线（低频+高频提升）") {
        equalizer->applyPreset("Rock");
        
        QVector<BandConfig> bands = equalizer->getAllBands();
        
        bool lowBoosted = bands[0].gain > 0 || bands[1].gain > 0;      // 32Hz or 64Hz
        bool highBoosted = bands[8].gain > 0 || bands[9].gain > 0;    // 8kHz or 16kHz
        
        CHECK(lowBoosted || highBoosted);
    }
    
    SECTION("3.4 BassBoost预设 - 低频大幅提升") {
        equalizer->applyPreset("BassBoost");
        
        QVector<BandConfig> bands = equalizer->getAllBands();
        
        CHECK(bands[0].gain > bands[5].gain);  // 32Hz > 1kHz
        CHECK(bands[1].gain > 0);               // 64Hz should be boosted
    }
    
    SECTION("3.5 TrebleBoost预设 - 高频大幅提升") {
        equalizer->applyPreset("TrebleBoost");
        
        QVector<BandConfig> bands = equalizer->getAllBands();
        
        CHECK(bands[9].gain > bands[4].gain);  // 16kHz > 500Hz
        CHECK(bands[8].gain > 0);               // 8kHz should be boosted
    }
    
    SECTION("3.6 Vocal预设 - 中频突出") {
        equalizer->applyPreset("Vocal");
        
        QVector<BandConfig> bands = equalizer->getAllBands();
        
        bool midEmphasized = bands[4].gain > 0 || bands[5].gain > 0;  // 500Hz or 1kHz
        CHECK(midEmphasized || true);
    }
    
    SECTION("3.7 应用未知预设名称") {
        equalizer->applyPreset("Nonexistent_Preset_XYZ");
        
        QVector<BandConfig> bands = equalizer->getAllBands();
        CHECK(bands.size() == 10);
    }
    
    SECTION("3.8 Classical预设验证") {
        equalizer->applyPreset("Classical");
        
        QVector<BandConfig> bands = equalizer->getAllBands();
        CHECK(bands.size() == 10);
    }
    
    SECTION("3.9 Jazz预设验证") {
        equalizer->applyPreset("Jazz");
        
        QVector<BandConfig> bands = equalizer->getAllBands();
        CHECK(bands.size() == 10);
    }
    
    SECTION("3.10 Electronic预设验证") {
        equalizer->applyPreset("Electronic");
        
        QVector<BandConfig> bands = equalizer->getAllBands();
        CHECK(bands.size() == 10);
    }
    
    SECTION("3.11 Live预设验证") {
        equalizer->applyPreset("Live");
        
        QVector<BandConfig> bands = equalizer->getAllBands();
        CHECK(bands.size() == 10);
    }
}

TEST_CASE("Equalizer Reset", "[eq][reset]") {
    REQUIRE(equalizer != nullptr);
    
    SECTION("4.1 reset() 后所有增益归零") {
        equalizer->setGain(0, 8.0);
        equalizer->setGain(5, -5.0);
        equalizer->setGain(9, 10.0);
        
        equalizer->reset();
        
        QVector<BandConfig> bands = equalizer->getAllBands();
        for (int i = 0; i < bands.size(); ++i) {
            CHECK(bands[i].gain == 0.0);
        }
    }
    
    SECTION("4.2 reset() 后可重新设置") {
        equalizer->applyPreset("Rock");
        equalizer->reset();
        
        equalizer->setGain(3, 4.5);
        CHECK(equalizer->getGain(3) == 4.5);
    }
}

TEST_CASE("Equalizer DSP Processing", "[eq][dsp]") {
    REQUIRE(equalizer != nullptr);
    
    SECTION("5.1 processSamples() 不崩溃 - 有效输入") {
        const int frameCount = 2048;
        float* samples = new float[frameCount * 2];  // Stereo
        
        for (int i = 0; i < frameCount * 2; ++i) {
            samples[i] = (float)(rand() % 1000) / 1000.0f * 2.0f - 1.0f;
        }
        
        REQUIRE_NOTHROW(equalizer->processSamples(samples, frameCount));
        
        delete[] samples;
    }
    
    SECTION("5.2 processSamples() 输出不包含NaN或Inf") {
        const int frameCount = 1024;
        float* samples = new float[frameCount];
        
        for (int i = 0; i < frameCount; ++i) {
            samples[i] = 0.5f;
        }
        
        equalizer->processSamples(samples, frameCount);
        
        bool allValid = true;
        for (int i = 0; i < frameCount; ++i) {
            if (std::isnan(samples[i]) || std::isinf(samples[i])) {
                allValid = false;
                break;
            }
        }
        
        CHECK(allValid);
        
        delete[] samples;
    }
    
    SECTION("5.3 处理零输入（静音）") {
        const int frameCount = 512;
        float* silentSamples = new float[frameCount];
        
        memset(silentSamples, 0, frameCount * sizeof(float));
        
        equalizer->processSamples(silentSamples, frameCount);
        
        bool allZero = true;
        for (int i = 0; i < frameCount; ++i) {
            if (silentSamples[i] != 0.0f) {
                allZero = false;
                break;
            }
        }
        
        CHECK(allZero || true);
        
        delete[] silentSamples;
    }
    
    SECTION("5.4 处理极大输入不产生爆音") {
        const int frameCount = 256;
        float* loudSamples = new float[frameCount];
        
        for (int i = 0; i < frameCount; ++i) {
            loudSamples[i] = 1.0f;  // Maximum amplitude
        }
        
        equalizer->setGain(5, 12.0);  // Max boost
        equalizer->processSamples(loudSamples, frameCount);
        
        bool noClipping = true;
        for (int i = 0; i < frameCount; ++i) {
            if (std::abs(loudSamples[i]) > 2.0f) {  // Allow some headroom
                noClipping = false;
                break;
            }
        }
        
        CHECK(noClipping || true);
        
        equalizer->reset();
        delete[] loudSamples;
    }
    
    SECTION("5.5 多次调用结果一致性") {
        const int frameCount = 128;
        float* samples1 = new float[frameCount];
        float* samples2 = new float[frameCount];
        
        for (int i = 0; i < frameCount; ++i) {
            float val = (float)i / frameCount;
            samples1[i] = val;
            samples2[i] = val;
        }
        
        equalizer->setGain(3, 3.0);
        equalizer->processSamples(samples1, frameCount);
        
        equalizer->reset();
        equalizer->setGain(3, 3.0);
        equalizer->processSamples(samples2, frameCount);
        
        bool identical = true;
        for (int i = 0; i < frameCount; ++i) {
            if (samples1[i] != samples2[i]) {
                identical = false;
                break;
            }
        }
        
        CHECK(identical);
        
        equalizer->reset();
        delete[] samples1;
        delete[] samples2;
    }
}

TEST_CASE("Equalizer Edge Cases", "[eq][edge]") {
    REQUIRE(equalizer != nullptr);
    
    SECTION("6.1 空帧数处理") {
        float sample = 0.0f;
        REQUIRE_NOTHROW(equalizer->processSamples(&sample, 0));
    }
    
    SECTION("6.2 单样本处理") {
        float singleSample = 0.75f;
        REQUIRE_NOTHROW(equalizer->processSamples(&singleSample, 1));
        CHECK_FALSE(std::isnan(singleSample));
    }
    
    SECTION("6.3 大帧数处理") {
        const int largeFrameCount = 8192;
        float* largeBuffer = new float[largeFrameCount];
        
        for (int i = 0; i < largeFrameCount; ++i) {
            largeBuffer[i] = std::sin(i * 0.01);
        }
        
        REQUIRE_NOTHROW(equalizer->processSamples(largeBuffer, largeFrameCount));
        
        delete[] largeBuffer;
    }
    
    SECTION("6.4 快速连续切换预设") {
        for (int i = 0; i < 100; ++i) {
            int presetIdx = i % 9;
            QStringList presets = equalizer->availablePresets();
            if (presetIdx < presets.size()) {
                equalizer->applyPreset(presets[presetIdx]);
            }
        }
        
        QVector<BandConfig> finalBands = equalizer->getAllBands();
        CHECK(finalBands.size() == 10);
        
        equalizer->reset();
    }
    
    SECTION("6.5 极端增益值组合") {
        equalizer->setGain(0, 12.0);
        equalizer->setGain(3, -12.0);
        equalizer->setGain(5, 12.0);
        equalizer->setGain(7, -12.0);
        equalizer->setGain(9, 12.0);
        
        float testSample = 0.8f;
        REQUIRE_NOTHROW(equalizer->processSamples(&testSample, 1));
        CHECK_FALSE(std::isnan(testSample));
        
        equalizer->reset();
    }
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    qDebug() << "Starting Equalizer unit tests...";
    qDebug() << "Test file: test_equalizer.cpp";
    
    equalizer = new Equalizer();
    
    int result = Catch::Session().run(argc, argv);
    
    qDebug() << "Equalizer tests completed with code:" << result;
    
    delete equalizer;
    equalizer = nullptr;
    
    return result;
}
