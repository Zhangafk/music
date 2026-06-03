#include "RedisClient.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>

// ========== 构造/析构 ==========

RedisClient::RedisClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
{
    connect(m_socket, &QTcpSocket::connected, this, &RedisClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &RedisClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &RedisClient::onReadyRead);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, &RedisClient::onError);

    QTimer::singleShot(5000, this, [this]() {
        if (m_socket->state() == QAbstractSocket::ConnectingState) {
            m_socket->abort();
            qWarning() << "[Redis] Connection timeout (5s)";
        }
    });
}

RedisClient::~RedisClient()
{
    disconnectFromHost();
}

// ========== 连接管理 ==========

void RedisClient::connectToHost(const QString &host, int port)
{
    if (m_connected) disconnectFromHost();
    m_host = host;
    m_port = port;
    qDebug() << "[Redis] Connecting to" << host << ":" << port;
    m_socket->connectToHost(host, port);
}

void RedisClient::disconnectFromHost()
{
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->disconnectFromHost();
    m_commandQueue.clear();
    m_isExecuting = false;
    m_readBuffer.clear();
}

bool RedisClient::isConnected() const { return m_connected; }

void RedisClient::onConnected()
{
    m_connected = true;
    qDebug() << "[Redis] Connected to" << m_host << ":" << m_port;
    emit connectionStateChanged(true);
    if (!m_password.isEmpty()) auth(m_password);
}

void RedisClient::onDisconnected()
{
    m_connected = false;
    m_isExecuting = false;
    qDebug() << "[Redis] Disconnected";
    emit connectionStateChanged(false);
}

void RedisClient::onError(QAbstractSocket::SocketError socketError)
{
    Q_UNUSED(socketError)
    QString err = m_socket->errorString();
    // 首次连接被拒绝是常见情况（用户未安装Redis），降级为debug避免恐慌
    if (!m_connected && (err.contains("refused") || err.contains("拒绝"))) {
        qDebug() << "[Redis] Not available (no local Redis server):" << err;
    } else {
        qWarning() << "[Redis] Error:" << err;
    }
    emit errorOccurred(err);
    while (!m_commandQueue.isEmpty()) {
        auto cmd = m_commandQueue.dequeue();
        if (cmd.callback) cmd.callback(QVariant());
    }
}

// ========== RESP 协议编码 ==========

QByteArray RedisClient::encodeCommand(const QStringList &args)
{
    QByteArray cmd;
    cmd += "*" + QByteArray::number(args.size()) + "\r\n";
    for (const QString &arg : args) {
        QByteArray data = arg.toUtf8();
        cmd += "$" + QByteArray::number(data.size()) + "\r\n" + data + "\r\n";
    }
    return cmd;
}

// ========== RESP 协议解码 ==========

void RedisClient::onReadyRead()
{
    m_readBuffer.append(m_socket->readAll());
    while (!m_readBuffer.isEmpty()) {
        if (m_commandQueue.isEmpty()) { m_readBuffer.clear(); break; }
        int savedPos = m_readBuffer.size();
        try {
            QVariant response = parseResponse();
            auto cmd = m_commandQueue.dequeue();
            m_isExecuting = !m_commandQueue.isEmpty();
            if (cmd.callback) cmd.callback(response);
            if (cmd.args.size() >= 2 && cmd.args[0].toUpper() == "GET") {
                (response.isNull() || response.toString().isEmpty()) ? m_missCount++ : m_hitCount++;
                emit statsChanged();
            }
            emit commandExecuted(cmd.args.value(0, ""), true);
        } catch (...) {
            m_readBuffer.resize(savedPos);
            break;
        }
    }
}

QVariant RedisClient::parseResponse()
{
    if (m_readBuffer.isEmpty()) throw std::runtime_error("No data");
    char type = m_readBuffer.at(0);
    m_readBuffer.remove(0, 1);
    switch (type) {
    case '+': return parseBulkString();
    case '-': { QString err = parseBulkString(); qWarning() << "[Redis] Error:" << err; return QVariant(); }
    case ':': return (qlonglong)parseInteger();
    case '$': return parseBulkString();
    case '*': { qlonglong c = parseInteger(); return c < 0 ? QVariant() : parseArray((int)c); }
    default: throw std::runtime_error("Unknown RESP type");
    }
}

