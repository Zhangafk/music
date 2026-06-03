#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QDebug>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    
    qDebug() << "[TEST] Loading AppWindow_TestBasic.qml...";
    
    engine.load(QUrl(QStringLiteral("qrc:/qml/AppWindow_TestBasic.qml")));
    
    if (engine.rootObjects().isEmpty()) {
        qDebug() << "[TEST] ❌ Failed to load!";
        return -1;
    }
    
    qDebug() << "[TEST] ✅ Success!";
    return app.exec();
}
