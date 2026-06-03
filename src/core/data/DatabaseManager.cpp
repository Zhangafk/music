#include "DatabaseManager.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QFile>
#include <QDir>
#include <QDebug>

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent), m_db(nullptr) {
}

DatabaseManager::~DatabaseManager() {
    if (m_db) {
        if (m_db->isOpen()) m_db->close();
        QSqlDatabase::removeDatabase("melodymind");
        delete m_db;
    }
}

bool DatabaseManager::initialize(const QString &dbPath) {
    QString path = dbPath.isEmpty() ? "data/melodymind.db" : dbPath;
    
    QDir().mkpath(QFileInfo(path).absolutePath());
    
    if (m_db && m_db->isOpen()) return true;
    
    m_db = new QSqlDatabase(QSqlDatabase::addDatabase("QSQLITE", "melodymind"));
    m_db->setDatabaseName(path);
    
    if (!m_db->open()) {
        qWarning() << "[DatabaseManager] Failed to open database:" << m_db->lastError().text();
        emit errorOccurred(m_db->lastError().text());
        return false;
    }
    
    if (!configureWALMode()) {
        qWarning() << "[DatabaseManager] WAL mode configuration failed";
    }
    
    if (!executeMigration()) {
        qWarning() << "[DatabaseManager] Migration failed";
        return false;
    }
    
    qDebug() << "[DatabaseManager] Database initialized at:" << path 
             << "(Schema Version:" << schemaVersion() << ")";
    emit databaseOpened();
    return true;
}

bool DatabaseManager::isInitialized() const {
    return m_db && m_db->isOpen();
}

QString DatabaseManager::databasePath() const {
    return m_db ? m_db->databaseName() : "";
}

