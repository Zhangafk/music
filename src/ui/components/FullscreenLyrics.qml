import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.12

Item {
    id: fullscreenLyrics
    visible: qmlBridge.isFullscreenLyrics
    anchors.fill: parent
    z: 999
    
    property int fontSize: 48
    property bool showControls: true
    
    Rectangle {
        id: bgLayer
        anchors.fill: parent
        color: "#000000"
        
        Image {
            id: coverArt
            source: ""
            anchors.fill: parent
            fillMode: Image.PreserveAspectCrop
            opacity: 0.25
        }
    }
    
    Column {
        anchors.centerIn: parent
        spacing: 24
        
        Text {
            text: qmlBridge.previousLyricLine || ""
            font.pixelSize: fullscreenLyrics.fontSize * 0.75
            color: "#ffffff88"
            horizontalAlignment: Text.AlignHCenter
            
            opacity: 0.7
            Behavior on opacity { NumberAnimation { duration: 500 } }
        }
        
        Text {
            text: qmlBridge.currentLyricLine || "暂无歌词"
            font.pixelSize: fullscreenLyrics.fontSize
            font.weight: Font.Bold
            color: "#ffffff"
            horizontalAlignment: Text.AlignHCenter
            
            Behavior on font.pixelSize {
                NumberAnimation { duration: 300; easing.type: Easing.OutCubic }
            }
        }
        
        Text {
            text: qmlBridge.nextLyricLine || ""
            font.pixelSize: fullscreenLyrics.fontSize * 0.75
            color: "#ffffff88"
            horizontalAlignment: Text.AlignHCenter
            
            opacity: 0.7
            Behavior on opacity { NumberAnimation { duration: 500 } }
        }
    }
    
    Rectangle {
        id: controlBar
        anchors.bottom: parent.bottom
        width: parent.width
        height: 90
        color: "#ffffff08"
        visible: mouseArea.containsMouse || !autoHideTimer.running
        
        Behavior on opacity {
            NumberAnimation { duration: 300 }
        }
        
        ColumnLayout {
            anchors.centerIn: parent
            spacing: 12
            
            Text {
                text: (qmlBridge.currentSongTitle || "未知曲目") + " - " + (qmlBridge.currentSongArtist || "")
                font.pixelSize: 16
                color: "#ffffffcc"
                horizontalAlignment: Text.AlignHCenter
            }
            
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 24
                
                Button {
                    text: "A- 字体缩小"
                    onClicked: fullscreenLyrics.fontSize = Math.max(28, fontSize - 6)
                    background: Rectangle { radius: 6; color: "#ffffff22"; border.color: "#ffffff44" }
                    contentItem: Text { text: parent.text; font.pixelSize: 13; color: "white"; horizontalAlignment: Text.AlignHCenter }
                }
                
                Button {
                    text: "字体+ 放大"
                    onClicked: fullscreenLyrics.fontSize = Math.min(80, fontSize + 6)
                    background: Rectangle { radius: 6; color: "#ffffff22"; border.color: "#ffffff44" }
                    contentItem: Text { text: parent.text; font.pixelSize: 13; color: "white"; horizontalAlignment: Text.AlignHCenter }
                }
                
                Button {
                    text: "ESC 退出全屏"
                    onClicked: qmlBridge.setFullscreenLyrics(false)
                    background: Rectangle { radius: 6; color: themeManager.accent }
                    contentItem: Text { text: parent.text; font.pixelSize: 13; color: "white"; horizontalAlignment: Text.AlignHCenter }
                }
            }
        }
    }
    
    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.NoButton
        
        onExited: autoHideTimer.restart()
        onEntered: controlBar.visible = true
    }
    
    Timer {
        id: autoHideTimer
        interval: 4000
        onTriggered: controlBar.visible = false
    }
    
    Keys.onEscapePressed: qmlBridge.setFullscreenLyrics(false)
}
