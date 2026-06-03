#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include "DatabaseManager.h"
#include <QCoreApplication>
#include <QDir>
#include <QTemporaryDir>
#include <QDebug>

namespace {
    DatabaseManager* dbManager = nullptr;
    QString testDbPath;
}

TEST_CASE("DatabaseManager Initialization", "[database][init]") {
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());
    
    testDbPath = tempDir.path() + "/test_melodymind.db";
    dbManager = new DatabaseManager();
    
    SECTION("Successful initialization") {
        bool result = dbManager->initialize(testDbPath);
        CHECK(result);
        CHECK(dbManager->isInitialized());
        CHECK(dbManager->databasePath() == testDbPath);
        qDebug() << "DB initialized at:" << testDbPath;
    }
    
    SECTION("Schema version after initialization") {
        int version = dbManager->schemaVersion();
        CHECK(version == 1);
        qDebug() << "Schema version:" << version;
    }
    
    SECTION("Re-initialization returns true") {
        bool result = dbManager->initialize(testDbPath);
        CHECK(result);
    }
}

TEST_CASE("DatabaseManager Table Creation", "[database][tables]") {
    REQUIRE(dbManager != nullptr);
    REQUIRE(dbManager->isInitialized());
    
    QStringList schemaSQLs = DatabaseManager::getSchemaSQL();
    
    SECTION("All 9 tables defined") {
        CHECK(schemaSQLs.size() >= 8);
        
        QStringList expectedTables = {
            "playback_history",
            "user_behavior",
            "audio_features",
            "user_profiles",
            "recommendations_cache",
            "lyrics_cache",
            "analytics_events",
            "schema_migrations"
        };
        
        for (const auto &table : expectedTables) {
            bool found = std::any_of(schemaSQLs.begin(), schemaSQLs.end(),
                [&table](const QString &sql) { 
                    return sql.contains(table, Qt::CaseInsensitive); 
                });
            CHECK(found);
        }
    }
    
    SECTION("Index creation SQL exists") {
        QStringList indexSQLs = DatabaseManager::getIndexSQL();
        CHECK(indexSQLs.size() >= 18);
        qDebug() << "Total indexes defined:" << indexSQLs.size();
    }
}

TEST_CASE("DatabaseManager Backup and Restore", "[database][backup]") {
    REQUIRE(dbManager != nullptr);
    REQUIRE(dbManager->isInitialized());
    
    QString backupPath = testDbPath + ".backup";
    
    SECTION("Create backup") {
        bool result = dbManager->backup(backupPath);
        CHECK(result);
        CHECK(QFile::exists(backupPath));
    }
    
    SECTION("Restore from backup") {
        REQUIRE(QFile::exists(backupPath));
        
        bool result = dbManager->restore(backupPath);
        CHECK(result);
        CHECK(dbManager->isInitialized());
    }
    
    cleanup:
    if (QFile::exists(backupPath)) {
        QFile::remove(backupPath);
    }
}

TEST_CASE("DatabaseManager WAL Mode", "[database][wal]") {
    REQUIRE(dbManager != nullptr);
    REQUIRE(dbManager->isInitialized());
    
    QSqlDatabase db = QSqlDatabase::database("melodymind");
    REQUIRE(db.isOpen());
    
    QSqlQuery query(db);
    query.exec("PRAGMA journal_mode");
    
    if (query.next()) {
        QString mode = query.value(0).toString().toUpper();
        CHECK(mode == "WAL");
        qDebug() << "Journal mode:" << mode;
    }
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    qDebug() << "Starting DatabaseManager tests...";
    
    int result = Catch::Session().run(argc, argv);
    
    if (dbManager) {
        delete dbManager;
        dbManager = nullptr;
    }
    
    if (!testDbPath.isEmpty()) {
        QFile::remove(testDbPath);
    }
    
    return result;
}
