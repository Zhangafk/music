#include "CommentManager.h"
#include "CacheManager.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDir>
#include <QDebug>
#include <QDateTime>
#include <QUuid>

CommentManager::CommentManager(QObject *parent)
    : QObject(parent)
    , m_filePath("D:/AI/music-cache/data/comments.json")
{
    // 确保目录存在
    QDir dir("D:/AI/music-cache/data");
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    loadFromFile();
}

void CommentManager::setCacheManager(CacheManager *cache)
{
    m_cache = cache;
    qDebug() << "[CommentManager] CacheManager" << (cache ? "attached" : "detached");
}

void CommentManager::setCurrentUserId(int userId)
{
    m_currentUserId = userId;
    qDebug() << "[CommentManager] Current user set to:" << userId;
    emit commentsChanged();
}

void CommentManager::updateCache()
{
    if (m_cache) {
        m_cache->saveComments(m_data);
        qDebug() << "[CommentManager] Cache updated with" << m_data.size() << "songs";
    }
}

void CommentManager::loadFromFile()
{
    QFile file(m_filePath);
    if (!file.exists()) {
        qDebug() << "[CommentManager] No existing comments file, starting fresh";
        m_data.clear();
        return;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[CommentManager] Failed to open comments file:" << m_filePath;
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isArray()) {
        qWarning() << "[CommentManager] Invalid JSON format in comments file";
        m_data.clear();
        return;
    }

    m_data.clear();
    QJsonArray arr = doc.array();
    for (const QJsonValue &val : arr) {
        m_data.append(val.toObject().toVariantMap());
    }

    // 计算最大commentId，用于自增
    m_nextCommentId = 1;
    for (const QVariant &item : m_data) {
        QVariantList comments = item.toMap()["comments"].toList();
        for (const QVariant &c : comments) {
            QVariantMap cm = c.toMap();
            if (cm.contains("commentId")) {
                int id = cm["commentId"].toInt();
                if (id >= m_nextCommentId) m_nextCommentId = id + 1;
            }
        }
    }

    qDebug() << "[CommentManager] Loaded" << m_data.size() << "commented songs from file (nextCommentId=" << m_nextCommentId << ")";

    // 启动后立即更新缓存
    updateCache();
}

void CommentManager::saveToFile()
{
    QJsonArray arr;
    for (const QVariant &item : m_data) {
        arr.append(QJsonObject::fromVariantMap(item.toMap()));
    }

    QJsonDocument doc(arr);
    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "[CommentManager] Failed to save comments:" << m_filePath;
        return;
    }

    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    qDebug() << "[CommentManager] Saved" << m_data.size() << "commented songs to file";
}

int CommentManager::findSongIndex(const QString &title, const QString &artist) const
{
    for (int i = 0; i < m_data.size(); i++) {
        QVariantMap song = m_data[i].toMap();
        if (song["title"].toString() == title && song["artist"].toString() == artist) {
            return i;
        }
    }
    return -1;
}

QVariantList CommentManager::commentedSongs() const
{
    QVariantList result;
    for (const QVariant &item : m_data) {
        QVariantMap song = item.toMap();
        QVariantList allComments = song["comments"].toList();

        // 过滤出当前用户的评论
        QVariantList userComments;
        for (const QVariant &c : allComments) {
            QVariantMap cm = c.toMap();
            if (m_currentUserId > 0) {
                // 已登录：只显示当前用户的评论
                if (cm["userId"].toInt() == m_currentUserId) {
                    userComments.append(c);
                }
            } else {
                // 未登录：不显示任何评论（需要登录才能看到自己的）
            }
        }

        if (!userComments.isEmpty()) {
            QVariantMap summary;
            summary["title"] = song["title"];
            summary["artist"] = song["artist"];
            summary["albumArt"] = song["albumArt"];
            summary["commentCount"] = userComments.size();
            QVariantMap lastComment = userComments.last().toMap();
            summary["lastComment"] = lastComment["text"].toString();
            summary["lastCommentTime"] = lastComment["timestamp"].toString();
            result.append(summary);
        }
    }
    return result;
}

QVariantList CommentManager::getComments(const QString &title, const QString &artist) const
{
    int idx = findSongIndex(title, artist);
    if (idx < 0) return QVariantList();

    QVariantList allComments = m_data[idx].toMap()["comments"].toList();
    if (m_currentUserId <= 0) return QVariantList();  // 未登录不返回评论

    // 过滤出当前用户的评论
    QVariantList result;
    for (const QVariant &c : allComments) {
        QVariantMap cm = c.toMap();
        if (cm["userId"].toInt() == m_currentUserId) {
            result.append(c);
        }
    }
    return result;
}

