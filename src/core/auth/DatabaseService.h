#ifndef DATABASESERVICE_H
#define DATABASESERVICE_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariantList>
#include <QVariantMap>
#include <QStringList>

/**
 * @brief MySQL 数据库服务 — 连接管理、建表、CRUD
 *
 * 单例模式，通过 AuthService 调用。
 * 使用 QSettings 存储连接配置（host/port/user/password/dbname）。
 */
class DatabaseService : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool connected READ connected NOTIFY connectionChanged)

public:
    explicit DatabaseService(QObject *parent = nullptr);
    ~DatabaseService();

    bool connected() const;

    // 连接配置
    Q_INVOKABLE bool connectToDatabase(const QString &host, int port,
                                        const QString &dbname,
                                        const QString &user, const QString &password);
    Q_INVOKABLE bool disconnectFromDatabase();

    // 表初始化
    Q_INVOKABLE bool initTables();

    // 通用 CRUD
    Q_INVOKABLE bool execute(const QString &sql, const QVariantList &params = QVariantList());
    Q_INVOKABLE QVariantList query(const QString &sql, const QVariantList &params = QVariantList());
    Q_INVOKABLE QVariantMap queryOne(const QString &sql, const QVariantList &params = QVariantList());

    // 获取连接信息
    QString lastError() const;
    QString databaseName() const { return m_dbName; }

signals:
    void connectionChanged(bool connected);
    void errorOccurred(const QString &message);

private:
    QSqlDatabase m_db;
    bool m_connected = false;
    QString m_dbName;
    QString m_lastError;

    bool openConnection(const QString &host, int port,
                        const QString &dbname,
                        const QString &user, const QString &password);
};

#endif // DATABASESERVICE_H
