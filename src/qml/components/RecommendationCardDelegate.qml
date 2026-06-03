import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

Rectangle {
    id: recommendationCard
    
    radius: themeManager.radiusCard
    color: themeManager.cardBg
    border.color: themeManager.borderColor
    border.width: 1
    
    layer.enabled: true
    
    property bool isDarkMode: themeManager.isDarkMode
    
    Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
    Behavior on opacity { NumberAnimation { duration: 150 } }
    
    states: [
        State {
            name: "hovered"
            when: mouseArea.containsMouse
            
            PropertyChanges {
                target: recommendationCard
                scale: 1.03
                border.color: themeManager.accent
                z: 1
            }
        },
        State {
            name: "pressed"
            when: mouseArea.pressed
            
            PropertyChanges {
                target: recommendationCard
                scale: 0.98
            }
        }
    ]
    
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: themeManager.spacingSmall
        spacing: themeManager.spacingTiny
        
        Image {
            id: albumCoverImage
            Layout.preferredWidth: parent.width - themeManager.spacingSmall * 2
            Layout.preferredHeight: Layout.preferredWidth
            source: model.albumArt || "qrc:/images/default-album.png"
            fillMode: Image.PreserveAspectCrop
            
            cache: true
            asynchronous: true
            
            Rectangle {
                anchors.fill: parent
                visible: albumCoverImage.status !== Image.Ready
                color: themeManager.surfaceColor
                
                BusyIndicator {
                    anchors.centerIn: parent
                    running: parent.visible
                    palette.dark: themeManager.accent
                }
            }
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
            Layout.fillWidth: true
            maximumLineCount: 1
        }
        
        Flow {
            Layout.fillWidth: true
            spacing: 6
            
            Repeater {
                model: model.reasonTags || []
                
                Rectangle {
                    height: themeManager.tagChipHeight
                    width: tagText.width + themeManager.spacingSmall
                    radius: themeManager.radiusTag
                    
                    color: Qt.rgba(
                        themeManager.accent.r,
                        themeManager.accent.g,
                        themeManager.accent.b,
                        0.12
                    )
                    
                    Text {
                        id: tagText
                        anchors.centerIn: parent
                        text: modelData
                        font.pixelSize: themeManager.fontSizeTiny
                        color: themeManager.accent
                    }
                    
                    visible: index < 3
                }
            }
        }
        
        ProgressBar {
            Layout.fillWidth: true
            value: model.score || 0.5
            
            background: Rectangle {
                radius: 2
                color: themeManager.surfaceColor
            }
            
            contentItem: Item {
                implicitWidth: parent.width
                implicitHeight: themeManager.sliderHeight
                radius: 2
                
                clip: true
                
                Rectangle {
                    width: parent.visualPosition * parent.width
                    height: parent.height
                    
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: themeManager.accent }
                        GradientStop { position: 1.0; color: Qt.lighter(themeManager.accent, 1.4) }
                    }
                    
                    Behavior on width { NumberAnimation { duration: 300 } }
                }
            }
        }
        
        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            
            Item { Layout.fillWidth: true }
            
            Text {
                text: Math.round((model.score || 0) * 100) + "%"
                font.pixelSize: themeManager.fontSizeTiny
                color: themeManager.textMuted
            }
        }
    }
    
    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: {
            // ✅ 关键修复：检查是否有文件路径并播放
            if (model.filePath && model.filePath.toString().length > 0) {
                qmlBridge.loadFile(model.filePath)
                qmlBridge.play()
            } else {
                // 如果没有filePath，尝试通过标题在扫描列表中查找
                qmlBridge.showWarning("该推荐项缺少文件路径")
            }
        }

        onDoubleClicked: {
        }
    }
}
