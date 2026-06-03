#include "OnlineLyricsService.h"
#include <QStandardPaths>
#include <QCoreApplication>
#include <QRegularExpression>
#include <QTimer>

OnlineLyricsService::OnlineLyricsService(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_currentReply(nullptr)
{
    // 使用D盘缓存目录
    m_cacheDirectory = "D:/AI/music-cache/lyrics";

    QDir dir(m_cacheDirectory);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    qDebug() << "[OnlineLyrics] 初始化完成，缓存目录:" << m_cacheDirectory;
}

OnlineLyricsService::~OnlineLyricsService()
{
    cancel();
}

void OnlineLyricsService::searchLyrics(const QString &title, const QString &artist, int duration)
{
    QString normalizedTitle = normalizeString(title);
    QString normalizedArtist = normalizeString(artist);

    emit progressUpdated(QString("🔍 搜索歌词: %1 - %2").arg(normalizedTitle, normalizedArtist));
    qDebug() << "[OnlineLyrics] 开始搜索歌词:" << normalizedTitle << "-" << normalizedArtist;

    // 策略1：检查本地缓存
    QString cachedLyrics = loadFromCache(normalizedTitle, normalizedArtist);
    if (!cachedLyrics.isEmpty()) {
        emit searchFinished(true, cachedLyrics, "cache");
        emit progressUpdated("✓ 从缓存加载歌词");
        return;
    }

    // 策略2：搜索本地.lrc文件
    if (searchLocalLyrics(normalizedTitle, normalizedArtist)) {
        return;  // 本地搜索成功会通过信号返回结果
    }

    // 策略3：搜索在线歌词
    emit progressUpdated("🌐 正在搜索在线歌词...");
    searchOnlineLyrics(normalizedTitle, normalizedArtist);
}

void OnlineLyricsService::loadFromFile(const QString &filePath)
{
    emit progressUpdated(QString("📂 加载本地文件: %1").arg(filePath));

    QFile file(filePath);
    if (!file.exists()) {
        emit errorOccurred(QString("歌词文件不存在: %1").arg(filePath));
        return;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit errorOccurred(QString("无法打开歌词文件: %1").arg(filePath));
        return;
    }

    QTextStream in(&file);
    in.setCodec("UTF-8");
    QString lyrics = in.readAll();
    file.close();

    if (!lyrics.isEmpty()) {
        emit searchFinished(true, lyrics, "local");
        emit progressUpdated("✓ 本地文件加载成功");
    } else {
        emit errorOccurred("歌词文件为空");
    }
}

void OnlineLyricsService::loadFromUrl(const QUrl &url)
{
    emit progressUpdated(QString("🌐 从URL加载: %1").arg(url.toString()));

    cancel();  // 取消之前的请求

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "MelodyMind/1.0");
    request.setRawHeader("Accept", "*/*");

    m_currentReply = m_networkManager->get(request);

    connect(m_currentReply, &QNetworkReply::finished, this, [this]() {
        if (m_currentReply->error() == QNetworkReply::NoError) {
            QByteArray data = m_currentReply->readAll();
            QString lyrics = QString::fromUtf8(data);

            if (!lyrics.isEmpty()) {
                emit searchFinished(true, lyrics, "online");
                emit progressUpdated("✓ 在线歌词加载成功");
            } else {
                emit errorOccurred("下载的歌词内容为空");
            }
        } else {
            emit errorOccurred(QString("网络错误: %1").arg(m_currentReply->errorString()));
        }

        m_currentReply->deleteLater();
        m_currentReply = nullptr;
    });
}

void OnlineLyricsService::cancel()
{
    if (m_currentReply) {
        m_currentReply->abort();
        m_currentReply->deleteLater();
        m_currentReply = nullptr;
    }
}

bool OnlineLyricsService::searchLocalLyrics(const QString &title, const QString &artist)
{
    emit progressUpdated("📁 搜索本地.lrc文件...");

    QStringList possibleFiles = findLocalLrcFiles(title, artist);

    for (const QString &filePath : possibleFiles) {
        QFile file(filePath);
        if (file.exists() && file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            in.setCodec("UTF-8");
            QString lyrics = in.readAll();
            file.close();

            if (!lyrics.isEmpty() && lyrics.contains('[')) {  // 验证是LRC格式
                emit progressUpdated(QString("✓ 找到本地歌词: %1").arg(filePath));
                emit searchFinished(true, lyrics, "local");

                // 保存到缓存
                saveToCache(lyrics, title, artist);

                return true;
            }
        }
    }

    return false;
}