QVariantList CommentManager::getAllComments(const QString &title, const QString &artist) const
{
    int idx = findSongIndex(title, artist);
    if (idx < 0) return QVariantList();
    return m_data[idx].toMap()["comments"].toList();
}

bool CommentManager::addComment(const QString &title, const QString &artist,
                                  const QString &albumArt, const QString &text, int rating,
                                  const QString &username)
{
    qDebug() << "[CommentManager] addComment called - title:" << title << "artist:" << artist
             << "text:" << text << "rating:" << rating << "username:" << username
             << "userId:" << m_currentUserId;

    if (title.isEmpty() || text.isEmpty()) {
        qDebug() << "[CommentManager] Rejected: title or text empty";
        return false;
    }

    if (m_currentUserId <= 0) {
        qDebug() << "[CommentManager] Rejected: not logged in";
        return false;
    }

    QVariantMap comment;
    comment["commentId"] = m_nextCommentId++;
    comment["userId"] = m_currentUserId;
    comment["text"] = text;
    comment["timestamp"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    comment["rating"] = qBound(0, rating, 5);
    comment["username"] = username.isEmpty() ? "匿名用户" : username;

    int idx = findSongIndex(title, artist);
    if (idx >= 0) {
        // 已有该歌曲的评论，追加
        QVariantMap song = m_data[idx].toMap();
        QVariantList comments = song["comments"].toList();
        comments.append(comment);
        song["comments"] = comments;
        // 更新封面（如果提供了更好的）
        if (!albumArt.isEmpty()) {
            song["albumArt"] = albumArt;
        }
        m_data[idx] = song;
    } else {
        // 新歌曲条目
        QVariantMap song;
        song["title"] = title;
        song["artist"] = artist;
        song["albumArt"] = albumArt.isEmpty() ? "" : albumArt;
        QVariantList comments;
        comments.append(comment);
        song["comments"] = comments;
        m_data.prepend(song);  // 新评论的歌曲排在前面
    }

    saveToFile();
    updateCache();  // 同步到内存+Redis缓存
    emit commentsChanged();
    qDebug() << "[CommentManager] Comment added for:" << title << "-" << artist;
    return true;
}

bool CommentManager::deleteComment(const QString &title, const QString &artist, int commentIndex)
{
    int idx = findSongIndex(title, artist);
    if (idx < 0) return false;

    QVariantMap song = m_data[idx].toMap();
    QVariantList comments = song["comments"].toList();

    // 过滤出当前用户的评论，找到对应的实际索引
    int userCommentIdx = 0;
    int actualIdx = -1;
    for (int i = 0; i < comments.size(); ++i) {
        QVariantMap cm = comments[i].toMap();
        if (cm["userId"].toInt() == m_currentUserId) {
            if (userCommentIdx == commentIndex) {
                actualIdx = i;
                break;
            }
            userCommentIdx++;
        }
    }

    if (actualIdx < 0) return false;

    comments.removeAt(actualIdx);
    song["comments"] = comments;

    if (comments.isEmpty()) {
        m_data.removeAt(idx);
    } else {
        m_data[idx] = song;
    }

    saveToFile();
    updateCache();
    emit commentsChanged();
    qDebug() << "[CommentManager] Comment deleted for:" << title << "(userId=" << m_currentUserId << ")";
    return true;
}

bool CommentManager::deleteCommentById(const QString &title, const QString &artist, const QString &commentId)
{
    int idx = findSongIndex(title, artist);
    if (idx < 0) return false;

    QVariantMap song = m_data[idx].toMap();
    QVariantList comments = song["comments"].toList();

    bool found = false;
    for (int i = 0; i < comments.size(); ++i) {
        QVariantMap cm = comments[i].toMap();
        // 只能删除自己的评论
        if (cm["commentId"].toString() == commentId && cm["userId"].toInt() == m_currentUserId) {
            comments.removeAt(i);
            found = true;
            break;
        }
    }

    if (!found) return false;

    song["comments"] = comments;
    if (comments.isEmpty()) {
        m_data.removeAt(idx);
    } else {
        m_data[idx] = song;
    }

    saveToFile();
    updateCache();
    emit commentsChanged();
    qDebug() << "[CommentManager] Comment deleted by ID:" << commentId;
    return true;
}

int CommentManager::totalComments() const
{
    int total = 0;
    for (const QVariant &item : m_data) {
        QVariantList comments = item.toMap()["comments"].toList();
        for (const QVariant &c : comments) {
            QVariantMap cm = c.toMap();
            if (m_currentUserId > 0 && cm["userId"].toInt() == m_currentUserId) {
                total++;
            }
        }
    }
    return total;
}
