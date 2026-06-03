#ifndef EQUALIZER_H
#define EQUALIZER_H

#include <QObject>
#include <QMap>
#include <QVector>
#include <QString>
#include <array>
#include <cmath>

class BiquadFilter {
public:
    BiquadFilter();
    ~BiquadFilter() = default;
    
    void setPeakingEQ(double sampleRate, double freq, double gainDB, double Q);
    void setLowShelf(double sampleRate, double freq, double gainDB, double Q);
    void setHighShelf(double sampleRate, double freq, double gainDB, double Q);
    
    double process(double sample);
    void reset();
    
    struct Coefficients {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0;
        double a1 = 0.0, a2 = 0.0;
    };
    
    Coefficients getCoefficients() const { return m_coeff; }
    
private:
    Coefficients m_coeff;
    double m_x1 = 0.0, m_x2 = 0.0;
    double m_y1 = 0.0, m_y2 = 0.0;
};

struct BandConfig {
    float frequency = 1000.0f;
    float gaindB = 0.0f;
    float Q = 1.414f;
    bool enabled = true;
};

enum class EqPreset {
    Flat,
    Classical,
    Pop,
    Rock,
    Jazz,
    Electronic,
    Vocal,
    BassBoost,
    TrebleBoost,
    Live
};

class Equalizer : public QObject {
    Q_OBJECT
public:
    static constexpr int BAND_COUNT = 10;
    static constexpr float PRESET_FREQUENCIES[BAND_COUNT] = {
        32.0f, 64.0f, 125.0f, 250.0f, 500.0f,
        1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f
    };
    
    explicit Equalizer(QObject *parent = nullptr);
    ~Equalizer();
    
    void initialize(double sampleRate = 44100.0);
    
    void setBandGain(int bandIndex, float gaindB);
    float getBandGain(int bandIndex) const;
    BandConfig getBandConfig(int bandIndex) const;
    void setBandEnabled(int bandIndex, bool enabled);
    bool isBandEnabled(int bandIndex) const;
    
    void setPreGain(float gaindB);
    float getPreGain() const { return m_preGain; }
    
    void processBuffer(float *leftChannel, float *rightChannel, size_t frameCount);
    float processSample(float sample);
    
    void resetAllBands();
    void resetState();
    
    void loadPreset(EqPreset preset);
    void loadPreset(const QString &presetName);
    void saveCustomPreset(const QString &name, const QVector<float> &gains);
    QStringList availablePresets() const;
    QMap<QString, QVector<float>> allPresets() const;
    
    static QString getPresetName(EqPreset preset);
    static QVector<float> getPresetGains(EqPreset preset);
    
    bool exportPresetsToJson(const QString &filePath);
    bool importPresetsFromJson(const QString &filePath);

signals:
    void presetLoaded(const QString &name);
    void bandChanged(int bandIndex, float gain);
    void presetSaved(const QString &name);

private:
    std::array<BandConfig, BAND_COUNT> m_bands;
    std::array<BiquadFilter*, BAND_COUNT> m_filters;
    std::array<BiquadFilter*, 3> m_stageFilters; // PreGain, Limiter, PostGain
    
    QMap<QString, QVector<float>> m_customPresets;
    float m_preGain = 0.0f;
    double m_sampleRate = 44100.0;
    bool m_initialized = false;
    
    void recalculateFilterCoefficients(int bandIndex);
    void initializeDefaultPresets();
    void updateStageFilters();
};

#endif // EQUALIZER_H
