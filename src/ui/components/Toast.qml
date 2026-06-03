import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.12

Rectangle {
    id: toast
    width: 340
    height: 56
    radius: 10
    
    property string message: ""
    property string type: "success"
    property int duration: 2500
    property bool isActive: false
    
    readonly property color bgColor: 
        type === "success" ? "#4caf50" :
        type === "warning" ? "#ff9800" :
        type === "error" ? "#f44336" : "#2196f3"
    
    readonly property string iconText:
        type === "success" ? "✓" :
        type === "warning" ? "⚠" :
        type === "error" ? "✕" : "ℹ"
    
    color: bgColor
    opacity: 0
    visible: opacity > 0
    
    anchors.horizontalCenter: parent.horizontalCenter
    z: 1000
    
    Behavior on opacity {
        NumberAnimation { duration: 300; easing.type: Easing.InOutQuad }
    }
    
    RowLayout {
        anchors.centerIn: parent
        spacing: 14
        
        Text {
            text: toast.iconText
            font.pixelSize: 22
            font.weight: Font.Bold
            color: "white"
            Layout.alignment: Qt.AlignVCenter
        }
        
        Text {
            text: toast.message
            font.pixelSize: 15
            font.weight: Font.Medium
            color: "white"
            elide: Text.ElideMiddle
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            wrapMode: Text.Wrap
            maximumLineCount: 2
        }
    }
    
    function show(msg, msgType, dur) {
        toast.message = msg || ""
        toast.type = msgType || "success"
        toast.duration = dur || 2500
        toast.isActive = true
        toast.opacity = 1
        
        hideTimer.restart()
    }
    
    function hide() {
        toast.isActive = false
        toast.opacity = 0
    }
    
    Timer {
        id: hideTimer
        interval: toast.duration - 600
        onTriggered: toast.hide()
    }
}
