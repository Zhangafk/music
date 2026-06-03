#include "Equalizer.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

BiquadFilter::BiquadFilter() {
    reset();
}

void BiquadFilter::setPeakingEQ(double sampleRate, double freq, double gainDB, double Q) {
    double A = std::pow(10.0, gainDB / 40.0);
    double w0 = 2.0 * M_PI * freq / sampleRate;
    double cosw0 = std::cos(w0);
    double sinw0 = std::sin(w0);
    double alpha = sinw0 / (2.0 * Q);
    
    double b0 = 1.0 + alpha * A;
    double b1 = -2.0 * cosw0;
    double b2 = 1.0 - alpha * A;
    double a0 = 1.0 + alpha / A;
    double a1 = -2.0 * cosw0;
    double a2 = 1.0 - alpha / A;
    
    m_coeff.b0 = b0 / a0;
    m_coeff.b1 = b1 / a0;
    m_coeff.b2 = b2 / a0;
    m_coeff.a1 = a1 / a0;
    m_coeff.a2 = a2 / a0;
}

void BiquadFilter::setLowShelf(double sampleRate, double freq, double gainDB, double Q) {
    double A = std::pow(10.0, gainDB / 40.0);
    double w0 = 2.0 * M_PI * freq / sampleRate;
    double cosw0 = std::cos(w0);
    double sinw0 = std::sin(w0);
    double alpha = sinw0 / (2.0 * Q);
    double sqrtA = std::sqrt(A);
    
    double b0 = A * ((A + 1.0) + (A - 1.0) * cosw0 + 2.0 * sqrtA * alpha);
    double b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosw0);
    double b2 = A * ((A + 1.0) + (A - 1.0) * cosw0 - 2.0 * sqrtA * alpha);
    double a0 = (A + 1.0) + (A - 1.0) * cosw0 + 2.0 * sqrtA * alpha;
    double a1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosw0);
    double a2 = (A + 1.0) + (A - 1.0) * cosw0 - 2.0 * sqrtA * alpha;
    
    m_coeff.b0 = b0 / a0;
    m_coeff.b1 = b1 / a0;
    m_coeff.b2 = b2 / a0;
    m_coeff.a1 = a1 / a0;
    m_coeff.a2 = a2 / a0;
}

void BiquadFilter::setHighShelf(double sampleRate, double freq, double gainDB, double Q) {
    double A = std::pow(10.0, gainDB / 40.0);
    double w0 = 2.0 * M_PI * freq / sampleRate;
    double cosw0 = std::cos(w0);
    double sinw0 = std::sin(w0);
    double alpha = sinw0 / (2.0 * Q);
    double sqrtA = std::sqrt(A);
    
    double b0 = A * ((A + 1.0) - (A - 1.0) * cosw0 + 2.0 * sqrtA * alpha);
    double b1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cosw0);
    double b2 = A * ((A + 1.0) - (A - 1.0) * cosw0 - 2.0 * sqrtA * alpha);
    double a0 = (A + 1.0) + (A - 1.0) * cosw0 + 2.0 * sqrtA * alpha;
    double a1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosw0);
    double a2 = (A + 1.0) + (A - 1.0) * cosw0 - 2.0 * sqrtA * alpha;
    
    m_coeff.b0 = b0 / a0;
    m_coeff.b1 = b1 / a0;
    m_coeff.b2 = b2 / a0;
    m_coeff.a1 = a1 / a0;
    m_coeff.a2 = a2 / a0;
}

double BiquadFilter::process(double sample) {
    double output = m_coeff.b0 * sample + m_coeff.b1 * m_x1 + m_coeff.b2 * m_x2
                   - m_coeff.a1 * m_y1 - m_coeff.a2 * m_y2;
    
    m_x2 = m_x1;
    m_x1 = sample;
    m_y2 = m_y1;
    m_y1 = output;
    
    return output;
}

void BiquadFilter::reset() {
    m_x1 = m_x2 = 0.0;
    m_y1 = m_y2 = 0.0;
    m_coeff = {};
}

