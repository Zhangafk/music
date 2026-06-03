#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDebug>
#include "bridge/QmlBridge_Full.h"

int main(int argc, char *argv[])
{
    qDebug() << "[FULL-TEST] === MelodyMind Full Integration Test ===";
    
    QGuiApplication app(argc, argv);
    
    qDebug() << "[FULL-TEST] [1] Creating QmlBridge...";
    QmlBridge bridge;
    qDebug() << "[FULL-TEST] [2] QmlBridge created successfully";
    
    QQmlApplicationEngine engine;
    
    // 连接错误信号
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, [](const QList<QQmlError> &warnings) {
        for (const QQmlError &w : warnings) {
            qWarning() << "[QML WARNING]" << w.line() << ":" << w.toString();
        }
    });
    
    qDebug() << "[FULL-TEST] [3] Registering qmlBridge to QML context...";
    engine.rootContext()->setContextProperty("qmlBridge", &bridge);
    qDebug() << "[FULL-TEST] [4] qmlBridge registered";
    
    qDebug() << "[FULL-TEST] [5] Loading AppWindow.qml...";
    engine.load(QUrl(QStringLiteral("qrc:/qml/AppWindow.qml")));
    
    if (engine.rootObjects().isEmpty()) {
        qCritical() << "[FULL-TEST] ❌ FAILED: No root objects!";
        return -1;
    }
    
    qDebug() << "[FULL-TEST] ✅ SUCCESS: Application started with full QmlBridge!";
    return app.exec();
}
