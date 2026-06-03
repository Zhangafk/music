import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.12

Popup {
    id: queuePanel
    modal: false
    dim: false
    y: parent.height - 140
    width: Math.min(parent.width * 0.85, 800)
    height: 450
    clip: true
    
    enter: Transition { NumberAnimation { property: "y"; to: parent.height - 480; duration: 300; easing.type: Easing.OutCubic } }
    exit: Transition { NumberAnimation { property: "y"; to: parent.height - 140; duration: 200; easing.type: Easing.InCubic } }
    
    background: Rectangle {
        color: themeManager.backgroundSecondary
        radius: 12
        border.color: themeManager.borderColor
        border.width: 1
    }
    
    contentItem: ColumnLayout {
        spacing: 0
        
        // 标题栏（替代 header）
        RowLayout {
            Layout.fillWidth: true
            height: 50
            
            Text {
                text: "📋 播放队列 (" + qmlBridge.playQueue.length + ")"
                font.pixelSize: 16
                font.weight: Font.Bold
                color: themeManager.textPrimary
            }
            
            Item { Layout.fillWidth: true }
            
            Button {
                text: "✕ 关闭"
                onClicked: queuePanel.close()
                background: Rectangle { radius: 6; color: "transparent" }
                contentItem: Text { text: parent.text; font.pixelSize: 13; color: themeManager.textMuted }
            }
        }
        
        // 歌曲列表
        ListView {
            id: queueListView
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: qmlBridge.playQueue
            spacing: 2
            clip: true
            
            delegate: Rectangle {
                id: queueDelegate
                width: queueListView.width
                height: 52
                color: index === qmlBridge.queuePosition ? themeManager.accent + "22" : "transparent"
                
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 12
                    
                    Text {
                        text: (index === qmlBridge.queuePosition ? "▶ " : "") + (index + 1)
                        font.bold: index === qmlBridge.queuePosition
                        font.pixelSize: 13
                        color: index === qmlBridge.queuePosition ? themeManager.accent : themeManager.textPrimary
                        Layout.preferredWidth: 35
                    }
                    
                    Text {
                        text: modelData.title || "未知曲目"
                        font.pixelSize: 14
                        elide: Text.ElideRight
                        color: themeManager.textPrimary
                        Layout.fillWidth: true
                    }
                    
                    Text {
                        text: modelData.artist || "-"
                        font.pixelSize: 13
                        elide: Text.ElideRight
                        color: themeManager.textSecondary
                        Layout.preferredWidth: 120
                    }
                    
                    Text {
                        text: formatDuration(modelData.duration || 0)
                        font.pixelSize: 12
                        color: themeManager.textMuted
                        font.family: "Consolas"
                        Layout.preferredWidth: 50
                    }
                    
                    Row {
                        spacing: 6
                        Layout.preferredWidth: 80
                        
                        Button {
                            text: "↑"
                            visible: index > 0
                            height: 26
                            width: 28
                            onClicked: qmlBridge.moveQueueItem(index, index - 1)
                        }
                        
                        Button {
                            text: "↓"
                            visible: index < qmlBridge.playQueue.length - 1
                            height: 26
                            width: 28
                            onClicked: qmlBridge.moveQueueItem(index, index + 1)
                        }
                        
                        Button {
                            text: "✕"
                            height: 26
                            width: 28
                            onClicked: qmlBridge.removeFromQueue(index)
                        }
                    }
                }
                
                MouseArea {
                    anchors.fill: parent
                    onClicked: qmlBridge.playQueueItem(index)
                    onDoubleClicked: qmlBridge.playFromQueueIndex(index)
                }
            }
        }
        
        // 底部工具栏
        RowLayout {
            Layout.fillWidth: true
            height: 50
            spacing: 12
            
            Button {
                text: "🗑️ 清空队列"
                onClicked: qmlBridge.clearQueue()
                Layout.preferredHeight: 36
                
                background: Rectangle {
                    radius: 6
                    color: parent.hovered ? "#f4433633" : "transparent"
                    border.color: parent.hovered ? "#f44336" : themeManager.borderColor
                }
                
                contentItem: Text {
                    text: parent.text
                    font.pixelSize: 13
                    color: parent.hovered ? "#f44336" : themeManager.textPrimary
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            
            Button {
                text: "💾 保存为列表"
                onClicked: qmlBridge.saveQueueAsPlaylist("我的播放队列_" + new Date().toLocaleString())
                Layout.preferredHeight: 36
                
                background: Rectangle {
                    radius: 6
                    color: parent.hovered ? themeManager.surfaceColor : "transparent"
                    border.color: themeManager.borderColor
                }
                
                contentItem: Text {
                    text: parent.text
                    font.pixelSize: 13
                    color: themeManager.textPrimary
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            
            Button {
                text: "🔀 随机打乱"
                onClicked: qmlBridge.shuffleQueue()
                Layout.preferredHeight: 36
                
                background: Rectangle {
                    radius: 6
                    color: parent.hovered ? themeManager.surfaceColor : "transparent"
                    border.color: themeManager.borderColor
                }
                
                contentItem: Text {
                    text: parent.text
                    font.pixelSize: 13
                    color: themeManager.textPrimary
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
    
    function formatDuration(seconds) {
        if (!seconds || seconds <= 0) return "0:00";
        var mins = Math.floor(seconds / 60);
        var secs = Math.floor(seconds % 60);
        return mins + ":" + (secs < 10 ? "0" : "") + secs;
    }
}
