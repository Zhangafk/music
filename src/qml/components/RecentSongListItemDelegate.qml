import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

Rectangle {
    id: songListItem
    height: themeManager.listItemHeight
    radius: themeManager.radiusButton
    color: "transparent"
    
    border.color: mouseArea.containsMouse ? themeManager.borderColor : "transparent"
    border.width: 1
    
    Behavior on color { ColorAnimation { duration: 100 } }
    
    states: [
        State {
            name: "hovered"
            when: mouseArea.containsMouse
            
            PropertyChanges { target: songListItem; color: themeManager.backgroundTertiary }
        },
        State {
            name: "pressed"
            when: mouseArea.pressed
            
            PropertyChanges { target: songListItem; color: themeManager.surfaceColor }
        }
    ]
    
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: themeManager.paddingNormal
        anchors.rightMargin: themeManager.paddingNormal
        
        Text {
            text: isPlaying ? "🎵" : String(model.index + 1).padStart(2, '0')
            font.pixelSize: themeManager.fontSizeBody
            color: isPlaying ? themeManager.accent : themeManager.textMuted
            Layout.preferredWidth: 32
            horizontalAlignment: Qt.AlignHCenter
        }
        
        Text {
            text: model.title || "未知歌曲"
            font.pixelSize: themeManager.fontSizeBody
            font.weight: Font.Medium
            color: themeManager.textPrimary
            elide: Text.ElideRight
            Layout.fillWidth: true
            maximumLineCount: 1
        }
        
        Text {
            text: model.artist || "未知艺术家"
            font.pixelSize: themeManager.fontSizeSmall
            color: themeManager.textSecondary
            elide: Text.ElideRight
            Layout.preferredWidth: 140
            maximumLineCount: 1
        }
        
        Text {
            text: model.album || ""
            font.pixelSize: themeManager.fontSizeSmall
            color: themeManager.textMuted
            elide: Text.ElideRight
            Layout.preferredWidth: 120
            maximumLineCount: 1
            visible: model.album !== undefined && model.album !== ""
        }
        
        Text {
            text: formatDuration(model.duration || 0)
            font.pixelSize: themeManager.fontSizeTiny
            color: themeManager.textMuted
            Layout.preferredWidth: 45
            horizontalAlignment: Qt.AlignRight
        }
        
        RowLayout {
            spacing: 4
            Layout.preferredWidth: 80
            
            Button {
                text: "❤"
                implicitWidth: 28
                implicitHeight: 28
                flat: true
                checkable: true
                checked: model.isLiked || false
                
                ToolTip.text: qsTr("收藏")
                ToolTip.visible: hovered
            }
            
            Button {
                text: "+"
                implicitWidth: 28
                implicitHeight: 28
                flat: true
                
                onClicked: {}
                
                ToolTip.text: qsTr("添加到歌单")
                ToolTip.visible: hovered
            }
            
            Button {
                text: "⋯"
                implicitWidth: 28
                implicitHeight: 28
                flat: true
                
                onClicked: {}
                
                ToolTip.text: qsTr("更多操作")
                ToolTip.visible: hovered
            }
        }
    }
    
    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.DoubleClickedButton
        
        onClicked: {}
        onDoubleClicked: {}
        
        cursorShape: Qt.PointingHandCursor
    }
    
    property bool isPlaying: false
    
    function formatDuration(seconds) {
        if (!seconds) return "00:00"
        var mins = Math.floor(seconds / 60)
        var secs = Math.floor(seconds % 60)
        return (mins < 10 ? "0" : "") + mins + ":" + (secs < 10 ? "0" : "") + secs
    }
}
