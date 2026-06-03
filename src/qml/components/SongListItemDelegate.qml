import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

ItemDelegate {
    id: songListItem
    
    property int index: 0
    property string title: ""
    property string artist: ""
    property string album: ""
    property string duration: ""
    property bool isPlaying: false
    property bool isSelected: false
    property bool showCheckbox: true
    property var songData: ({})
    
    signal doubleClicked(int index)
    signal rightClicked(int index, real x, real y)
    signal toggled(int index, bool checked)
    signal showDetailRequested(int index)
    
    height: themeManager.listItemWidth
    width: parent ? parent.width : 600
    
    background: Rectangle {
        radius: themeManager.radiusButton
        color: {
            if (songListItem.pressed) return themeManager.surfaceColor
            if (songListItem.hovered || songListItem.isPlaying) return themeManager.backgroundTertiary
            if (songListItem.isSelected) return Qt.rgba(themeManager.accent.r, themeManager.accent.g, themeManager.accent.b, 0.1)
            return "transparent"
        }
        
        Behavior on color {
            ColorAnimation { duration: 100 }
        }
        
        Rectangle {
            width: 3
            height: parent.height
            radius: 1.5
            visible: songListItem.isPlaying
            color: themeManager.accent
            
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
        }
    }
    
    contentItem: RowLayout {
        spacing: themeManager.spacingMedium
        
        CheckBox {
            visible: songListItem.showCheckbox
            Layout.preferredWidth: 24
            Layout.alignment: Qt.AlignVCenter
            
            onToggled: {
                songListItem.toggled(songListItem.index, checked)
            }
        }
        
        Text {
            text: String(songListItem.index + 1).padStart(2, '0')
            font.pixelSize: themeManager.fontSizeBody
            color: songListItem.isPlaying ? themeManager.accent : themeManager.textMuted
            Layout.preferredWidth: 30
            horizontalAlignment: Text.AlignRight
            visible: !songListItem.showCheckbox
        }
        
        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: 2
            
            Text {
                text: songListItem.title
                font.pixelSize: themeManager.fontSizeBody
                font.weight: songListItem.isPlaying ? Font.DemiBold : Font.Normal
                color: themeManager.textPrimary
                elide: Text.ElideRight
                Layout.fillWidth: true
                Layout.maximumWidth: 300
            }
            
            Text {
                text: songListItem.artist + (songListItem.album ? " · " + songListItem.album : "")
                font.pixelSize: themeManager.fontSizeTiny
                color: themeManager.textSecondary
                elide: Text.ElideRight
                Layout.fillWidth: true
                visible: songListItem.artist !== "" || songListItem.album !== ""
            }
        }
        
        Text {
            text: songListItem.duration
            font.pixelSize: themeManager.fontSizeBody
            color: themeManager.textSecondary
            Layout.preferredWidth: 50
            horizontalAlignment: Text.AlignRight
            Layout.alignment: Qt.AlignVCenter
        }
        
        Row {
            visible: songListItem.hovered && !songListItem.showCheckbox
            spacing: themeManager.spacingSmall
            Layout.alignment: Qt.AlignVCenter
            
            Button {
                implicitWidth: themeManager.buttonSizeTool
                implicitHeight: themeManager.buttonSizeTool
                text: "❤"
                flat: true
                font.pixelSize: themeManager.fontSizeSmall
                
                ToolTip.text: qsTr("添加到收藏")
                ToolTip.visible: hovered
            }
            
            Button {
                implicitWidth: themeManager.buttonSizeTool
                implicitHeight: themeManager.buttonSizeTool
                text: "+"
                flat: true
                font.pixelSize: themeManager.fontSizeBody
                
                ToolTip.text: qsTr("添加到播放列表")
                ToolTip.visible: hovered
            }
            
            Button {
                implicitWidth: themeManager.buttonSizeTool
                implicitHeight: themeManager.buttonSizeTool
                text: "ℹ"
                flat: true
                font.pixelSize: themeManager.fontSizeBody

                ToolTip.text: qsTr("查看详情")
                ToolTip.visible: hovered

                onClicked: songListItem.showDetailRequested(songListItem.index)
            }
        }
    }
    
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        
        onClicked: {
            if (mouse.button === Qt.RightButton) {
                songListItem.rightClicked(songListItem.index, mouse.x, mouse.y)
            }
        }
        
        onDoubleClicked: {
            if (mouse.button === Qt.LeftButton) {
                songListItem.doubleClicked(songListItem.index)
            }
        }
    }
}