QString RedisClient::parseBulkString()
{
    int crlf = m_readBuffer.indexOf("\r\n");
    if (crlf < 0) throw std::runtime_error("Incomplete");
    QByteArray header = m_readBuffer.left(crlf);
    m_readBuffer.remove(0, crlf + 2);
    bool ok; qlonglong len = header.toLongLong(&ok);
    if (!ok) return QString::fromUtf8(header);
    if (len < 0) return QString();
    if (m_readBuffer.size() < (int)len + 2) throw std::runtime_error("Incomplete data");
    QString r = QString::fromUtf8(m_readBuffer.left((int)len));
    m_readBuffer.remove(0, (int)len + 2);
    return r;
}

qlonglong RedisClient::parseInteger()
{
    int crlf = m_readBuffer.indexOf("\r\n");
    if (crlf < 0) throw std::runtime_error("Incomplete");
    QByteArray d = m_readBuffer.left(crlf);
    m_readBuffer.remove(0, crlf + 2);
    bool ok; qlonglong r = d.toLongLong(&ok);
    if (!ok) throw std::runtime_error("Invalid int");
    return r;
}

QVariantList RedisClient::parseArray(int count)
{
    QVariantList r;
    for (int i = 0; i < count; ++i) r.append(parseResponse());
    return r;
}

// ========== 命令发送 ==========

void RedisClient::sendCommand(const QStringList &args)
{
    if (!m_connected) { emit errorOccurred("Not connected"); return; }
    m_socket->write(encodeCommand(args));
    m_socket->flush();
}

void RedisClient::sendQueuedCommands()
{
    if (m_isExecuting || m_commandQueue.isEmpty()) return;
    QByteArray batch; int n = 0;
    while (!m_commandQueue.isEmpty() && n < 20) {
        auto cmd = m_commandQueue.head();
        if (!cmd.callback || cmd.args.size() < 2) break;
        batch += encodeCommand(cmd.args);
        m_commandQueue.dequeue(); n++;
    }
    if (n > 0) { m_isExecuting = true; m_socket->write(batch); m_socket->flush(); }
}

// ========== 公共 API ==========

void RedisClient::auth(const QString &password)
{
    m_password = password;
    sendCommand(QStringList() << "AUTH" << password);
}

