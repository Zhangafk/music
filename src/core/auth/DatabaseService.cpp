#include "DatabaseService.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QSettings>
#include <QDebug>
#include <QUuid>
#include <QCoreApplication>

DatabaseService::DatabaseService(QObject *parent)
    : QObject(parent)
{
    qDebug() << "[DatabaseService] Initialized";
}

DatabaseService::~DatabaseService()
{
    if (m_connected) {
        disconnectFromDatabase();
    }
}

bool DatabaseService::connected() const
{
    return m_connected && m_db.isOpen();
}

bool DatabaseService::connectToDatabase(const QString &host, int port,
                                        const QString &dbname,
                                        const QString &user, const QString &password)
{
    if (m_connected) {
        qDebug() << "[DatabaseService] Already connected, closing old connection";
        disconnectFromDatabase();
    }

    qDebug() << "[DatabaseService] Connecting to" << host << ":" << port << "db:" << dbname;

    m_db = QSqlDatabase::addDatabase("QMYSQL", "melodymind");
    m_db.setHostName(host);
    m_db.setPort(port);
    m_db.setDatabaseName(dbname);
    m_db.setUserName(user);
    m_db.setPassword(password);
    m_db.setConnectOptions("MYSQL_OPT_RECONNECT=1");

    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        qWarning() << "[DatabaseService] Connection failed:" << m_lastError;
        emit errorOccurred(m_lastError);
        m_connected = false;
        emit connectionChanged(false);
        return false;
    }

    m_connected = true;
    m_dbName = dbname;
    qDebug() << "[DatabaseService] Connected successfully to" << dbname;

    // 保存连接配置
    QSettings settings;
    settings.setValue("db/host", host);
    settings.setValue("db/port", port);
    settings.setValue("db/name", dbname);
    settings.setValue("db/user", user);
    // 密码不保存到明文（可选）

    emit connectionChanged(true);
    return true;
}

bool DatabaseService::disconnectFromDatabase()
{
    if (m_db.isOpen()) {
        m_db.close();
        qDebug() << "[DatabaseService] Disconnected";
    }
    m_connected = false;
    emit connectionChanged(false);
    return true;
}

bool DatabaseService::initTables()
{
    if (!connected()) {
        qWarning() << "[DatabaseService] Cannot init tables: not connected";
        return false;
    }

    qDebug() << "[DatabaseService] Initializing tables...";

    // 用户表
    execute(R"(
        CREATE TABLE IF NOT EXISTS mm_users (
            id          INT AUTO_INCREMENT PRIMARY KEY,
            username    VARCHAR(32)  UNIQUE NOT NULL,
            password    VARCHAR(64)  NOT NULL,
            nickname    VARCHAR(32)  DEFAULT '',
            avatar_path VARCHAR(256) DEFAULT '',
            bio         VARCHAR(200) DEFAULT '',
            created_at  DATETIME     DEFAULT CURRENT_TIMESTAMP,
            updated_at  DATETIME     DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4
    )");

    // 用户统计表
    execute(R"(
        CREATE TABLE IF NOT EXISTS mm_user_stats (
            user_id         INT PRIMARY KEY,
            play_count      INT DEFAULT 0,
            favorite_count  INT DEFAULT 0,
            comment_count   INT DEFAULT 0,
            total_minutes   INT DEFAULT 0,
            FOREIGN KEY (user_id) REFERENCES mm_users(id) ON DELETE CASCADE
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4
    )");

    // 评论表
    execute(R"(
        CREATE TABLE IF NOT EXISTS mm_comments (
            id          INT AUTO_INCREMENT PRIMARY KEY,
            user_id     INT NOT NULL,
            song_title  VARCHAR(128),
            song_artist VARCHAR(128),
            album_art   VARCHAR(256) DEFAULT '',
            text        TEXT NOT NULL,
            rating      TINYINT DEFAULT 0,
            created_at  DATETIME DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY (user_id) REFERENCES mm_users(id) ON DELETE CASCADE
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4
    )");

    qDebug() << "[DatabaseService] Tables initialized";
    return true;
}

bool DatabaseService::execute(const QString &sql, const QVariantList &params)
{
    if (!connected()) return false;

    QSqlQuery query(m_db);
    query.prepare(sql);

    for (int i = 0; i < params.size(); i++) {
        query.bindValue(i, params[i]);
    }

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        qWarning() << "[DatabaseService] execute failed:" << m_lastError << "SQL:" << sql;
        emit errorOccurred(m_lastError);
        return false;
    }

    return true;
}

QVariantList DatabaseService::query(const QString &sql, const QVariantList &params)
{
    QVariantList results;

    if (!connected()) return results;

    QSqlQuery q(m_db);
    q.prepare(sql);

    for (int i = 0; i < params.size(); i++) {
        q.bindValue(i, params[i]);
    }

    if (!q.exec()) {
        m_lastError = q.lastError().text();
        qWarning() << "[DatabaseService] query failed:" << m_lastError;
        emit errorOccurred(m_lastError);
        return results;
    }

    while (q.next()) {
        QVariantMap row;
        for (int i = 0; i < q.record().count(); i++) {
            row[q.record().fieldName(i)] = q.value(i);
        }
        results.append(row);
    }

    return results;
}

QVariantMap DatabaseService::queryOne(const QString &sql, const QVariantList &params)
{
    QVariantList results = query(sql, params);
    if (results.isEmpty()) return QVariantMap();
    return results[0].toMap();
}

QString DatabaseService::lastError() const
{
    return m_lastError;
}
