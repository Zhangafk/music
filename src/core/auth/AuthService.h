#ifndef AUTHSERVICE_H
#define AUTHSERVICE_H

#include <QObject>
#include <QVariantMap>
#include <QVariantList>

class DatabaseService;
class CacheManager;
class RedisClient;

/**
 * @brief 认证服务 — 注册、登录、登出、会话管理
 *
 * 密码使用 SHA-256 哈希存储。
 * 会话 token 存储在 Redis（TTL 7天）。
 * 用户信息缓存在 Redis（TTL 1小时）。
 */
class AuthService : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool isLoggedIn READ isLoggedIn NOTIFY authStateChanged)
    Q_PROPERTY(int currentUserId READ currentUserId NOTIFY authStateChanged)
    Q_PROPERTY(QString currentUsername READ currentUsername NOTIFY authStateChanged)
    Q_PROPERTY(QString currentNickname READ currentNickname NOTIFY authStateChanged)
    Q_PROPERTY(QString currentAvatarPath READ currentAvatarPath NOTIFY authStateChanged)
    Q_PROPERTY(bool dbConnected READ dbConnected NOTIFY dbConnectionChanged)

public:
    explicit AuthService(DatabaseService *dbService, CacheManager *cacheManager, QObject *parent = nullptr);

    // 状态
    bool isLoggedIn() const { return m_isLoggedIn; }
    int currentUserId() const { return m_currentUserId; }
    QString currentUsername() const { return m_currentUsername; }
    QString currentNickname() const { return m_currentNickname; }
    QString currentAvatarPath() const { return m_currentAvatarPath; }
    bool dbConnected() const;

    // 认证操作
    Q_INVOKABLE bool connectDatabase(const QString &host, int port,
                                      const QString &dbname,
                                      const QString &user, const QString &password);
    Q_INVOKABLE bool registerUser(const QString &username, const QString &password,
                                   const QString &nickname = "");
    Q_INVOKABLE bool login(const QString &username, const QString &password);
    Q_INVOKABLE bool logout();
    Q_INVOKABLE bool checkSession();

    // 用户信息
    Q_INVOKABLE QVariantMap getUserProfile();
    Q_INVOKABLE bool updateProfile(const QString &nickname, const QString &bio);
    Q_INVOKABLE QString updateAvatar(const QString &sourcePath);
    Q_INVOKABLE QVariantList getMyComments();
    Q_INVOKABLE QVariantMap getPlayStats();

    // 密码工具
    Q_INVOKABLE QString hashPassword(const QString &password) const;

signals:
    void authStateChanged(bool loggedIn, int userId);
    void dbConnectionChanged(bool connected);
    void registerSuccess(const QString &username);
    void registerFailed(const QString &reason);
    void loginSuccess(const QString &username);
    void loginFailed(const QString &reason);

private:
    void setCurrentUser(int userId, const QString &username, const QString &nickname, const QString &avatarPath);
    void clearCurrentUser();
    QString generateSessionToken() const;
    QString copyAvatarToCache(const QString &sourcePath);
    bool refreshSessionFromDB(const QString &username);

    DatabaseService *m_db = nullptr;
    CacheManager *m_cache = nullptr;

    bool m_isLoggedIn = false;
    int m_currentUserId = 0;
    QString m_currentUsername;
    QString m_currentNickname;
    QString m_currentAvatarPath;
    QString m_sessionToken;
};

#endif // AUTHSERVICE_H
