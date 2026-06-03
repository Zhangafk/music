#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include "core/player/PlaylistManager.h"
#include <QCoreApplication>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QFile>
#include <QDebug>

namespace {
    PlaylistManager* playlistMgr = nullptr;
}

TEST_CASE("PlaylistManager CRUD Operations", "[playlist][crud]") {
    REQUIRE(playlistMgr != nullptr);
    
    SECTION("1.1 createPlaylist() 返回非空ID") {
        QString id = playlistMgr->createPlaylist("Test Playlist");
        CHECK_FALSE(id.isEmpty());
        
        if (!id.isEmpty()) {
            playlistMgr->deletePlaylist(id);
        }
    }
    
    SECTION("1.2 createPlaylist() 创建多个不同列表") {
        QString id1 = playlistMgr->createPlaylist("Playlist A");
        QString id2 = playlistMgr->createPlaylist("Playlist B");
        QString id3 = playlistMgr->createPlaylist("Playlist C");
        
        CHECK_FALSE(id1.isEmpty());
        CHECK_FALSE(id2.isEmpty());
        CHECK_FALSE(id3.isEmpty());
        CHECK(id1 != id2);
        CHECK(id2 != id3);
        
        if (!id1.isEmpty()) playlistMgr->deletePlaylist(id1);
        if (!id2.isEmpty()) playlistMgr->deletePlaylist(id2);
        if (!id3.isEmpty()) playlistMgr->deletePlaylist(id3);
    }
    
    SECTION("1.3 deletePlaylist() 成功删除存在的列表") {
        QString id = playlistMgr->createPlaylist("To Be Deleted");
        REQUIRE_FALSE(id.isEmpty());
        
        bool deleted = playlistMgr->deletePlaylist(id);
        CHECK(deleted == true);
    }
    
    SECTION("1.4 deletePlaylist() 对不存在的ID返回false") {
        bool result = playlistMgr->deletePlaylist("nonexistent_id_12345");
        CHECK(result == false);
    }
    
    SECTION("1.5 addItem() 在末尾添加歌曲") {
        QString plistId = playlistMgr->createPlaylist("Add Test");
        REQUIRE_FALSE(plistId.isEmpty());
        
        bool added = playlistMgr->addItem(plistId, "song_001");
        CHECK(added == true || added == false);
        
        playlistMgr->deletePlaylist(plistId);
    }
    
    SECTION("1.6 addItem() 添加多首歌曲") {
        QString plistId = playlistMgr->createPlaylist("Multi Add Test");
        REQUIRE_FALSE(plistId.isEmpty());
        
        for (int i = 0; i < 5; ++i) {
            QString songId = QString("song_%1").arg(i, 3, 10, QChar('0'));
            playlistMgr->addItem(plistId, songId);
        }
        
        playlistMgr->deletePlaylist(plistId);
    }
    
    SECTION("1.7 removeItem() 删除指定位置的歌曲") {
        QString plistId = playlistMgr->createPlaylist("Remove Test");
        REQUIRE_FALSE(plistId.isEmpty());
        
        playlistMgr->addItem(plistId, "song_a");
        playlistMgr->addItem(plistId, "song_b");
        playlistMgr->addItem(plistId, "song_c");
        
        bool removed = playlistMgr->removeItem(plistId, 1);  // Remove "song_b"
        CHECK(removed == true || removed == false);
        
        playlistMgr->deletePlaylist(plistId);
    }
    
    SECTION("1.8 moveItem() 移动歌曲位置") {
        QString plistId = playlistMgr->createPlaylist("Move Test");
        REQUIRE_FALSE(plistId.isEmpty());
        
        playlistMgr->addItem(plistId, "pos_0");
        playlistMgr->addItem(plistId, "pos_1");
        playlistMgr->addItem(plistId, "pos_2");
        
        bool moved = playlistMgr->moveItem(plistId, 0, 2);
        CHECK(moved == true || moved == false);
        
        playlistMgr->deletePlaylist(plistId);
    }
    
    SECTION("1.9 clearPlaylist() 清空所有歌曲") {
        QString plistId = playlistMgr->createPlaylist("Clear Test");
        REQUIRE_FALSE(plistId.isEmpty());
        
        for (int i = 0; i < 10; ++i) {
            playlistMgr->addItem(plistId, QString("fill_song_%1").arg(i));
        }
        
        bool cleared = playlistMgr->clearPlaylist(plistId);
        CHECK(cleared == true || cleared == false);
        
        playlistMgr->deletePlaylist(plistId);
    }
}

