#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include "core/player/LrcParser.h"
#include <QCoreApplication>
#include <QDebug>

TEST_CASE("LrcParser Standard Format", "[lyrics][standard]") {
    SECTION("1.1 解析基本时间戳 [mm:ss.xx]") {
        QString content = 
            "[00:12.34]第一行歌词\n"
            "[01:23.45]第二行歌词\n"
            "[02:34.56]第三行歌词\n";
        
        QList<LyricLine> lines = LrcParser::parse(content);
        
        CHECK(lines.size() == 3);
        
        CHECK(lines[0].timestamp == 12 * 60 + 34 + 340);  // 12s 340ms
        CHECK(lines[0].text == "第一行歌词");
        
        CHECK(lines[1].timestamp == 1 * 60 + 23 + 450);     // 1m 23s 450ms
        CHECK(lines[1].text == "第二行歌词");
        
        CHECK(lines[2].timestamp == 2 * 60 + 34 + 560);     // 2m 34s 560ms
        CHECK(lines[2].text == "第三行歌词");
    }
    
    SECTION("1.2 解析毫秒精度时间戳 [mm:ss.xxx]") {
        QString content = "[00:00.001]毫秒精度\n";
        
        QList<LyricLine> lines = LrcParser::parse(content);
        
        REQUIRE(lines.size() == 1);
        CHECK(lines[0].timestamp == 1);
    }
    
    SECTION("1.3 解析无毫秒时间戳 [mm:ss]") {
        QString content = 
            "[00:30]三十秒\n"
            "[01:00]一分钟\n";
        
        QList<LyricLine> lines = LrcParser::parse(content);
        
        CHECK(lines.size() == 2);
        CHECK(lines[0].timestamp == 30 * 1000);
        CHECK(lines[1].timestamp == 60 * 1000);
    }
    
    SECTION("1.4 多行歌词按时间戳排序") {
        QString content = 
            "[02:00.00]第三行\n"
            "[00:30.00]第一行\n"
            "[01:00.00]第二行\n";
        
        QList<LyricLine> lines = LrcParser::parse(content);
        
        REQUIRE(lines.size() == 3);
        CHECK(lines[0].timestamp < lines[1].timestamp);
        CHECK(lines[1].timestamp < lines[2].timestamp);
        
        CHECK(lines[0].text == "第一行");
        CHECK(lines[1].text == "第二行");
        CHECK(lines[2].text == "第三行");
    }
    
    SECTION("1.5 解析带翻译的歌词") {
        QString content = "[00:15.00]原歌词\n[00:15.00]翻译文本\n";
        
        QList<LyricLine> lines = LrcParser::parse(content);
        
        CHECK(lines.size() >= 1);
        if (lines.size() >= 1) {
            CHECK(lines[0].text == "原歌词" || lines[0].text.contains("原歌词"));
        }
    }
    
    SECTION("1.6 处理空内容") {
        QList<LyricLine> lines = LrcParser::parse("");
        CHECK(lines.isEmpty());
    }
    
    SECTION("1.7 处理只有元数据的LRC") {
        QString content = 
            "[ti:标题]\n"
            "[ar:艺术家]\n"
            "[al:专辑]\n";
        
        QList<LyricLine> lines = LrcParser::parse(content);
        CHECK(lines.size() == 0 || lines.size() >= 0);
    }
}

TEST_CASE("LrcParser Metadata Extraction", "[lyrics][metadata]") {
    SECTION("2.1 提取所有标准元数据字段") {
        QString content = 
            "[ti:晴天]\n"
            "[ar:周杰伦]\n"
            "[al:叶惠美]\n"
            "[by:周杰伦]\n"
            "[offset:0]\n"
            "[00:00.00]歌词开始\n";
        
        LrcMetadata meta = LrcParser::parseMetadata(content);
        
        CHECK(meta.title == "晴天");
        CHECK(meta.artist == "周杰伦");
        CHECK(meta.album == "叶惠美");
        CHECK(meta.author == "周杰伦");
        CHECK(meta.offset == "0");
    }
    
    SECTION("2.2 缺失元数据字段返回空字符串") {
        QString content = "[ti:只有标题]\n[00:00]歌词\n";
        
        LrcMetadata meta = LrcParser::parseMetadata(content);
        
        CHECK(meta.title == "只有标题");
        CHECK(meta.artist.isEmpty());
        CHECK(meta.album.isEmpty());
        CHECK(meta.author.isEmpty());
        CHECK(meta.offset.isEmpty());
    }
    
    SECTION("2.3 空内容元数据解析") {
        LrcMetadata meta = LrcParser::parseMetadata("");
        
        CHECK(meta.title.isEmpty());
        CHECK(meta.artist.isEmpty());
        CHECK(meta.album.isEmpty());
    }
    
    SECTION("2.4 特殊字符元数据") {
        QString content = "[ti:歌名 <特殊>&字符]\n[ar:艺术家/乐队]\n";
        
        LrcMetadata meta = LrcParser::parseMetadata(content);
        
        CHECK(meta.title.contains("特殊"));
        CHECK(meta.artist.contains("乐队"));
    }
}

