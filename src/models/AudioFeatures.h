#ifndef AUDIOFEATURES_MODEL_H
#define AUDIOFEATURES_MODEL_H

#include <QObject>
#include <QString>
#include <QVector>
#include <array>

struct AudioFeaturesData {
    float bpm = 0.0f;
    float rhythm_regularity = 0.0f;
    float beat_strength = 0.0f;
    float key_confidence = 0.0f;
    int musical_key = 0;
    float mode = 0.0f;
    float energy = 0.0f;
    float dynamic_range = 0.0f;
    float spectral_centroid = 0.0f;
    float spectral_bandwidth = 0.0f;
    float danceability = 0.0f;
    float acousticness = 0.0f;
    float instrumentalness = 0.0f;
    float valence = 0.0f;
    float arousal = 0.0f;
    float duration_seconds = 0.0f;
    
    std::vector<float> toVector() const {
        return {bpm, rhythm_regularity, beat_strength,
                static_cast<float>(key_confidence), static_cast<float>(musical_key), mode,
                energy, dynamic_range, spectral_centroid, spectral_bandwidth,
                danceability, acousticness, instrumentalness, valence, arousal,
                duration_seconds};
    }
};

class AudioFeatures : public QObject {
    Q_OBJECT
public:
    explicit AudioFeatures(QObject *parent = nullptr);
    AudioFeatures(const AudioFeaturesData &data, QObject *parent = nullptr);
    
    Q_PROPERTY(float bpm READ bpm WRITE setBpm NOTIFY bpmChanged)
    Q_PROPERTY(float energy READ energy WRITE setEnergy NOTIFY energyChanged)
    Q_PROPERTY(float valence READ valence WRITE setValence NOTIFY valenceChanged)
    Q_PROPERTY(float danceability READ danceability CONSTANT)
    
    float bpm() const;
    void setBpm(float value);
    float energy() const;
    void setEnergy(float value);
    float valence() const;
    void setValence(float value);
    float danceability() const;
    
    AudioFeaturesData toData() const;
    void fromData(const AudioFeaturesData &data);

signals:
    void bpmChanged();
    void energyChanged();
    void valenceChanged();

private:
    AudioFeaturesData m_data;
};

#endif
