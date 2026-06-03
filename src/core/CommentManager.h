#ifndef COMMENTMANAGER_H
#define COMMENTMANAGER_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QString>

class CacheManager;

class CommentManager : public QObject {
    Q_OBJECT

    Q_PROPERTY(QVariantList commentedSongs READ commentedSongs NOTIFY commentsChanged)
    Q_PROPERTY(int totalComments READ totalComments NOTIFY commentsChanged)

public:
    explicit CommentManager(QObject *parent = nullptr);

    // 设置缓存管理器（可选，设置后启用内存+Redis缓存加速）
    void setCacheManager(CacheManager *cache);

    // 设置当前用户ID（用于按用户过滤评论）
    void setCurrentUserId(int userId);
    int currentUserId() const { return m_currentUserId; }

    // 获取所有已评论歌曲列表（简要信息，仅当前用户的评论）
    Q_INVOKABLE QVariantList commentedSongs() const;

    // 获取某首歌的所有评论（仅当前用户的）
    Q_INVOKABLE QVariantList getComments(const QString &title, const QString &artist) const;

    // 获取某首歌所有评论（所有用户，用于展示）
    Q_INVOKABLE QVariantList getAllComments(const QString &title, const QString &artist) const;

    // 添加评论（自动关联当前用户）
    Q_INVOKABLE bool addComment(const QString &title, const QString &artist,
                                const QString &albumArt, const QString &text,
                                int rating = 5, const QString &username = "匿名用户");

    // 删除评论（仅能删除当前用户的）
    Q_INVOKABLE bool deleteComment(const QString &title, const QString &artist, int commentIndex);
    // 按评论唯一ID删除（更安全，跨用户切换后索引不变）
    Q_INVOKABLE bool deleteCommentById(const QString &title, const QString &artist, const QString &commentId);

    // 总评论数（仅当前用户）
    Q_INVOKABLE int totalComments() const;

signals:
    void commentsChanged();

private:
    void loadFromFile();
    void saveToFile();
    void updateCache();
    int findSongIndex(const QString &title, const QString &artist) const;

    QVariantList m_data;  // [{title, artist, albumArt, comments: [{text, timestamp, rating, userId, commentId}]}]
    QString m_filePath;
    CacheManager *m_cache = nullptr;
    int m_currentUserId = -1;  // 当前登录用户ID，-1表示未登录
    int m_nextCommentId = 1;   // 评论自增ID
};

#endif // COMMENTMANAGER_H