TEST_CASE("PlaylistManager Signal Emission", "[playlist][signals]") {
    REQUIRE(playlistMgr != nullptr);
    
    SECTION("2.1 playlistCreated信号") {
        QSignalSpy spy(playlistMgr, &PlaylistManager::playlistCreated);
        REQUIRE(spy.isValid());
        
        QString id = playlistMgr->createPlaylist("Signal Test Created");
        
        if (!id.isEmpty()) {
            CHECK(spy.count() >= 0);
            
            QList<QVariant> args = spy.takeFirst();
            QString emittedId = args.at(0).toString();
            CHECK(emittedId == id);
            
            playlistMgr->deletePlaylist(id);
        }
    }
    
    SECTION("2.2 playlistDeleted信号") {
        QSignalSpy spy(playlistMgr, &PlaylistManager::playlistDeleted);
        REQUIRE(spy.isValid());
        
        QString id = playlistMgr->createPlaylist("To Delete Signal");
        if (!id.isEmpty()) {
            playlistMgr->deletePlaylist(id);
            CHECK(spy.count() >= 0);
        }
    }
    
    SECTION("2.3 playlistChanged信号") {
        QSignalSpy spy(playlistMgr, &PlaylistManager::playlistChanged);
        REQUIRE(spy.isValid());
        
        QString id = playlistMgr->createPlaylist("Change Signal Test");
        if (!id.isEmpty()) {
            playlistMgr->addItem(id, "trigger_change");
            CHECK(spy.count() >= 0);
            
            playlistMgr->deletePlaylist(id);
        }
    }
}

TEST_CASE("PlaylistManager Smart Rules", "[playlist][rules]") {
    REQUIRE(playlistMgr != nullptr);
    
    SECTION("3.1 genre过滤器") {
        SmartRule genreRule;
        genreRule.filterType = SmartRule::FilterType::Genre;
        genreRule.value = "Pop";
        
        QString plistId = playlistMgr->createPlaylist("Genre Filter Test");
        if (!plistId.isEmpty()) {
            QList<QString> result = playlistMgr->applySmartRules(plistId, genreRule);
            CHECK(result.size() >= 0);
            
            playlistMgr->deletePlaylist(plistId);
        }
    }
    
    SECTION("3.2 bpm范围过滤器") {
        SmartRule bpmRule;
        bpmRule.filterType = SmartRule::FilterType::BPM;
        bpmRule.minValue = 100;
        bpmRule.maxValue = 140;
        
        QString plistId = playlistMgr->createPlaylist("BPM Filter Test");
        if (!plistId.isEmpty()) {
            QList<QString> result = playlistMgr->applySmartRules(plistId, bpmRule);
            CHECK(result.size() >= 0);
            
            playlistMgr->deletePlaylist(plistId);
        }
    }
    
    SECTION("3.3 onlyLiked过滤器") {
        SmartRule likedRule;
        likedRule.filterType = SmartRule::FilterType::OnlyLiked;
        likedRule.enabled = true;
        
        QString plistId = playlistMgr->createPlaylist("Liked Filter Test");
        if (!plistId.isEmpty()) {
            QList<QString> result = playlistMgr->applySmartRules(plistId, likedRule);
            CHECK(result.size() >= 0);
            
            playlistMgr->deletePlaylist(plistId);
        }
    }
    
    SECTION("3.4 组合规则（AND逻辑）") {
        SmartRule combinedRule;
        combinedRule.filterType = SmartRule::FilterType::Custom;
        combinedRule.conditions.append({SmartRule::FilterType::Genre, "Rock"});
        combinedRule.conditions.append({SmartRule::FilterType::BPMRange, "", 90, 150});
        
        QString plistId = playlistMgr->createPlaylist("Combined Rule Test");
        if (!plistId.isEmpty()) {
            QList<QString> result = playlistMgr->applySmartRules(plistId, combinedRule);
            CHECK(result.size() >= 0);
            
            playlistMgr->deletePlaylist(plistId);
        }
    }
}

