#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include "JsonStorage.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

namespace {
    JsonStorage* storage = nullptr;
}

TEST_CASE("JsonStorage Basic Operations", "[json][basic]") {
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());
    
    storage = new JsonStorage();
    QString testFile = tempDir.path() + "/test_data.json";
    
    SECTION("Save and load JSON data") {
        nlohmann::json testData;
        testData["name"] = "MelodyMind";
        testData["version"] = 2.0;
        testData["features"] = {"AI", "Music", "Player"};
        
        bool saved = storage->save(testFile, testData);
        CHECK(saved);
        CHECK(storage->exists(testFile));
        
        auto loaded = storage->load(testFile);
        CHECK(loaded.is_object());
        CHECK(loaded["name"] == "MelodyMind");
        CHECK(loaded["version"] == 2.0);
        CHECK(loaded["features"].size() == 3);
    }
    
    SECTION("Load non-existent file returns empty object") {
        auto loaded = storage->load(tempDir.path() + "/nonexistent.json");
        CHECK(loaded.is_object());
        CHECK(loaded.empty());
    }
    
    SECTION("Check file existence") {
        CHECK(!storage->exists(tempDir.path() + "/no_file.json"));
    }
}

TEST_CASE("JsonStorage Atomic Write", "[json][atomic]") {
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());
    
    storage = new JsonStorage();
    QString testFile = tempDir.path() + "/atomic_test.json";
    
    SECTION("Atomic write creates file") {
        nlohmann::json data;
        data["atomic"] = true;
        data["timestamp"] = "2026-04-29";
        
        bool result = storage->atomicWrite(testFile, data);
        CHECK(result);
        CHECK(storage->exists(testFile));
        
        auto loaded = storage->load(testFile);
        CHECK(loaded["atomic"] == true);
    }
    
    SECTION("Atomic write with QByteArray") {
        QByteArray rawData = R"({"raw": "data", "number": 42})";
        
        bool result = storage->atomicWrite(testFile, rawData);
        CHECK(result);
        
        auto loaded = storage->load(testFile);
        CHECK(loaded["raw"] == "data");
        CHECK(loaded["number"] == 42);
    }
}

TEST_CASE("JsonStorage Backup System", "[json][backup]") {
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());
    
    storage = new JsonStorage();
    QString testFile = tempDir.path() + "/backup_test.json";
    
    nlohmann::json originalData;
    originalData["version"] = 1;
    originalData["status"] = "original";
    
    REQUIRE(storage->atomicWrite(testFile, originalData));
    
    SECTION("Create backup before overwrite") {
        nlohmann::json newData;
        newData["version"] = 2;
        newData["status"] = "updated";
        
        bool result = storage->atomicWrite(testFile, newData);
        CHECK(result);
        
        QStringList backups = storage->getBackupFiles(testFile);
        CHECK(backups.size() >= 1);
        qDebug() << "Backups created:" << backups.size();
    }
    
    SECTION("Restore from backup") {
        QStringList backups = storage->getBackupFiles(testFile);
        if (!backups.empty()) {
            bool restored = storage->restoreFromBackup(testFile, 0);
            CHECK(restored);
            
            auto loaded = storage->load(testFile);
            CHECK(loaded["version"] == 1);
            CHECK(loaded["status"] == "original");
        }
    }
    
    SECTION("Get backup files list") {
        QStringList backups = storage->getBackupFiles(testFile);
        for (const auto &backup : backups) {
            qDebug() << "Found backup:" << backup;
            CHECK(QFile::exists(backup));
        }
    }
}

TEST_CASE("JsonStorage VariantMap Operations", "[json][variant]") {
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());
    
    storage = new JsonStorage();
    QString testFile = tempDir.path() + "/variant_test.json";
    
    QVariantMap variantData;
    variantData["string_key"] = "value";
    variantData["int_key"] = 123;
    variantData["double_key"] = 3.14;
    variantData["bool_key"] = true;
    
    SECTION("Save and load VariantMap") {
        bool saved = storage->saveFromVariantMap(testFile, variantData);
        CHECK(saved);
        
        QVariantMap loaded = storage->loadAsVariantMap(testFile);
        CHECK(loaded["string_key"].toString() == "value");
        CHECK(loaded["int_key"].toInt() == 123);
        CHECK(qFuzzyCompare(loaded["double_key"].toDouble(), 3.14));
        CHECK(loaded["bool_key"].toBool() == true);
    }
}

TEST_CASE("JsonStorage Default Paths", "[json][paths]") {
    CHECK(!JsonStorage::defaultMusicLibraryPath().isEmpty());
    CHECK(!JsonStorage::defaultPlaylistsPath().isEmpty());
    CHECK(!JsonStorage::defaultEqPresetsPath().isEmpty());
    CHECK(!JsonStorage::defaultAppSettingsPath().isEmpty());
    
    qDebug() << "Default paths:";
    qDebug() << "  Music Library:" << JsonStorage::defaultMusicLibraryPath();
    qDebug() << "  Playlists:" << JsonStorage::defaultPlaylistsPath();
    qDebug() << "  EQ Presets:" << JsonStorage::defaultEqPresetsPath();
    qDebug() << "  App Settings:" << JsonStorage::defaultAppSettingsPath();
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    qDebug() << "Starting JsonStorage tests...";
    
    int result = Catch::Session().run(argc, argv);
    
    if (storage) {
        delete storage;
        storage = nullptr;
    }
    
    return result;
}