Equalizer::Equalizer(QObject *parent)
    : QObject(parent), m_sampleRate(44100.0) {
    
    for (int i = 0; i < BAND_COUNT; ++i) {
        m_bands[i].frequency = PRESET_FREQUENCIES[i];
        m_bands[i].gaindB = 0.0f;
        m_bands[i].Q = 1.414f;
        m_bands[i].enabled = true;
        
        m_filters[i] = new BiquadFilter();
    }
    
    for (int i = 0; i < 3; ++i) {
        m_stageFilters[i] = new BiquadFilter();
    }
    
    initializeDefaultPresets();
}

Equalizer::~Equalizer() {
    for (auto filter : m_filters) {
        delete filter;
    }
    for (auto filter : m_stageFilters) {
        delete filter;
    }
}

void Equalizer::initialize(double sampleRate) {
    m_sampleRate = sampleRate;
    m_initialized = true;
    
    for (int i = 0; i < BAND_COUNT; ++i) {
        recalculateFilterCoefficients(i);
    }
    
    updateStageFilters();
    
    qDebug() << "[Equalizer] Initialized with sample rate:" << sampleRate << "Hz";
}

void Equalizer::setBandGain(int bandIndex, float gaindB) {
    if (bandIndex < 0 || bandIndex >= BAND_COUNT || !m_initialized) return;
    
    float clampedGain = qBound(-12.0f, gaindB, 12.0f);
    m_bands[bandIndex].gaindB = clampedGain;
    
    recalculateFilterCoefficients(bandIndex);
    
    emit bandChanged(bandIndex, clampedGain);
}

float Equalizer::getBandGain(int bandIndex) const {
    if (bandIndex < 0 || bandIndex >= BAND_COUNT) return 0.0f;
    return m_bands[bandIndex].gaindB;
}

BandConfig Equalizer::getBandConfig(int bandIndex) const {
    if (bandIndex < 0 || bandIndex >= BAND_COUNT) return BandConfig{};
    return m_bands[bandIndex];
}

void Equalizer::setBandEnabled(int bandIndex, bool enabled) {
    if (bandIndex < 0 || bandIndex >= BAND_COUNT) return;
    
    m_bands[bandIndex].enabled = enabled;
    
    recalculateFilterCoefficients(bandIndex);
}

bool Equalizer::isBandEnabled(int bandIndex) const {
    if (bandIndex < 0 || bandIndex >= BAND_COUNT) return false;
    return m_bands[bandIndex].enabled;
}

void Equalizer::setPreGain(float gaindB) {
    m_preGain = qBound(-12.0f, gaindB, 12.0f);
    updateStageFilters();
}

float Equalizer::processSample(float sample) {
    if (!m_initialized) return sample;
    
    double output = static_cast<double>(sample);
    
    output = m_stageFilters[0]->process(output);
    
    for (int i = 0; i < BAND_COUNT; ++i) {
        if (m_bands[i].enabled && m_bands[i].gaindB != 0.0f) {
            output = m_filters[i]->process(output);
        } else if (!m_bands[i].enabled) {
            // Pass through when disabled
        }
    }
    
    output = m_stageFilters[1]->process(output); // Limiter
    output = m_stageFilters[2]->process(output); // PostGain
    
    return static_cast<float>(output);
}

void Equalizer::processBuffer(float *leftChannel, float *rightChannel, size_t frameCount) {
    if (!m_initialized || !leftChannel || frameCount == 0) return;
    
    for (size_t i = 0; i < frameCount; ++i) {
        leftChannel[i] = processSample(leftChannel[i]);
        if (rightChannel) {
            rightChannel[i] = processSample(rightChannel[i]);
        }
    }
}

void Equalizer::resetAllBands() {
    for (int i = 0; i < BAND_COUNT; ++i) {
        m_bands[i].gaindB = 0.0f;
        m_bands[i].enabled = true;
        recalculateFilterCoefficients(i);
        m_filters[i]->reset();
    }
    
    m_preGain = 0.0f;
    updateStageFilters();
    
    for (auto &filter : m_stageFilters) {
        filter->reset();
    }
}

