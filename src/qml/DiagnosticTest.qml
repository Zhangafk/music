import QtQuick 2.12
import QtQuick.Controls 2.12

ApplicationWindow {
    visible: true
    width: 800
    height: 600
    title: "MelodyMind - Diagnostic Test"
    
    color: "#1a1a2e"
    
    Text {
        anchors.centerIn: parent
        text: "✅ MelodyMind 启动成功！\n\n如果你看到这个窗口，\n说明基础框架正常工作。"
        font.pixelSize: 20
        color: "white"
        horizontalAlignment: Text.AlignHCenter
    }
    
    Component.onCompleted: {
        console.log("[DIAGNOSTIC] ✅ Window loaded successfully!")
    }
}
