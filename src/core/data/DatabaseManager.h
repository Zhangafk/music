#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QString>
#include <QList>
#include <QPair>

class QSqlDatabase;
class QSqlQuery;

class DatabaseManager : public QObject {
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();
    
    bool initialize(const QString &dbPath = "");
    bool isInitialized() const;
    QString databasePath() const;
    
    bool executeMigration();
    int schemaVersion() const;
    bool backup(const QString &backupPath);
    bool restore(const QString &backupPath);
    
    static QStringList getSchemaSQL();
    static QStringList getIndexSQL();

signals:
    void databaseOpened();
    void migrationCompleted(bool success);
    void errorOccurred(const QString &error);

private:
    QSqlDatabase *m_db = nullptr;
    bool configureWALMode();
    bool createTables();
    bool createIndexes();
    bool runMigrations();
};

#endif // DATABASEMANAGER_H
