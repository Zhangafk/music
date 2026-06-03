#include "DataManager.h"
#include "utils/FileUtils.h"
#include "utils/JsonHelper.h"
#include <QDebug>

DataManager::DataManager(QObject *parent)
    : QObject(parent)
    , m_musicLibraryPath(FileUtils::musicLibraryFilePath())
    , m_userPrefsPath(FileUtils::userPreferencesFilePath())
{
}

bool DataManager::initialize()
{
    FileUtils::ensureDirectoryExists(FileUtils::applicationDataDirectory());

    bool libLoaded = loadMusicLibrary();
    bool prefsLoaded = loadUserPreferences();

    m_initialized = libLoaded && prefsLoaded;

    if (!m_initialized) {
        qWarning() << "DataManager: 初始化时部分数据加载失败";
    }

    return m_initialized;
}

bool DataManager::isInitialized() const
{
    return m_initialized;
}

QList<MusicItem> DataManager::musicLibrary() const
{
    return m_musicLibrary;
}

void DataManager::setMusicLibrary(const QList<MusicItem> &songs)
{
    m_musicLibrary = songs;
    emit musicLibraryChanged();
}

UserPreferences DataManager::userPreferences() const
{
    return m_userPreferences;
}

void DataManager::setUserPreferences(const UserPreferences &prefs)
{
    m_userPreferences = prefs;
    emit userPreferencesChanged();
}

void DataManager::addSong(const MusicItem &song)
{
    m_musicLibrary.append(song);
    emit musicLibraryChanged();
}

void DataManager::removeSong(const QString &id)
{
    for (int i = 0; i < m_musicLibrary.size(); ++i) {
        if (m_musicLibrary[i].id() == id) {
            m_musicLibrary.removeAt(i);
            emit musicLibraryChanged();
            return;
        }
    }
}

void DataManager::updateSong(const MusicItem &song)
{
    for (auto &existing : m_musicLibrary) {
        if (existing.id() == song.id()) {
            existing = song;
            emit musicLibraryChanged();
            return;
        }
    }
}

MusicItem* DataManager::findSongById(const QString &id)
{
    for (auto &song : m_musicLibrary) {
        if (song.id() == id) {
            return &song;
        }
    }
    return nullptr;
}

void DataManager::clearMusicLibrary()
{
    if (!m_musicLibrary.isEmpty()) {
        m_musicLibrary.clear();
        emit musicLibraryChanged();
    }
}

void DataManager::updateUserPreference(const QString &genre, double weight)
{
    m_userPreferences.setGenreWeight(genre, weight);
    m_userPreferences.touchLastUpdated();
    emit userPreferencesChanged();
}

void DataManager::incrementRatingCount()
{
    m_userPreferences.incrementTotalRatings();
    emit userPreferencesChanged();
}

bool DataManager::saveMusicLibrary()
{
    auto result = JsonHelper::saveMusicLibrary(m_musicLibraryPath, m_musicLibrary);
    if (!result.success) {
        emit errorOccurred(QStringLiteral("保存音乐库失败: ") + result.errorMessage);
        return false;
    }
    return true;
}

bool DataManager::loadMusicLibrary()
{
    auto [songs, result] = JsonHelper::loadMusicLibrary(m_musicLibraryPath);
    if (!result.success) {
        emit errorOccurred(QStringLiteral("加载音乐库失败: ") + result.errorMessage);
        return false;
    }
    m_musicLibrary = songs;
    return true;
}

bool DataManager::saveUserPreferences()
{
    auto result = JsonHelper::saveUserPreferences(m_userPrefsPath, m_userPreferences);
    if (!result.success) {
        emit errorOccurred(QStringLiteral("保存用户偏好失败: ") + result.errorMessage);
        return false;
    }
    return true;
}

bool DataManager::loadUserPreferences()
{
    auto [prefs, result] = JsonHelper::loadUserPreferences(m_userPrefsPath);
    if (!result.success) {
        emit errorOccurred(QStringLiteral("加载用户偏好失败: ") + result.errorMessage);
        return false;
    }
    m_userPreferences = prefs;
    return true;
}

bool DataManager::saveAll()
{
    bool libOk = saveMusicLibrary();
    bool prefsOk = saveUserPreferences();
    return libOk && prefsOk;
}

bool DataManager::loadAll()
{
    bool libOk = loadMusicLibrary();
    bool prefsOk = loadUserPreferences();
    return libOk && prefsOk;
}