int DatabaseManager::schemaVersion() const {
    if (!m_db || !m_db->isOpen()) return 0;
    
    QSqlQuery query(*m_db);
    query.exec("PRAGMA user_version");
    if (query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

bool DatabaseManager::configureWALMode() {
    QList<QPair<QString, QString>> pragmas = {
        {"journal_mode", "WAL"},
        {"synchronous", "NORMAL"},
        {"cache_size", "-64000"},
        {"temp_store", "MEMORY"},
        {"mmap_size", "268435456"}
    };
    
    for (const auto &pragma : pragmas) {
        QSqlQuery query(*m_db);
        QString sql = QString("PRAGMA %1 = %2").arg(pragma.first, pragma.second);
        if (!query.exec(sql)) {
            qWarning() << "[DatabaseManager] PRAGMA" << pragma.first << "failed:" 
                       << query.lastError().text();
        }
    }
    return true;
}

bool DatabaseManager::executeMigration() {
    int currentVersion = schemaVersion();
    int targetVersion = 1;
    
    if (currentVersion >= targetVersion) {
        qDebug() << "[DatabaseManager] Schema up to date (version" << currentVersion << ")";
        return true;
    }
    
    qDebug() << "[DatabaseManager] Migrating from version" << currentVersion 
             << "to" << targetVersion;
    
    if (!createTables() || !createIndexes()) {
        return false;
    }
    
    QSqlQuery query(*m_db);
    if (!query.exec(QString("PRAGMA user_version = %1").arg(targetVersion))) {
        qWarning() << "[DatabaseManager] Failed to set schema version:" 
                   << query.lastError().text();
        return false;
    }
    
    emit migrationCompleted(true);
    return true;
}

bool DatabaseManager::backup(const QString &backupPath) {
    if (!m_db || !m_db->isOpen()) {
        emit errorOccurred("Database not initialized");
        return false;
    }
    
    QFile dbFile(m_db->databaseName());
    if (!dbFile.exists()) {
        emit errorOccurred("Source database file not found");
        return false;
    }
    
    if (dbFile.copy(backupPath)) {
        qDebug() << "[DatabaseManager] Backup created at:" << backupPath;
        return true;
    } else {
        emit errorOccurred("Failed to create backup: " + backupPath);
        return false;
    }
}

bool DatabaseManager::restore(const QString &backupPath) {
    if (!QFile::exists(backupPath)) {
        emit errorOccurred("Backup file not found: " + backupPath);
        return false;
    }
    
    if (m_db && m_db->isOpen()) {
        m_db->close();
    }
    
    QString currentDbPath = m_db ? m_db->databaseName() : "data/melodymind.db";
    
    if (QFile::exists(currentDbPath)) {
        QFile::remove(currentDbPath);
    }
    
    if (QFile::copy(backupPath, currentDbPath)) {
        qDebug() << "[DatabaseManager] Restored from backup:" << backupPath;
        return initialize(currentDbPath);
    } else {
        emit errorOccurred("Failed to restore backup");
        return false;
    }
}

QStringList DatabaseManager::getSchemaSQL() {
    return QStringList()
        << R"(
CREATE TABLE IF NOT EXISTS playback_history (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    song_id TEXT NOT NULL,
    user_id TEXT DEFAULT 'default',
    profile_id TEXT,
    started_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    ended_at DATETIME,
    playback_duration_sec REAL DEFAULT 0.0,
    completion_percent REAL DEFAULT 0.0,
    source TEXT DEFAULT 'library',
    FOREIGN KEY (song_id) REFERENCES audio_features(song_id)
))"
        << R"(
CREATE TABLE IF NOT EXISTS user_behavior (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    event_id TEXT UNIQUE NOT NULL,
    song_id TEXT NOT NULL,
    user_id TEXT DEFAULT 'default',
    event_type INTEGER NOT NULL CHECK(event_type BETWEEN 0 AND 6),
    timestamp DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    playback_progress REAL DEFAULT 0.0,
    session_id TEXT,
    metadata TEXT
))"
        << R"(
CREATE TABLE IF NOT EXISTS audio_features (
    song_id TEXT PRIMARY KEY,
    file_path TEXT NOT NULL UNIQUE,
    file_hash TEXT NOT NULL,
    extracted_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    file_modified_at DATETIME,
    duration_seconds REAL,
    bpm REAL,
    rhythm_regularity REAL,
    beat_strength REAL,
    key_confidence REAL,
    musical_key INTEGER CHECK(musical_key BETWEEN 0 AND 11),
    mode REAL,
    energy REAL,
    dynamic_range REAL,
    spectral_centroid REAL,
    spectral_bandwidth REAL,
    spectral_band_0 REAL,
    spectral_band_1 REAL,
    spectral_band_2 REAL,
    spectral_band_3 REAL,
    spectral_band_4 REAL,
    spectral_band_5 REAL,
    spectral_band_6 REAL,
    spectral_band_7 REAL,
    danceability REAL,
    acousticness REAL,
    instrumentalness REAL,
    valence REAL,
    arousal REAL,
    mfcc_0 REAL, mfcc_1 REAL, mfcc_2 REAL, mfcc_3 REAL,
    mfcc_4 REAL, mfcc_5 REAL, mfcc_6 REAL, mfcc_7 REAL,
    mfcc_8 REAL, mfcc_9 REAL, mfcc_10 REAL, mfcc_11 REAL, mfcc_12 REAL
))"
        << R"(
CREATE TABLE IF NOT EXISTS user_profiles (
    profile_id TEXT PRIMARY KEY,
    name TEXT NOT NULL,
    icon TEXT DEFAULT '🎵',
    color_hex TEXT DEFAULT '#4A90E9',
    strategy_type INTEGER DEFAULT 0 CHECK(strategy_type BETWEEN 0 AND 7),
    is_system_preset INTEGER DEFAULT 0,
    is_active INTEGER DEFAULT 0,
    params_json TEXT,
    trigger_rules_json TEXT,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP
))"
        << R"(
CREATE TABLE IF NOT EXISTS recommendations_cache (
    cache_key TEXT PRIMARY KEY,
    user_id TEXT NOT NULL,
    profile_id TEXT,
    algorithm_type TEXT,
    data_json TEXT NOT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    expires_at DATETIME NOT NULL,
    hit_count INTEGER DEFAULT 0
))"
        << R"(