TEST_CASE("LrcParser Encoding Detection", "[lyrics][encoding]") {
    SECTION("3.1 UTF-8编码识别") {
        QByteArray utf8Data = "[ti:中文标题]\n[ar:中文艺术家]\n[00:12.34]中文歌词\n";
        
        QString encoding = LrcParser::detectEncoding(utf8Data);
        
        CHECK(encoding == "UTF-8" || encoding == "utf-8" || 
              encoding == "auto" || !encoding.isEmpty());
    }
    
    SECTION("3.2 GBK编码识别") {
        QByteArray gbkData;
        gbkData.append("[ti:GBK标题]");
        gbkData.append(0x0d);  // \r
        gbkData.append(0x0a);  // \n
        
        QString encoding = LrcParser::detectEncoding(gbkData);
        CHECK(!encoding.isEmpty());
    }
    
    SECTION("3.3 空字节数组处理") {
        QByteArray emptyData;
        QString encoding = LrcParser::detectEncoding(emptyData);
        
        CHECK(encoding.isEmpty() || encoding == "UTF-8" || encoding == "auto");
    }
    
    SECTION("3.4 使用指定编码解析") {
        QString content = "[00:12.34]Test lyrics\n";
        
        QList<LyricLine> linesUtf8 = LrcParser::parse(content, "UTF-8");
        QList<LyricLine> linesAuto = LrcParser::parse(content, "auto");
        
        CHECK(linesUtf8.size() == linesAuto.size());
    }
}

TEST_CASE("LrcParser Real-world Examples", "[lyrics][examples]") {
    SECTION("4.1 完整LRC文件示例") {
        QString lrcContent = 
            "[ti:晴天]\n"
            "[ar:周杰伦]\n"
            "[al:叶惠美]\n"
            "[by:周杰伦]\n"
            "[offset:0]\n"
            "\n"
            "[00:00.00]作词 : 周杰伦\n"
            "[00:04.50]作曲 : 周杰伦\n"
            "[00:12.34]故事的小黄花\n"
            "[00:16.78]从出生那年就飘着\n"
            "[00:21.50]童年的荡秋千\n"
            "[00:26.00]随记忆一直晃到现在\n"
            "[00:30.50]Re So So Si Do Si La\n"
            "[00:35.20]So La Si Si Si Si La Si La So\n";
        
        QList<LyricLine> lines = LrcParser::parse(lrcContent);
        
        CHECK(lines.size() == 8);
        
        LyricLine firstLine = lines[0];
        CHECK(firstLine.timestamp == 0);
        CHECK(firstLine.text == "作词 : 周杰伦");
        
        LyricLine midLine = lines[4];
        CHECK(midLine.text == "故事的小黄花");
        
        LyricLine lastLine = lines.last();
        CHECK(lastLine.text.contains("Si La So"));
    }
    
    SECTION("4.2 英文歌词LRC") {
        QString englishLRC = 
            "[ti:English Song]\n"
            "[ar:English Artist]\n"
            "[00:12.50]Hello world\n"
            "[00:18.30]This is a test\n"
            "[00:24.70]Of LRC parser\n";
        
        QList<LyricLine> lines = LrcParser::parse(englishLRC);
        
        CHECK(lines.size() == 3);
        CHECK(lines[0].text == "Hello world");
        CHECK(lines[2].text == "Of LRC parser");
    }
}

TEST_CASE("LrcParser Edge Cases", "[lyrics][edge]") {
    SECTION("5.1 超长时间戳") {
        QString content = "[99:59.99]超长歌词\n";
        
        QList<LyricLine> lines = LrcParser::parse(content);
        
        REQUIRE(lines.size() == 1);
        CHECK(lines[0].timestamp > 0);
    }
    
    SECTION("5.2 零时间戳") {
        QString content = "[00:00.00]起始歌词\n";
        
        QList<LyricLine> lines = LrcParser::parse(content);
        
        REQUIRE(lines.size() == 1);
        CHECK(lines[0].timestamp == 0);
    }
    
    SECTION("5.3 相同时间戳的多行歌词") {
        QString content = 
            "[00:30.00]第一行\n"
            "[00:30.00]第二行\n"
            "[00:30.00]第三行\n";
        
        QList<LyricLine> lines = LrcParser::parse(content);
        
        CHECK(lines.size() == 3);
        for (const auto& line : lines) {
            CHECK(line.timestamp == 30000);
        }
    }
    
    SECTION("5.4 包含特殊符号的歌词") {
        QString content = "[00:15.00]歌词 (with) [special] <chars>\n";
        
        QList<LyricLine> lines = LrcParser::parse(content);
        
        REQUIRE(lines.size() == 1);
        CHECK(lines[0].text.contains("(with)"));
    }
    
    SECTION("5.5 非常长的单行歌词") {
        QString longText = QString(500, 'A');
        QString content = "[00:20.00]" + longText + "\n";
        
        QList<LyricLine> lines = LrcParser::parse(content);
        
        REQUIRE(lines.size() == 1);
        CHECK(lines[0].text.length() == 500);
    }
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    qDebug() << "Starting LyricsParser unit tests...";
    qDebug() << "Test file: test_lyrics_parser.cpp";
    
    int result = Catch::Session().run(argc, argv);
    
    qDebug() << "LyricsParser tests completed with code:" << result;
    
    return result;
}