void Equalizer::resetState() {
    for (int i = 0; i < BAND_COUNT; ++i) {
        m_filters[i]->reset();
    }
    for (auto &filter : m_stageFilters) {
        filter->reset();
    }
}

void Equalizer::loadPreset(EqPreset preset) {
    QVector<float> gains = getPresetGains(preset);
    
    for (int i = 0; i < BAND_COUNT && i < gains.size(); ++i) {
        m_bands[i].gaindB = gains[i];
        recalculateFilterCoefficients(i);
    }
    
    emit presetLoaded(getPresetName(preset));
}

void Equalizer::loadPreset(const QString &presetName) {
    bool found = false;
    
    for (int i = 0; i <= static_cast<int>(EqPreset::Live); ++i) {
        if (getPresetName(static_cast<EqPreset>(i)) == presetName) {
            loadPreset(static_cast<EqPreset>(i));
            found = true;
            break;
        }
    }
    
    if (!found && m_customPresets.contains(presetName)) {
        QVector<float> gains = m_customPresets[presetName];
        for (int i = 0; i < BAND_COUNT && i < gains.size(); ++i) {
            m_bands[i].gaindB = gains[i];
            recalculateFilterCoefficients(i);
        }
        emit presetLoaded(presetName);
        found = true;
    }
    
    if (!found) {
        qWarning() << "[Equalizer] Preset not found:" << presetName;
    }
}

void Equalizer::saveCustomPreset(const QString &name, const QVector<float> &gains) {
    if (gains.size() != BAND_COUNT) return;
    
    m_customPresets[name] = gains;
    emit presetSaved(name);
}

QStringList Equalizer::availablePresets() const {
    QStringList presets;
    for (int i = 0; i <= static_cast<int>(EqPreset::Live); ++i) {
        presets.append(getPresetName(static_cast<EqPreset>(i)));
    }
    presets.append(m_customPresets.keys());
    return presets;
}

QMap<QString, QVector<float>> Equalizer::allPresets() const {
    QMap<QString, QVector<float>> all;
    
    for (int i = 0; i <= static_cast<int>(EqPreset::Live); ++i) {
        EqPreset preset = static_cast<EqPreset>(i);
        all[getPresetName(preset)] = getPresetGains(preset);
    }
    
    for (auto it = m_customPresets.constBegin(); it != m_customPresets.constEnd(); ++it) {
        all[it.key()] = it.value();
    }
    
    return all;
}

QString Equalizer::getPresetName(EqPreset preset) {
    switch (preset) {
        case EqPreset::Flat:         return "Flat";
        case EqPreset::Classical:    return "Classical";
        case EqPreset::Pop:          return "Pop";
        case EqPreset::Rock:         return "Rock";
        case EqPreset::Jazz:         return "Jazz";
        case EqPreset::Electronic:   return "Electronic";
        case EqPreset::Vocal:        return "Vocal";
        case EqPreset::BassBoost:    return "Bass Boost";
        case EqPreset::TrebleBoost:  return "Treble Boost";
        case EqPreset::Live:         return "Live";
        default:                     return "Unknown";
    }
}

