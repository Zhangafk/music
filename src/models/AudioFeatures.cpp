#include "AudioFeatures.h"

AudioFeatures::AudioFeatures(QObject *parent) : QObject(parent) {}
AudioFeatures::AudioFeatures(const AudioFeaturesData &data, QObject *parent) 
    : QObject(parent), m_data(data) {}

float AudioFeatures::bpm() const { return m_data.bpm; }
void AudioFeatures::setBpm(float v) { if (m_data.bpm != v) { m_data.bpm = v; emit bpmChanged(); } }
float AudioFeatures::energy() const { return m_data.energy; }
void AudioFeatures::setEnergy(float v) { if (m_data.energy != v) { m_data.energy = v; emit energyChanged(); } }
float AudioFeatures::valence() const { return m_data.valence; }
void AudioFeatures::setValence(float v) { if (m_data.valence != v) { m_data.valence = v; emit valenceChanged(); } }
float AudioFeatures::danceability() const { return m_data.danceability; }

AudioFeaturesData AudioFeatures::toData() const { return m_data; }
void AudioFeatures::fromData(const AudioFeaturesData &data) { m_data = data; }
