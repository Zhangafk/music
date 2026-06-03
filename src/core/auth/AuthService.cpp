#include "AuthService.h"
#include "DatabaseService.h"
#include "CacheManager.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QUuid>
#include <QSettings>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>

AuthService::AuthService(DatabaseService *dbService, CacheManager *cacheManager, QObject *parent)
    : QObject(parent)
    , m_db(dbService)
    , m_cache(cacheManager)
{
    qDebug() << "[AuthService] Initialized";

    // 监听数据库连接变化
    if (m_db) {
        // 数据库连接后刷新会话（补充验证用户是否存在）
        connect(m_db, &DatabaseService::connectionChanged, this, [this](bool connected) {
            emit dbConnectionChanged(connected);
            if (connected && m_isLoggedIn) {
                // 已登录状态，MySQL连上后刷新用户信息
                QSettings settings;
                QString username = settings.value("auth/username").toString();
                if (!username.isEmpty()) {
                    refreshSessionFromDB(username);
                }
            }
        });
    }
}

bool AuthService::dbConnected() const
{
    return m_db && m_db->connected();
}

QString AuthService::hashPassword(const QString &password) const
{
    QByteArray hash = QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256);
    return QString::fromLatin1(hash.toHex());
}

QString AuthService::generateSessionToken() const
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces) +
           QDateTime::currentDateTime().toString("yyyyMMddhhmmsszzz");
}

bool AuthService::connectDatabase(const QString &host, int port,
                                   const QString &dbname,
                                   const QString &user, const QString &password)
{
    if (!m_db) {
        qWarning() << "[AuthService] No DatabaseService";
        return false;
    }

    bool ok = m_db->connectToDatabase(host, port, dbname, user, password);
    if (ok) {
        m_db->initTables();
    }
    return ok;
}

bool AuthService::registerUser(const QString &username, const QString &password,
                                const QString &nickname)
{
    if (!dbConnected()) {
        emit registerFailed("数据库未连接");
        return false;
    }

    // 参数校验
    if (username.length() < 3 || username.length() > 32) {
        emit registerFailed("用户名长度应为3-32个字符");
        return false;
    }
    if (password.length() < 4) {
        emit registerFailed("密码长度不能少于4个字符");
        return false;
    }

    // 检查用户名是否已存在
    QVariantMap existing = m_db->queryOne(
        "SELECT id FROM mm_users WHERE username = ?", {username});
    if (!existing.isEmpty()) {
        emit registerFailed("用户名已存在");
        return false;
    }

    // 插入新用户
    QString hashed = hashPassword(password);
    QString nick = nickname.isEmpty() ? username : nickname;

    bool ok = m_db->execute(
        "INSERT INTO mm_users (username, password, nickname) VALUES (?, ?, ?)",
        {username, hashed, nick});

    if (!ok) {
        emit registerFailed("注册失败: " + m_db->lastError());
        return false;
    }

    // 获取新用户ID并创建统计记录
    QVariantMap newUser = m_db->queryOne(
        "SELECT id FROM mm_users WHERE username = ?", {username});
    if (!newUser.isEmpty()) {
        int userId = newUser["id"].toInt();
        m_db->execute(
            "INSERT IGNORE INTO mm_user_stats (user_id) VALUES (?)", {userId});
    }

    qDebug() << "[AuthService] User registered:" << username;
    emit registerSuccess(username);
    return true;
}

bool AuthService::login(const QString &username, const QString &password)
{
    if (!dbConnected()) {
        emit loginFailed("数据库未连接");
        return false;
    }

    QString hashed = hashPassword(password);
    QVariantMap user = m_db->queryOne(
        "SELECT id, username, nickname, avatar_path, bio FROM mm_users WHERE username = ? AND password = ?",
        {username, hashed});

    if (user.isEmpty()) {
        emit loginFailed("用户名或密码错误");
        return false;
    }

    int userId = user["id"].toInt();
    QString token = generateSessionToken();
    m_sessionToken = token;

    // 存储会话到 Redis（7天过期）
    if (m_cache) {
        QVariantMap sessionData;
        sessionData["user_id"] = userId;
        sessionData["username"] = user["username"].toString();
        sessionData["nickname"] = user["nickname"].toString();
        m_cache->saveSession(token, sessionData, 7 * 24 * 3600);  // 7天

        // 缓存用户信息
        m_cache->saveUserInfo(userId, user, 3600);  // 1小时
    }

    // 保存 token 到本地 QSettings（自动登录）
    QSettings settings;
    settings.setValue("auth/sessionToken", token);
    settings.setValue("auth/username", username);
    settings.setValue("auth/userId", userId);
    settings.setValue("auth/nickname", user["nickname"].toString());
    settings.setValue("auth/avatarPath", user["avatar_path"].toString());

    setCurrentUser(userId, user["username"].toString(), user["nickname"].toString(), user["avatar_path"].toString());
    qDebug() << "[AuthService] Login success:" << username << "token:" + token;
    emit loginSuccess(username);
    return true;
}