QVector<float> Equalizer::getPresetGains(EqPreset preset) {
    switch (preset) {
        case EqPreset::Flat:
            return {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
            
        case EqPreset::Classical:
            return {0, 0, 0, 0, 0, 1, 2, 3, 4, 5};
            
        case EqPreset::Pop:
            return {-1, 2, 3, 4, 1, -2, -1, 1, 2, 2};
            
        case EqPreset::Rock:
            return {5, 4, 3, 1, 0, -1, 2, 4, 5, 6};
            
        case EqPreset::Jazz:
            return {3, 2, 1, 2, -2, -1, 1, 2, 3, 3};
            
        case EqPreset::Electronic:
            return {5, 4, 2, 0, 0, 0, 1, 2, 4, 5};
            
        case EqPreset::Vocal:
            return {-2, -1, 0, 1, 2, 3, 3, 2, 1, 0};
            
        case EqPreset::BassBoost:
            return {6, 6, 4, 2, 0, 0, 0, 0, 0, 0};
            
        case EqPreset::TrebleBoost:
            return {0, 0, 0, 0, 0, 1, 3, 5, 6, 7};
            
        case EqPreset::Live:
            return {-1, 0, 1, 2, 2, 2, 2, 2, 3, 3};
            
        default:
            return {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    }
}

bool Equalizer::exportPresetsToJson(const QString &filePath) {
    QJsonObject rootObj;
    
    QJsonObject customPresetsObj;
    for (auto it = m_customPresets.constBegin(); it != m_customPresets.constEnd(); ++it) {
        QJsonArray gainsArray;
        for (float gain : it.value()) {
            gainsArray.append(gain);
        }
        customPresetsObj[it.key()] = gainsArray;
    }
    rootObj["custom_presets"] = customPresetsObj;
    rootObj["current_gains"] = [this]() {
        QJsonArray arr;
        for (int i = 0; i < BAND_COUNT; ++i) {
            arr.append(m_bands[i].gaindB);
        }
        return arr;
    }();
    rootObj["pre_gain"] = m_preGain;
    
    QJsonDocument doc(rootObj);
    QFile file(filePath);
    
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(doc.toJson());
        file.close();
        qDebug() << "[Equalizer] Presets exported to:" << filePath;
        return true;
    }
    
    return false;
}

bool Equalizer::importPresetsFromJson(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "[Equalizer] Cannot open preset file:" << filePath;
        return false;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(data, &error);
    
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "[Equalizer] Invalid JSON in preset file";
        return false;
    }
    
    QJsonObject rootObj = doc.object();
    
    if (rootObj.contains("custom_presets") && rootObj["custom_presets"].isObject()) {
        QJsonObject customs = rootObj["custom_presets"].toObject();
        for (auto it = customs.begin(); it != customs.end(); ++it) {
            QJsonArray gainsArray = it->toArray();
            QVector<float> gains;
            for (const auto &val : gainsArray) {
                gains.append(val.toDouble(0.0));
            }
            if (gains.size() == BAND_COUNT) {
                m_customPresets[it.key()] = gains;
            }
        }
    }
    
    if (rootObj.contains("current_gains") && rootObj["current_gains"].isArray()) {
        QJsonArray gainsArray = rootObj["current_gains"].toArray();
        for (int i = 0; i < BAND_COUNT && i < gainsArray.size(); ++i) {
            setBandGain(i, gainsArray[i].toDouble(0.0));
        }
    }
    
    if (rootObj.contains("pre_gain")) {
        setPreGain(rootObj["pre_gain"].toDouble(0.0));
    }
    
    qDebug() << "[Equalizer] Presets imported from:" << filePath;
    return true;
}

void Equalizer::recalculateFilterCoefficients(int bandIndex) {
    if (!m_initialized || bandIndex < 0 || bandIndex >= BAND_COUNT) return;
    
    BandConfig &config = m_bands[bandIndex];
    
    if (bandIndex == 0) {
        m_filters[bandIndex]->setLowShelf(
            m_sampleRate,
            config.frequency,
            config.gaindB,
            config.Q
        );
    } else if (bandIndex == BAND_COUNT - 1) {
        m_filters[bandIndex]->setHighShelf(
            m_sampleRate,
            config.frequency,
            config.gaindB,
            config.Q
        );
    } else {
        m_filters[bandIndex]->setPeakingEQ(
            m_sampleRate,
            config.frequency,
            config.gaindB,
            config.Q
        );
    }
}

void Equalizer::initializeDefaultPresets() {
    m_customPresets.clear();
}

void Equalizer::updateStageFilters() {
    if (!m_initialized) return;
    
    // PreGain stage (simple gain multiplier via peaking EQ with very wide bandwidth)
    m_stageFilters[0]->setPeakingEQ(m_sampleRate, 1000.0, m_preGain, 0.707);
    
    // Limiter stage (soft clip at -1dBFS)
    // Using a gentle compression curve
    m_stageFilters[1]->setPeakingEQ(m_sampleRate, 10000.0, -1.0, 10.0);
    
    // PostGain stage (compensate for overall level changes)
    m_stageFilters[2]->setPeakingEQ(m_sampleRate, 1000.0, -m_preGain * 0.1, 0.707);
}