void RedisClient::get(const QString &key, std::function<void(const QVariant &)> cb)
{
    PendingCommand c; c.args = QStringList() << "GET" << key; c.callback = cb;
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

void RedisClient::set(const QString &key, const QString &value, int exp)
{
    PendingCommand c;
    c.args = exp > 0 ? (QStringList() << "SET" << key << value << "EX" << QString::number(exp))
                     : (QStringList() << "SET" << key << value);
    c.callback = nullptr;
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

void RedisClient::set(const QString &key, const QVariantList &value, int exp)
{
    QJsonDocument doc(QJsonArray::fromVariantList(value));
    setJson(key, doc.toJson(QJsonDocument::Compact), exp);
}

void RedisClient::setJson(const QString &key, const QVariant &data, int exp)
{
    QJsonDocument doc = QJsonDocument::fromVariant(data);
    if (doc.isNull()) { set(key, data.toString(), exp); return; }
    QByteArray json = doc.toJson(QJsonDocument::Compact);
    PendingCommand c;
    c.args = exp > 0 ? (QStringList() << "SET" << key << QString::fromUtf8(json) << "EX" << QString::number(exp))
                     : (QStringList() << "SET" << key << QString::fromUtf8(json));
    c.callback = nullptr;
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

void RedisClient::getJson(const QString &key, std::function<void(const QVariant &)> cb)
{
    get(key, [cb](const QVariant &raw) {
        if (raw.isNull()) { cb(QVariant()); return; }
        QString s = raw.toString();
        if (s.isEmpty()) { cb(QVariant()); return; }
        QJsonParseError e; QJsonDocument d = QJsonDocument::fromJson(s.toUtf8(), &e);
        if (e.error == QJsonParseError::NoError) {
            cb(d.isArray() ? QVariant(d.array().toVariantList()) : d.isObject() ? QVariant(d.object().toVariantMap()) : QVariant(s));
        } else cb(s);
    });
}

void RedisClient::del(const QString &key)
{
    PendingCommand c; c.args = QStringList() << "DEL" << key; c.callback = nullptr;
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

void RedisClient::exists(const QString &key, std::function<void(bool)> cb)
{
    PendingCommand c; c.args = QStringList() << "EXISTS" << key;
    c.callback = [cb](const QVariant &r) { cb(r.toInt() > 0); };
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

void RedisClient::expire(const QString &key, int sec)
{
    PendingCommand c; c.args = QStringList() << "EXPIRE" << key << QString::number(sec); c.callback = nullptr;
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

void RedisClient::ttl(const QString &key, std::function<void(int)> cb)
{
    PendingCommand c; c.args = QStringList() << "TTL" << key;
    c.callback = [cb](const QVariant &r) { cb(r.toInt()); };
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

void RedisClient::ping()
{
    PendingCommand c; c.args = QStringList() << "PING";
    c.callback = [](const QVariant &r) { qDebug() << "[Redis] PONG:" << r.toString(); };
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

void RedisClient::flushdb()
{
    PendingCommand c; c.args = QStringList() << "FLUSHDB";
    c.callback = [](const QVariant &) { qDebug() << "[Redis] FLUSHDB done"; };
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

// ========== Hash ==========

void RedisClient::hset(const QString &key, const QString &field, const QString &value)
{
    PendingCommand c; c.args = QStringList() << "HSET" << key << field << value; c.callback = nullptr;
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

void RedisClient::hget(const QString &key, const QString &field, std::function<void(const QString &)> cb)
{
    PendingCommand c; c.args = QStringList() << "HGET" << key << field;
    c.callback = [cb](const QVariant &r) { cb(r.toString()); };
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

void RedisClient::hgetall(const QString &key, std::function<void(const QVariantMap &)> cb)
{
    PendingCommand c; c.args = QStringList() << "HGETALL" << key;
    c.callback = [cb](const QVariant &r) {
        QVariantMap m; QVariantList l = r.toList();
        for (int i = 0; i+1 < l.size(); i+=2) m[l[i].toString()] = l[i+1];
        cb(m);
    };
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

void RedisClient::hdel(const QString &key, const QString &field)
{
    PendingCommand c; c.args = QStringList() << "HDEL" << key << field; c.callback = nullptr;
    m_commandQueue.enqueue(c); sendQueuedCommands();
}

// ========== 批量操作 ==========

void RedisClient::setBatch(const QMap<QString, QString> &kv, int exp)
{
    for (auto it = kv.begin(); it != kv.end(); ++it) {
        PendingCommand c;
        c.args = exp > 0 ? (QStringList() << "SET" << it.key() << it.value() << "EX" << QString::number(exp))
                         : (QStringList() << "SET" << it.key() << it.value());
        c.callback = nullptr;
        m_commandQueue.enqueue(c);
    }
    sendQueuedCommands();
}

void RedisClient::getBatch(const QStringList &keys, std::function<void(const QMap<QString, QVariant> &)> cb)
{
    QStringList args = QStringList() << "MGET" << keys;
    PendingCommand c; c.args = args;
    c.callback = [cb, keys](const QVariant &r) {
        QMap<QString, QVariant> m; QVariantList v = r.toList();
        for (int i = 0; i < keys.size() && i < v.size(); ++i) m[keys[i]] = v[i];
        cb(m);
    };
    m_commandQueue.enqueue(c); sendQueuedCommands();
}
