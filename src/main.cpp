#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QFont>
#include <QDebug>
#include <QFileInfo>
#include <QFile>
#include "bridge/QmlBridge_Full.h"  // 恢复完整版以包含所有Bug修复

int main(int argc, char *argv[])
{
    qDebug() << "========================================";
    qDebug() << "  🎵 MelodyMind v4.0 (MCI Edition)";
    qDebug() << "  音频引擎: Windows MCI API";
    qDebug() << "  编译时间:" << __DATE__ << __TIME__;
    qDebug() << "========================================";
    
    QGuiApplication app(argc, argv);

    app.setApplicationName("MelodyMind");
    app.setApplicationVersion("2.1.0");
    app.setOrganizationName("MelodyMind Team");

    QFont defaultFont = app.font();
    defaultFont.setFamily(QString::fromUtf8("Microsoft YaHei UI"));
    app.setFont(defaultFont);

    qDebug() << "[1] Application created successfully";

    QmlBridge bridge;
    qDebug() << "[2] QmlBridge initialized";

    QQmlApplicationEngine engine;

    // Connect to warning and error signals for debugging
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, [](const QList<QQmlError> &warnings) {
        qWarning() << "[QML WARNINGS]:";
        for (const QQmlError &warning : warnings) {
            qWarning() << "  Line:" << warning.line() 
                      << "  Column:" << warning.column()
                      << "  Message:" << warning.toString();
        }
    });

    // Add local QML import path (for plugins)
    QString appDir = QCoreApplication::applicationDirPath();
    engine.addImportPath(appDir + "/qml");
    qDebug() << "[3] Added import path:" << (appDir + "/qml");

    // Also add system Qt path as fallback
#ifdef Q_OS_WIN
    QString qtPath = qEnvironmentVariable("QTDIR");
    if (qtPath.isEmpty()) {
        qtPath = QCoreApplication::applicationDirPath();
        if (QFile::exists(qtPath + "/../mingw73_64/qml")) {
            qtPath = QFileInfo(qtPath + "/../..").absoluteFilePath() + "/mingw73_64";
        }
    }
    if (!qtPath.isEmpty() && QFile::exists(qtPath + "/qml")) {
        engine.addImportPath(qtPath + "/qml");
        qDebug() << "[4] Added Qt system path:" << (qtPath + "/qml");
    }
#endif

    engine.rootContext()->setContextProperty("qmlBridge", &bridge);
    qDebug() << "[5] Context property set: qmlBridge";
    
    // Try to load QML with detailed error handling
    QString qmlPath = appDir + "/qml/MelodyMind/AppWindow.qml";
    if (QFile::exists(qmlPath)) {
        qDebug() << "[6] Loading external QML:" << qmlPath;
        engine.load(QUrl::fromLocalFile(qmlPath));
    } else {
        qDebug() << "[6] Loading QML: qrc:/qml/AppWindow.qml";
        engine.load(QUrl(QStringLiteral("qrc:/qml/AppWindow.qml")));
    }
    
    // Check for errors immediately after load
    QList<QObject*> rootObjects = engine.rootObjects();
    
    if (!rootObjects.isEmpty()) {
        qDebug() << "[7] SUCCESS! Root objects count:" << rootObjects.size();
        qDebug() << "========================================";
        qDebug() << "  MelodyMind started successfully!";
        qDebug() << "========================================";
        
        // Show the window explicitly
        if (QQuickWindow *window = qobject_cast<QQuickWindow*>(rootObjects.first())) {
            window->show();
            window->raise();
            window->requestActivate();
            qDebug() << "[8] Window shown and activated";
        }
    } else {
        qCritical() << "[ERROR] Failed to load QML interface!";
        qCritical() << "Root objects is empty!";
        
        // Create a message box to show the error to user
        QString errorMsg = "Failed to load QML interface!\n\n"
                         "Possible causes:\n"
                         "1. QML syntax errors in resource files\n"
                         "2. Missing QML components or imports\n"
                         "3. Encoding issues in QML files\n\n"
                         "Check console output for details.";
        
        qCritical() << errorMsg;
        
        return -1;
    }

    return app.exec();
}