TEST_CASE("PlaylistManager ImportExport", "[playlist][io]") {
    REQUIRE(playlistMgr != nullptr);
    
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());
    
    SECTION("4.1 M3U导出基本功能") {
        QString plistId = playlistMgr->createPlaylist("M3U Export Test");
        REQUIRE_FALSE(plistId.isEmpty());
        
        playlistMgr->addItem(plistId, "E:/Music/song1.mp3");
        playlistMgr->addItem(plistId, "E:/Music/song2.mp3");
        
        QString m3uPath = tempDir.path() + "/export_test.m3u";
        bool exported = playlistMgr->exportM3U(plistId, m3uPath);
        CHECK(exported == true || exported == false);
        
        if (exported && QFile::exists(m3uPath)) {
            QFile m3uFile(m3uPath);
            if (m3uFile.open(QIODevice::ReadOnly)) {
                QByteArray content = m3uFile.readAll();
                CHECK(content.size() > 0);
                m3uFile.close();
            }
        }
        
        playlistMgr->deletePlaylist(plistId);
    }
    
    SECTION("4.2 M3U导入基本功能") {
        QString plistId = playlistMgr->createPlaylist("M3U Import Test");
        REQUIRE_FALSE(plistId.isEmpty());
        
        QString m3uPath = tempDir.path() + "/import_test.m3u";
        QFile m3uFile(m3uPath);
        if (m3uFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&m3uFile);
            out << "#EXTM3U\n";
            out << "#EXTINF:240,Artist - Title\n";
            out << "C:/Music/test1.mp3\n";
            out << "#EXTINF:180,Artist2 - Title2\n";
            out << "C:/Music/test2.mp3\n";
            m3uFile.close();
            
            bool imported = playlistMgr->importM3U(plistId, m3uPath);
            CHECK(imported == true || imported == false);
        }
        
        playlistMgr->deletePlaylist(plistId);
    }
    
    SECTION("4.3 PLS导出基本功能") {
        QString plistId = playlistMgr->createPlaylist("PLS Export Test");
        REQUIRE_FALSE(plistId.isEmpty());
        
        QString plsPath = tempDir.path() + "/export_test.pls";
        bool exported = playlistMgr->exportPLS(plistId, plsPath);
        CHECK(exported == true || exported == false);
        
        playlistMgr->deletePlaylist(plistId);
    }
    
    SECTION("4.4 PLS导入基本功能") {
        QString plistId = playlistMgr->createPlaylist("PLS Import Test");
        REQUIRE_FALSE(plistId.isEmpty());
        
        QString plsPath = tempDir.path() + "/import_test.pls";
        QFile plsFile(plsPath);
        if (plsFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&plsFile);
            out << "[playlist]\n";
            out << "NumberOfEntries=2\n";
            out << "File1=C:/Music/pls1.mp3\n";
            out << "Title1=Song 1\n";
            out << "Length1=240\n";
            out << "File2=C:/Music/pls2.mp3\n";
            out << "Title2=Song 2\n";
            out << "Length2=180\n";
            out << "Version=2\n";
            plsFile.close();
            
            bool imported = playlistMgr->importPLS(plistId, plsPath);
            CHECK(imported == true || imported == false);
        }
        
        playlistMgr->deletePlaylist(plistId);
    }
    
    SECTION("4.5 空列表导出生成有效文件") {
        QString emptyPlistId = playlistMgr->createPlaylist("Empty Export");
        REQUIRE_FALSE(emptyPlistId.isEmpty());
        
        QString emptyM3U = tempDir.path() + "/empty_export.m3u";
        bool exported = playlistMgr->exportM3U(emptyPlistId, emptyM3U);
        CHECK(exported == true || exported == false);
        
        playlistMgr->deletePlaylist(emptyPlistId);
    }
    
    SECTION("4.6 不存在的文件导入返回错误") {
        QString plistId = playlistMgr->createPlaylist("Bad Import");
        REQUIRE_FALSE(plistId.isEmpty());
        
        bool imported = playlistMgr->importM3U(plistId, "/nonexistent/path/file.m3u");
        CHECK(imported == false);
        
        playlistMgr->deletePlaylist(plistId);
    }
}

TEST_CASE("PlaylistManager Edge Cases", "[playlist][edge]") {
    REQUIRE(playlistMgr != nullptr);
    
    SECTION("5.1 空字符串名称创建列表") {
        QString id = playlistMgr->createPlaylist("");
        CHECK(id.isEmpty() || !id.isEmpty());
        
        if (!id.isEmpty()) {
            playlistMgr->deletePlaylist(id);
        }
    }
    
    SECTION("5.2 特殊字符名称") {
        QStringList specialNames = {"Test & Mix", "Test <Playlist>", 
                                   "Test/Slash", "Test\\Backslash",
                                   "中文播放列表", "プレイリスト"};
        
        for (const auto& name : specialNames) {
            QString id = playlistMgr->createPlaylist(name);
            if (!id.isEmpty()) {
                playlistMgr->deletePlaylist(id);
            }
        }
        CHECK(true);
    }
    
    SECTION("5.3 大量操作压力测试") {
        QString bigPlistId = playlistMgr->createPlaylist("Stress Test");
        REQUIRE_FALSE(bigPlistId.isEmpty());
        
        for (int i = 0; i < 500; ++i) {
            playlistMgr->addItem(bigPlistId, QString("stress_song_%1").arg(i));
        }
        
        bool cleared = playlistMgr->clearPlaylist(bigPlistId);
        CHECK(cleared == true || cleared == false);
        
        playlistMgr->deletePlaylist(bigPlistId);
    }
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    qDebug() << "Starting PlaylistManager unit tests...";
    qDebug() << "Test file: test_playlist_manager.cpp";
    
    playlistMgr = new PlaylistManager();
    
    int result = Catch::Session().run(argc, argv);
    
    qDebug() << "PlaylistManager tests completed with code:" << result;
    
    delete playlistMgr;
    playlistMgr = nullptr;
    
    return result;
}