QStringList OnlineLyricsService::findLocalLrcFiles(const QString &title, const QString &artist)
{
    QStringList results;

    // 常见的.lrc文件命名模式
    QStringList patterns = {
        "%1 - %2.lrc",           // "Artist - Title.lrc"
        "%1_%2.lrc",             // "Artist_Title.lrc"
        "%1.lrc",                // "Title.lrc"
        "%2 - %1.lrc",           // "Title - Artist.lrc"
        "%2_%1.lrc"              // "Title_Artist.lrc"
    };

    // 搜索目录列表（音乐库目录 + 缓存目录）
    QStringList searchDirs = {
        QDir::homePath() + "/Music",
        QDir::currentPath(),
        m_cacheDirectory,
        "D:/CloudMusic"  // 用户常用的音乐目录
    };

    for (const QString &dirPath : searchDirs) {
        QDir dir(dirPath);
        if (!dir.exists()) continue;

        for (const QString &pattern : patterns) {
            QString fileName;
            if (pattern.contains("%2")) {
                fileName = pattern.arg(artist, title);
            } else {
                fileName = pattern.arg(artist);
            }
            QString filePath = dir.absoluteFilePath(fileName);

            if (QFile::exists(filePath)) {
                results.append(filePath);
            }
        }
    }

    return results;
}

void OnlineLyricsService::searchOnlineLyrics(const QString &title, const QString &artist)
{
    emit progressUpdated("🌐 正在搜索网易云音乐...");

    if (!m_networkManager) {
        emit errorOccurred("网络管理器未初始化");
        return;
    }

    QString searchQuery = title;
    if (!artist.isEmpty()) {
        searchQuery = artist + " " + title;
    }

    QString encodedQuery = QUrl::toPercentEncoding(searchQuery);
    QString urlString = QString(
        "https://music.163.com/api/search/get?"
        "s=%1&type=1&limit=5"
    ).arg(encodedQuery);

    QUrl url(urlString);
    QNetworkRequest request(url);

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    request.setRawHeader("Referer", "https://music.163.com");
    request.setRawHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36");

    emit progressUpdated(QString("🔍 搜索: %1").arg(searchQuery));

    m_currentReply = m_networkManager->get(request);

    if (m_currentReply) {
        connect(m_currentReply, &QNetworkReply::finished, this, [this]() {
            onSearchReply(m_currentReply);
        });
    }
}

QString OnlineLyricsService::getCachePath(const QString &title, const QString &artist)
{
    // 生成安全的文件名（替换特殊字符）
    QString safeName = QString("%1 - %2.lrc")
                        .arg(normalizeString(artist))
                        .arg(normalizeString(title))
                        .replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");

    return m_cacheDirectory + "/" + safeName;
}

bool OnlineLyricsService::saveToCache(const QString &lyrics, const QString &title, const QString &artist)
{
    QString cachePath = getCachePath(title, artist);

    QFile file(cachePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "[OnlineLyrics] 无法保存到缓存:" << cachePath;
        return false;
    }

    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << lyrics;
    file.close();

    qDebug() << "[OnlineLyrics] 已保存到缓存:" << cachePath;
    return true;
}

QString OnlineLyricsService::loadFromCache(const QString &title, const QString &artist)
{
    QString cachePath = getCachePath(title, artist);

    QFile file(cachePath);
    if (!file.exists()) {
        return QString();
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }

    QTextStream in(&file);
    in.setCodec("UTF-8");
    QString content = in.readAll();
    file.close();

    return content;
}

QString OnlineLyricsService::normalizeString(const QString &str) const
{
    // 移除特殊字符，统一大小写
    QString result = str.simplified();
    result.remove(QRegularExpression("[\\[\\]()（）【】《》\"\"'']"));
    return result.toLower().trimmed();
}

