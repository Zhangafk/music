import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

Rectangle {
    id: musicCard
    
    property string title: ""
    property string artist: ""
    property url albumArt: ""
    property string duration: ""
    property bool isPlaying: false
    property real customWidth: 160
    property real customHeight: 160
    property var songData: ({})
    
    signal clicked(var songData)
    signal rightClicked(var songData)
    
    width: customWidth
    height: customHeight + themeManager.spacingSmall * 2 + 
            themeManager.fontSizeBody + themeManager.fontSizeSmall + 8
    radius: themeManager.radiusCard
    color: themeManager.cardBg
    border.color: themeManager.borderColor
    border.width: 1
    
    Behavior on scale {
        NumberAnimation { duration: 200; easing.type: Easing.OutCubic }
    }
    
    Behavior on border.color {
        ColorAnimation { duration: 150 }
    }
    
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: themeManager.spacingSmall
        spacing: themeManager.spacingSmall
        
        Image {
            id: coverImage
            Layout.preferredWidth: parent.width - themeManager.spacingSmall * 2
            Layout.preferredHeight: customHeight
            source: albumArt || "qrc:/qml/images/default-cover.png"
            fillMode: Image.PreserveAspectCrop
            
            clip: true
        }
        
        Text {
            id: titleText
            Layout.fillWidth: true
            text: musicCard.title
            font.pixelSize: themeManager.fontSizeBody
            font.weight: Font.Medium
            color: themeManager.textPrimary
            elide: Text.ElideRight
            maximumLineCount: 1
        }
        
        Text {
            Layout.fillWidth: true
            text: musicCard.artist
            font.pixelSize: themeManager.fontSizeSmall
            color: themeManager.textSecondary
            elide: Text.ElideRight
            maximumLineCount: 1
        }
        
        RowLayout {
            Layout.fillWidth: true
            spacing: themeManager.spacingTiny
            
            Text {
                text: musicCard.duration
                font.pixelSize: themeManager.fontSizeTiny
                color: themeManager.textMuted
                visible: musicCard.duration !== ""
            }
            
            Item { Layout.fillWidth: true }
            
            Rectangle {
                visible: musicCard.isPlaying
                width: 8
                height: 8
                radius: 4
                color: themeManager.accent
                
                SequentialAnimation on opacity {
                    running: musicCard.isPlaying
                    loops: Animation.Infinite
                    NumberAnimation { from: 1.0; to: 0.3; duration: 500 }
                    NumberAnimation { from: 0.3; to: 1.0; duration: 500 }
                }
            }
        }
    }
    
    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        
        onEntered: {
            musicCard.scale = 1.03
            musicCard.border.color = themeManager.accent
        }
        
        onExited: {
            musicCard.scale = 1.0
            musicCard.border.color = themeManager.borderColor
        }
        
        onClicked: {
            if (mouse.button === Qt.LeftButton) {
                musicCard.clicked(musicCard.songData)
            } else if (mouse.button === Qt.RightButton) {
                musicCard.rightClicked(musicCard.songData)
            }
        }
        
        onDoubleClicked: {
            if (mouse.button === Qt.LeftButton) {
                musicCard.clicked(musicCard.songData)
            }
        }
    }
}
