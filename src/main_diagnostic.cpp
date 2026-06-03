#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QDebug>
#include <windows.h>

// 简单的消息框函数
void showMessageBox(const wchar_t* title, const wchar_t* message) {
    MessageBox(NULL, message, title, MB_OK | MB_ICONINFORMATION);
}

int main(int argc, char *argv[])
{
    // 显示诊断消息框（在程序启动最早期）
    showMessageBox(L"MelodyMind 诊断", 
        L"程序即将启动...\n\n如果看到这个对话框，说明C++运行时正常。\n点击确定继续。");
    
    qDebug() << "=== MelodyMind Diagnostic Mode ===";
    qDebug() << "Step 1: Creating QGuiApplication...";
    
    QGuiApplication app(argc, argv);
    
    qDebug() << "Step 2: QGuiApplication created successfully";
    qDebug() << "Step 3: Creating QQmlApplicationEngine...";
    
    QQmlApplicationEngine engine;
    
    // 连接错误信号
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated, 
        [](QObject *obj, const QUrl &objUrl) {
            if (obj) {
                qDebug() << "✅ SUCCESS: QML object created:" << objUrl.toString();
                showMessageBox(L"Success", 
                    QString("QML加载成功！\nURL: %1").arg(objUrl.toString()).toStdWString().c_str());
            }
        });
    
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, 
        [](const QList<QQmlError> &warnings) {
            qWarning() << "[QML WARNING]:";
            for (const QQmlError &warning : warnings) {
                qWarning() << "  Line:" << warning.line() 
                          << "  Message:" << warning.toString();
                showMessageBox(L"QML Warning", 
                    QString("Warning at line %1:\n%2").arg(warning.line()).arg(warning.toString()).toStdWString().c_str());
            }
        });
    
    qDebug() << "Step 4: Loading minimal QML file...";
    
    // 加载最小化测试文件
    engine.load(QUrl(QStringLiteral("qrc:/qml/DiagnosticTest.qml")));
    
    qDebug() << "Step 5: Checking root objects...";
    
    if (engine.rootObjects().isEmpty()) {
        qDebug() << "❌ ERROR: No root objects! QML failed to load!";
        
        showMessageBox(L"Fatal Error", 
            L"QML加载失败！\n\n无法创建根对象。\n请检查控制台输出获取详细信息。\n\n可能原因：\n1. QML语法错误\n2. 缺少必要组件\n3. 资源文件未正确编译");
            
        return -1;
    }
    
    qDebug() << "✅ SUCCESS: Application started successfully!";
    
    return app.exec();
}