void OnlineLyricsService::onNetworkReply(QNetworkReply *reply)
{
    if (reply != m_currentReply) {
        reply->deleteLater();
        return;
    }

    m_currentReply = nullptr;

    if (reply->error() != QNetworkReply::NoError) {
        emit errorOccurred(QString("网络错误: %1").arg(reply->errorString()));
        emit searchFinished(false, "", "network_error");
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QString lyrics = QString::fromUtf8(data);

    if (!lyrics.isEmpty() && lyrics.contains('[')) {
        emit progressUpdated("✓ 在线歌词下载成功");
        emit searchFinished(true, lyrics, "online");

        // 保存到缓存（如果知道标题和艺术家）
        // 注意：这里简化处理，实际应该从请求中获取元数据
    } else {
        emit errorOccurred("下载的内容不是有效的LRC格式");
        emit searchFinished(false, "", "invalid_format");
    }

    reply->deleteLater();
}

void OnlineLyricsService::onSearchReply(QNetworkReply *reply)
{
    if (reply != m_currentReply) {
        reply->deleteLater();
        return;
    }

    m_currentReply = nullptr;

    if (reply->error() != QNetworkReply::NoError) {
        emit errorOccurred(QString("搜索失败: %1").arg(reply->errorString()));
        emit searchFinished(false, "", "search_error");
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument jsonDoc = QJsonDocument::fromJson(data);

    if (jsonDoc.isNull() || !jsonDoc.isObject()) {
        emit errorOccurred("搜索结果解析失败");
        emit searchFinished(false, "", "parse_error");
        reply->deleteLater();
        return;
    }

    QJsonObject rootObj = jsonDoc.object();
    QJsonObject resultObj = rootObj.value("result").toObject();
    QJsonArray songsArray = resultObj.value("songs").toArray();

    if (songsArray.isEmpty()) {
        emit errorOccurred("未找到匹配的歌曲");
        emit searchFinished(false, "", "no_results");
        reply->deleteLater();
        return;
    }

    emit progressUpdated(QString("✓ 找到 %1 首匹配歌曲").arg(songsArray.size()));

    // 获取第一首歌曲的ID
    QJsonObject firstSong = songsArray.first().toObject();
    int songId = firstSong.value("id").toInt(-1);
    QString songTitle = firstSong.value("name").toString();

    // 获取艺术家名
    QJsonArray artistsArray = firstSong.value("artists").toArray();
    QString songArtist = artistsArray.isEmpty() ? "" : artistsArray.first().toObject().value("name").toString();

    if (songId <= 0) {
        emit errorOccurred("无法获取歌曲ID");
        emit searchFinished(false, "", "invalid_id");
        reply->deleteLater();
        return;
    }

    emit progressUpdated(QString("🎵 正在获取歌词: %1 - %2 (ID: %3)")
                         .arg(songTitle, songArtist).arg(songId));

    // 保存标题和艺术家用于后续缓存
    m_searchedTitle = songTitle;
    m_searchedArtist = songArtist;

    // 获取歌词
    fetchLyricsById(songId, songTitle, songArtist);

    reply->deleteLater();
}

void OnlineLyricsService::fetchLyricsById(int songId, const QString &title, const QString &artist)
{
    QString urlString = QString(
        "https://music.163.com/api/song/lyric?"
        "id=%1&lv=1"
    ).arg(songId);

    QUrl url(urlString);
    QNetworkRequest request(url);

    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    request.setRawHeader("Referer", "https://music.163.com");
    request.setRawHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36");

    m_currentReply = m_networkManager->get(request);

    if (m_currentReply) {
        connect(m_currentReply, &QNetworkReply::finished, this, [this]() {
            onLyricsReply(m_currentReply);
        });
    }
}

void OnlineLyricsService::onLyricsReply(QNetworkReply *reply)
{
    if (reply != m_currentReply) {
        reply->deleteLater();
        return;
    }

    m_currentReply = nullptr;

    if (reply->error() != QNetworkReply::NoError) {
        emit errorOccurred(QString("获取歌词失败: %1").arg(reply->errorString()));
        emit searchFinished(false, "", "lyrics_fetch_error");
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument jsonDoc = QJsonDocument::fromJson(data);

    if (jsonDoc.isNull() || !jsonDoc.isObject()) {
        emit errorOccurred("歌词数据解析失败");
        emit searchFinished(false, "", "lyrics_parse_error");
        reply->deleteLater();
        return;
    }

    QJsonObject rootObj = jsonDoc.object();
    QJsonObject lrcObj = rootObj.value("lrc").toObject();
    QString lyricsContent = lrcObj.value("lyric").toString();

    if (lyricsContent.isEmpty()) {
        emit errorOccurred("该歌曲暂无歌词");
        emit searchFinished(false, "", "no_lyrics");
        reply->deleteLater();
        return;
    }

    // 解码网易云音乐的特殊格式（如果有）
    QString decodedLyrics = decodeNeteaseLyrics(lyricsContent.toUtf8());

    // 合并翻译歌词（如果有）
    QJsonObject tlyricObj = rootObj.value("tlyric").toObject();
    QString translationContent = tlyricObj.value("lyric").toString();

    if (!translationContent.isEmpty()) {
        QString decodedTranslation = decodeNeteaseLyrics(translationContent.toUtf8());
        decodedLyrics = mergeTranslationLyrics(decodedLyrics, decodedTranslation);
    }

    emit progressUpdated("✓ 在线歌词下载成功（网易云音乐）");

    // 保存到缓存
    saveToCache(decodedLyrics, m_searchedTitle, m_searchedArtist);

    emit searchFinished(true, decodedLyrics, "netease");

    reply->deleteLater();
}

QString OnlineLyricsService::mergeTranslationLyrics(const QString &original, const QString &translation)
{
    // 解析翻译歌词的时间映射
    QMap<double, QString> translationMap;
    QStringList transLines = translation.split('\n');
    QRegularExpression timeRegex(R"(\[(\d{1,2}):(\d{2})(?:\.(\d{2,3}))?\])");

    for (const QString &line : transLines) {
        QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) continue;

        QRegularExpressionMatch match = timeRegex.match(trimmed);
        if (match.hasMatch()) {
            int minutes = match.captured(1).toInt();
            int seconds = match.captured(2).toInt();
            int milliseconds = 0;
            if (!match.captured(3).isEmpty()) {
                QString msStr = match.captured(3);
                while (msStr.length() < 3) msStr += '0';
                milliseconds = msStr.left(3).toInt();
            }
            double time = minutes * 60.0 + seconds + milliseconds / 1000.0;

            int lastBracket = trimmed.lastIndexOf(']');
            if (lastBracket != -1 && lastBracket < trimmed.length() - 1) {
                QString text = trimmed.mid(lastBracket + 1).trimmed();
                if (!text.isEmpty()) {
                    translationMap[time] = text;
                }
            }
        }
    }

    // 合并翻译到原文歌词中
    QStringList resultLines;
    QStringList origLines = original.split('\n');

    for (const QString &line : origLines) {
        QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) {
            resultLines.append(line);
            continue;
        }

        QRegularExpressionMatch match = timeRegex.match(trimmed);
        if (match.hasMatch()) {
            int minutes = match.captured(1).toInt();
            int seconds = match.captured(2).toInt();
            int milliseconds = 0;
            if (!match.captured(3).isEmpty()) {
                QString msStr = match.captured(3);
                while (msStr.length() < 3) msStr += '0';
                milliseconds = msStr.left(3).toInt();
            }
            double time = minutes * 60.0 + seconds + milliseconds / 1000.0;

            resultLines.append(line);

            // 查找对应时间的翻译
            if (translationMap.contains(time)) {
                // 添加翻译行，使用相同的时间标签但标记为翻译
                QString timeTag = match.captured(0);
                resultLines.append(timeTag + "◆tr◆" + translationMap[time]);
            }
        } else {
            resultLines.append(line);
        }
    }

    return resultLines.join('\n');
}

QString OnlineLyricsService::decodeNeteaseLyrics(const QByteArray &data)
{
    // 网易云音乐的歌词通常是明文LRC格式，直接返回
    QString lyrics = QString::fromUtf8(data);

    // 移除可能存在的BOM标记
    if (lyrics.startsWith(QChar(0xFEFF))) {
        lyrics.remove(0, 1);
    }

    // 验证是否是有效的LRC格式
    if (!lyrics.contains('[')) {
        return "";
    }

    return lyrics;
}
