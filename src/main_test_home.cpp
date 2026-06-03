#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QDebug>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    
    qDebug() << "[TEST-HOME] Loading AppWindow_TestHome.qml...";
    
    engine.load(QUrl(QStringLiteral("qrc:/qml/AppWindow_TestHome.qml")));
    
    if (engine.rootObjects().isEmpty()) {
        qDebug() << "[TEST-HOME] ❌ Failed!";
        return -1;
    }
    
    qDebug() << "[TEST-HOME] ✅ Success!";
    return app.exec();
}