bool AuthService::logout()
{
    // 清除 Redis 会话
    if (m_cache && !m_sessionToken.isEmpty()) {
        m_cache->invalidateSession(m_sessionToken);
    }

    // 清除本地存储
    QSettings settings;
    settings.remove("auth/sessionToken");
    settings.remove("auth/username");
    settings.remove("auth/userId");
    settings.remove("auth/nickname");
    settings.remove("auth/avatarPath");

    clearCurrentUser();
    qDebug() << "[AuthService] Logged out";
    return true;
}

bool AuthService::checkSession()
{
    // 优先从 QSettings 获取上次登录信息
    QSettings settings;
    QString token = settings.value("auth/sessionToken").toString();
    QString username = settings.value("auth/username").toString();
    int savedUserId = settings.value("auth/userId", 0).toInt();
    QString savedNickname = settings.value("auth/nickname", "").toString();
    QString savedAvatarPath = settings.value("auth/avatarPath", "").toString();

    if (token.isEmpty() || username.isEmpty()) return false;

    // 第一阶段：不依赖MySQL，直接从本地QSettings恢复基本登录状态
    // 这样即使MySQL连接慢，用户也能立即看到已登录状态
    if (!m_isLoggedIn && savedUserId > 0) {
        m_sessionToken = token;
        setCurrentUser(savedUserId, username, savedNickname, savedAvatarPath);
        qDebug() << "[AuthService] Session restored from local cache for:" << username;

        // 如果MySQL可用，后台刷新用户信息（获取最新昵称/头像等）
        if (dbConnected()) {
            refreshSessionFromDB(username);
        }
        // MySQL不可用也没关系，等connectionChanged信号触发时会再刷新
        return true;
    }

    // 第二阶段：MySQL可用时从数据库刷新用户信息
    if (dbConnected() && m_isLoggedIn) {
        return refreshSessionFromDB(username);
    }

    return m_isLoggedIn;
}

bool AuthService::refreshSessionFromDB(const QString &username)
{
    if (!dbConnected()) return m_isLoggedIn;

    QVariantMap user = m_db->queryOne(
        "SELECT id, username, nickname, avatar_path, bio FROM mm_users WHERE username = ?",
        {username});

    if (user.isEmpty()) {
        // 用户被删除了，清除本地缓存
        QSettings settings;
        settings.remove("auth/sessionToken");
        settings.remove("auth/username");
        settings.remove("auth/userId");
        settings.remove("auth/nickname");
        settings.remove("auth/avatarPath");
        clearCurrentUser();
        return false;
    }

    // 重新生成token，刷新Redis和本地缓存
    m_sessionToken = generateSessionToken();
    setCurrentUser(user["id"].toInt(), user["username"].toString(), user["nickname"].toString(), user["avatar_path"].toString());

    if (m_cache) {
        QVariantMap sessionData;
        sessionData["user_id"] = user["id"].toInt();
        sessionData["username"] = user["username"].toString();
        sessionData["nickname"] = user["nickname"].toString();
        m_cache->saveSession(m_sessionToken, sessionData, 7 * 24 * 3600);
    }

    QSettings settings;
    settings.setValue("auth/sessionToken", m_sessionToken);
    settings.setValue("auth/userId", user["id"].toInt());
    settings.setValue("auth/nickname", user["nickname"].toString());
    settings.setValue("auth/avatarPath", user["avatar_path"].toString());

    qDebug() << "[AuthService] Session refreshed from DB for:" << username;
    return true;
}

QVariantMap AuthService::getUserProfile()
{
    if (!isLoggedIn() || !dbConnected()) return QVariantMap();

    // 优先从缓存获取
    QVariantMap user = m_db->queryOne(
        "SELECT id, username, nickname, avatar_path, bio, created_at FROM mm_users WHERE id = ?",
        {m_currentUserId});

    // 附加统计数据
    QVariantMap stats = m_db->queryOne(
        "SELECT play_count, favorite_count, comment_count, total_minutes FROM mm_user_stats WHERE user_id = ?",
        {m_currentUserId});

    if (!stats.isEmpty()) {
        user["play_count"] = stats["play_count"];
        user["favorite_count"] = stats["favorite_count"];
        user["comment_count"] = stats["comment_count"];
        user["total_minutes"] = stats["total_minutes"];
    }

    return user;
}

