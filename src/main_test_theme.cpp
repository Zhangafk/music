#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QDebug>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    
    qDebug() << "[TEST-THEME] Loading AppWindow_TestTheme.qml...";
    
    engine.load(QUrl(QStringLiteral("qrc:/qml/AppWindow_TestTheme.qml")));
    
    if (engine.rootObjects().isEmpty()) {
        qDebug() << "[TEST-THEME] ❌ Failed!";
        return -1;
    }
    
    qDebug() << "[TEST-THEME] ✅ Success!";
    return app.exec();
}