CREATE TABLE IF NOT EXISTS lyrics_cache (
    song_id TEXT PRIMARY KEY,
    lyrics_text TEXT NOT NULL,
    source_file_path TEXT,
    encoding TEXT DEFAULT 'UTF-8',
    language TEXT,
    offset_ms INTEGER DEFAULT 0,
    cached_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP
))"
        << R"(
CREATE TABLE IF NOT EXISTS analytics_events (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    event_type TEXT NOT NULL,
    category TEXT,
    data_json TEXT,
    timestamp DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    session_id TEXT,
    user_id TEXT DEFAULT 'default'
))"
        << R"(
CREATE TABLE IF NOT EXISTS schema_migrations (
    version INTEGER PRIMARY KEY,
    applied_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    description TEXT
))";
}

QStringList DatabaseManager::getIndexSQL() {
    return QStringList()
        << "CREATE INDEX IF NOT EXISTS idx_playback_song_user ON playback_history(song_id, user_id)"
        << "CREATE INDEX IF NOT EXISTS idx_playback_time ON playback_history(started_at DESC)"
        << "CREATE INDEX IF NOT EXISTS idx_playback_profile ON playback_history(profile_id)"
        << "CREATE INDEX IF NOT EXISTS idx_behavior_event_type ON user_behavior(event_type)"
        << "CREATE INDEX IF NOT EXISTS idx_behavior_timestamp ON user_behavior(timestamp DESC)"
        << "CREATE INDEX IF NOT EXISTS idx_behavior_song_user ON user_behavior(song_id, user_id)"
        << "CREATE INDEX IF NOT EXISTS idx_behavior_session ON user_behavior(session_id)"
        << "CREATE INDEX IF NOT EXISTS idx_features_bpm ON audio_features(bpm)"
        << "CREATE INDEX IF NOT EXISTS idx_features_energy ON audio_features(energy)"
        << "CREATE INDEX IF NOT EXISTS idx_features_valence ON audio_features(valence)"
        << "CREATE INDEX IF NOT EXISTS idx_features_extracted ON audio_features(extracted_at DESC)"
        << "CREATE INDEX IF NOT EXISTS idx_profiles_active ON user_profiles(is_active)"
        << "CREATE INDEX IF NOT EXISTS idx_profiles_strategy ON user_profiles(strategy_type)"
        << "CREATE INDEX IF NOT EXISTS idx_cache_expires ON recommendations_cache(expires_at)"
        << "CREATE INDEX IF NOT EXISTS idx_cache_user ON recommendations_cache(user_id, profile_id)"
        << "CREATE INDEX IF NOT EXISTS idx_lyrics_song ON lyrics_cache(song_id)"
        << "CREATE INDEX IF NOT EXISTS idx_analytics_time ON analytics_events(timestamp DESC)"
        << "CREATE INDEX IF NOT EXISTS idx_analytics_type ON analytics_events(event_type)";
}

bool DatabaseManager::createTables() {
    auto sqls = getSchemaSQL();
    
    for (const auto &sql : sqls) {
        QSqlQuery query(*m_db);
        if (!query.exec(sql.trimmed())) {
            qWarning() << "[DatabaseManager] Table creation failed:" << query.lastError().text()
                       << "\nSQL:" << sql.left(100);
            emit errorOccurred("Table creation failed: " + query.lastError().text());
            return false;
        }
    }
    qDebug() << "[DatabaseManager] All tables created successfully (" << sqls.size() << "tables)";
    return true;
}

bool DatabaseManager::createIndexes() {
    auto indexSqls = getIndexSQL();
    int successCount = 0;
    
    for (const auto &sql : indexSqls) {
        QSqlQuery query(*m_db);
        if (!query.exec(sql)) {
            qWarning() << "[DatabaseManager] Index creation warning:" << query.lastError().text();
        } else {
            successCount++;
        }
    }
    
    qDebug() << "[DatabaseManager] Indexes created:" << successCount << "/" << indexSqls.size();
    return true;
}