bool AuthService::updateProfile(const QString &nickname, const QString &bio)
{
    if (!isLoggedIn() || !dbConnected()) return false;

    bool ok = m_db->execute(
        "UPDATE mm_users SET nickname = ?, bio = ? WHERE id = ?",
        {nickname, bio, m_currentUserId});

    if (ok) {
        m_currentNickname = nickname;
        emit authStateChanged(true, m_currentUserId);
    }

    return ok;
}

QVariantList AuthService::getMyComments()
{
    if (!isLoggedIn() || !dbConnected()) return QVariantList();

    return m_db->query(
        "SELECT id, song_title, song_artist, album_art, text, rating, created_at "
        "FROM mm_comments WHERE user_id = ? ORDER BY created_at DESC",
        {m_currentUserId});
}

QVariantMap AuthService::getPlayStats()
{
    if (!isLoggedIn() || !dbConnected()) return QVariantMap();

    QVariantMap stats = m_db->queryOne(
        "SELECT play_count, favorite_count, comment_count, total_minutes "
        "FROM mm_user_stats WHERE user_id = ?",
        {m_currentUserId});

    if (stats.isEmpty()) {
        // 初始化统计记录
        m_db->execute("INSERT IGNORE INTO mm_user_stats (user_id) VALUES (?)", {m_currentUserId});
        return {{"play_count", 0}, {"favorite_count", 0}, {"comment_count", 0}, {"total_minutes", 0}};
    }

    return stats;
}

void AuthService::setCurrentUser(int userId, const QString &username, const QString &nickname, const QString &avatarPath)
{
    m_isLoggedIn = true;
    m_currentUserId = userId;
    m_currentUsername = username;
    m_currentNickname = nickname;
    m_currentAvatarPath = avatarPath;
    emit authStateChanged(true, userId);
}

void AuthService::clearCurrentUser()
{
    m_isLoggedIn = false;
    m_currentUserId = 0;
    m_currentUsername.clear();
    m_currentNickname.clear();
    m_currentAvatarPath.clear();
    m_sessionToken.clear();
    emit authStateChanged(false, 0);
}

QString AuthService::copyAvatarToCache(const QString &sourcePath)
{
    if (sourcePath.isEmpty()) return "";

    // 头像缓存目录
    QString cacheDir = "D:/AI/music-cache/avatars/";
    QDir dir;
    if (!dir.exists(cacheDir)) {
        dir.mkpath(cacheDir);
    }

    // 用用户ID和时间戳生成唯一文件名
    QString ext = QFileInfo(sourcePath).suffix().toLower();
    if (ext != "jpg" && ext != "jpeg" && ext != "png" && ext != "bmp" && ext != "gif") {
        ext = "jpg";
    }
    QString destPath = cacheDir + "user_" + QString::number(m_currentUserId) + "_" +
                       QString::number(QDateTime::currentMSecsSinceEpoch()) + "." + ext;

    // 复制文件到缓存目录
    if (QFile::exists(sourcePath)) {
        // 删除该用户旧的头像文件
        QStringList oldFiles = QDir(cacheDir).entryList(
            QStringList() << ("user_" + QString::number(m_currentUserId) + "_*"),
            QDir::Files);
        for (const QString &oldFile : oldFiles) {
            QFile::remove(cacheDir + oldFile);
        }

        if (QFile::copy(sourcePath, destPath)) {
            qDebug() << "[AuthService] Avatar copied to:" << destPath;
            return destPath;
        } else {
            qWarning() << "[AuthService] Failed to copy avatar from:" << sourcePath;
        }
    } else {
        qWarning() << "[AuthService] Source avatar file not found:" << sourcePath;
    }

    return "";
}

QString AuthService::updateAvatar(const QString &sourcePath)
{
    if (!isLoggedIn() || !dbConnected()) {
        qWarning() << "[AuthService] Cannot update avatar: not logged in or db not connected";
        return "";
    }

    QString cachedPath = copyAvatarToCache(sourcePath);
    if (cachedPath.isEmpty()) {
        return "";
    }

    // 更新数据库
    bool ok = m_db->execute(
        "UPDATE mm_users SET avatar_path = ? WHERE id = ?",
        {cachedPath, m_currentUserId});

    if (ok) {
        m_currentAvatarPath = cachedPath;
        emit authStateChanged(true, m_currentUserId);
        qDebug() << "[AuthService] Avatar updated for user:" << m_currentUsername;
    } else {
        qWarning() << "[AuthService] Failed to update avatar in DB:" << m_db->lastError();
    }

    return cachedPath;
}
