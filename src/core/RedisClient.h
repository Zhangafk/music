#ifndef REDISCLIENT_H
#define REDISCLIENT_H

#include <QObject>
#include <QTcpSocket>
#include <QQueue>
#include <QVariant>
#include <QJsonDocument>
#include <functional>

/**
 * @brief 轻量级 Redis 客户端，基于 RESP 协议
 *
 * 使用异步方式与 Redis 通信，支持 pipeline 批量操作。
 * 适用于 Qt 5.12+ 环境。
 *
 * 用法示例:
 *   auto redis = new RedisClient(this);
 *   redis->connectToHost("192.168.142.129", 6379);
 *   redis->set("key", "value", 3600);  // 带 TTL
 *   redis->get("key", [](const QVariant &val) { ... });
 */
class RedisClient : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionStateChanged)
    Q_PROPERTY(QString host READ host WRITE setHost NOTIFY hostChanged)
    Q_PROPERTY(int port READ port WRITE setPort NOTIFY portChanged)
    Q_PROPERTY(bool available READ available NOTIFY connectionStateChanged)

public:
    explicit RedisClient(QObject *parent = nullptr);
    ~RedisClient();

    // 连接管理
    Q_INVOKABLE void connectToHost(const QString &host = "127.0.0.1", int port = 6379);
    Q_INVOKABLE void disconnectFromHost();
    Q_INVOKABLE bool isConnected() const;
    bool available() const { return m_connected && !m_host.isEmpty(); }
    QString host() const { return m_host; }
    int port() const { return m_port; }
    void setHost(const QString &h) { m_host = h; emit hostChanged(); }
    void setPort(int p) { m_port = p; emit portChanged(); }

    // 认证（如有密码）
    Q_INVOKABLE void auth(const QString &password);

    // 基础操作（异步回调）
    void get(const QString &key, std::function<void(const QVariant &)> callback);
    void set(const QString &key, const QString &value, int expireSeconds = 0);
    void set(const QString &key, const QVariantList &value, int expireSeconds = 0);
    void del(const QString &key);
    void exists(const QString &key, std::function<void(bool)> callback);
    void expire(const QString &key, int seconds);
    void ttl(const QString &key, std::function<void(int)> callback);
    void ping();
    void flushdb();  // 清空数据库（慎用）

    // JSON 辅助方法
    void setJson(const QString &key, const QVariant &data, int expireSeconds = 0);
    void getJson(const QString &key, std::function<void(const QVariant &)> callback);

    // Hash 操作
    void hset(const QString &key, const QString &field, const QString &value);
    void hget(const QString &key, const QString &field, std::function<void(const QString &)> callback);
    void hgetall(const QString &key, std::function<void(const QVariantMap &)> callback);
    void hdel(const QString &key, const QString &field);

    // 批量操作（pipeline）
    void setBatch(const QMap<QString, QString> &kvPairs, int expireSeconds = 0);
    void getBatch(const QStringList &keys, std::function<void(const QMap<QString, QVariant> &)> callback);

    // 统计信息
    Q_INVOKABLE int hitCount() const { return m_hitCount; }
    Q_INVOKABLE int missCount() const { return m_missCount; }
    Q_INVOKABLE void resetStats() { m_hitCount = 0; m_missCount = 0; }

signals:
    void connectionStateChanged(bool connected);
    void hostChanged();
    void portChanged();
    void errorOccurred(const QString &error);
    void commandExecuted(const QString &command, bool success);
    void statsChanged();

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError socketError);

private:
    // RESP 协议编解码
    QByteArray encodeCommand(const QStringList &args);
    QVariant parseResponse();
    QString parseBulkString();
    qlonglong parseInteger();
    QVariantList parseArray(int count);
    QVariantList parseSimpleStringOrError();

    void sendCommand(const QStringList &args);
    void sendQueuedCommands();

    QTcpSocket *m_socket;
    bool m_connected = false;
    QString m_host;
    int m_port = 6379;
    QString m_password;

    // 回调队列
    struct PendingCommand {
        QStringList args;
        std::function<void(const QVariant &)> callback;  // 可为空
    };
    QQueue<PendingCommand> m_commandQueue;
    bool m_isExecuting = false;

    // 接收缓冲区
    QByteArray m_readBuffer;

    // 统计
    int m_hitCount = 0;
    int m_missCount = 0;
};

#endif // REDISCLIENT_H
