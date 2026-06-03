import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

Page {
    id: playlistPage
    
    header: ToolBar {
        height: themeManager.titleBarHeight
        background: Rectangle {
            color: themeManager.backgroundPrimary
        }
        
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: themeManager.paddingNormal
            anchors.rightMargin: themeManager.paddingNormal
            
            Text {
                text: qsTr("播放列表")
                font.pixelSize: themeManager.fontSizeTitle
                font.weight: Font.DemiBold
                color: themeManager.textPrimary
            }
            
            Item { Layout.fillWidth: true }
            
            Button {
                text: "+ " + qsTr("新建列表")
                highlighted: true
                onClicked: newPlaylistDialog.open()
            }
            
            Button {
                text: qsTr("导入")
                implicitHeight: themeManager.buttonSizeTextH
                flat: true
                onClicked: importMenu.popup()
            }
            
            Button {
                text: qsTr("导出")
                implicitHeight: themeManager.buttonSizeTextH
                flat: true
                enabled: selectedPlaylistId !== ""
                onClicked: exportCurrentPlaylist()
            }
        }
    }
    
    Menu {
        id: importMenu
        MenuItem { text: qsTr("导入 M3U 文件..."); onTriggered: importM3U() }
        MenuItem { text: qsTr("导入 PLS 文件..."); onTriggered: importPLS() }
    }
    
    RowLayout {
        id: mainLayout
        anchors.fill: parent
        spacing: 1
        
        // Left panel - Playlist list
        Rectangle {
            Layout.preferredWidth: 250
            Layout.minimumWidth: 180
            color: themeManager.backgroundSecondary
            
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: themeManager.paddingNormal
                spacing: themeManager.spacingMedium
                
                ListView {
                    id: playlistListView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    
                    model: playlistListModel
                    delegate: ItemDelegate {
                        id: playlistDelegate
                        width: parent.width
                        height: 64
                        
                        background: Rectangle {
                            radius: themeManager.radiusButton
                            color: playlistDelegate.pressed ? themeManager.surfaceColor :
                                   playlistDelegate.hovered || model.playlistId === selectedPlaylistId 
                                   ? themeManager.backgroundTertiary : "transparent"
                            
                            Behavior on color { ColorAnimation { duration: 100 } }
                            
                            Rectangle {
                                width: 3
                                height: parent.height
                                radius: 1.5
                                visible: model.playlistId === selectedPlaylistId
                                color: themeManager.accent
                                anchors.left: parent.left
                            }
                        }
                        
                        contentItem: RowLayout {
                            anchors.leftMargin: themeManager.paddingSmall
                            anchors.rightMargin: themeManager.paddingSmall
                            
                            Image {
                                Layout.preferredWidth: 48
                                Layout.preferredHeight: 48
                                source: model.coverArt || "qrc:/images/default-playlist.png"
                                fillMode: Image.PreserveAspectCrop
                                radius: 6
                            }
                            
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                
                                Text {
                                    text: model.name
                                    font.pixelSize: themeManager.fontSizeBody
                                    font.weight: Font.Medium
                                    color: themeManager.textPrimary
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                    Layout.maximumWidth: 140
                                }
                                
                                Text {
                                    text: qsTr("%1 首歌曲").arg(model.songCount)
                                    font.pixelSize: themeManager.fontSizeTiny
                                    color: themeManager.textSecondary
                                }
                            }
                            
                            Button {
                                text: "⋮"
                                flat: true
                                implicitWidth: themeManager.buttonSizeIcon
                                implicitHeight: themeManager.buttonSizeIcon
                                visible: playlistDelegate.hovered
                                
                                onClicked: playlistContextMenu.popup()
                            }
                        }
                        
                        onClicked: selectPlaylist(model.playlistId)
                        onDoubleClicked: selectPlaylist(model.playlistId)
                    }
                    
                    ScrollBar.vertical: ScrollBar {
                        policy: ScrollBar.AsNeeded
                    }
                }
            }
        }
        
        Rectangle {
            id: songListPanel
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: themeManager.backgroundPrimary
            
            ColumnLayout {
                anchors.fill: parent
                spacing: 0
                
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 50
                    color: themeManager.backgroundSecondary
                    border.color: themeManager.borderColor
                    border.width: { bottom: 1 }
                    
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: themeManager.paddingNormal
                        anchors.rightMargin: themeManager.paddingNormal
                        
                        Text {
                            text: selectedPlaylistName || qsTr("选择一个播放列表")
                            font.pixelSize: themeManager.fontSizeSection
                            font.weight: Font.Medium
                            color: themeManager.textPrimary
                        }
                        
                        Item { Layout.fillWidth: true }
                        
                        Button {
                            text: qsTr("智能管理")
                            flat: true
                            implicitHeight: themeManager.buttonSizeTextH
                            enabled: selectedPlaylistId !== ""
                            onClicked: smartRuleDialog.open()
                        }
                        
                        Button {
                            text: qsTr("清空")
                            flat: true
                            implicitHeight: themeManager.buttonSizeTextH
                            enabled: selectedPlaylistId !== ""
                            onClicked: clearCurrentPlaylist()
                        }
                    }
                }
                
                ListView {
                    id: songListView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: currentSongListModel
                    
                    delegate: SongListItemDelegate {
                        width: songListView.width
                        onDoubleClicked: playSongAt(index)
                    }
                    
                    ScrollBar.vertical: ScrollBar {
                        policy: songListView.contentHeight > songListView.height 
                               ? ScrollBar.AlwaysOn : ScrollBar.AsNeeded
                    }
                    
                    Text {
                        visible: currentSongListModel.count === 0 && selectedPlaylistId !== ""
                        anchors.centerIn: parent
                        text: qsTr("播放列表为空\n拖拽歌曲到此处或使用智能管理功能")
                        font.pixelSize: themeManager.fontSizeBody
                        color: themeManager.textMuted
                        horizontalAlignment: Text.AlignHCenter
                    }
                    
                    Text {
                        visible: selectedPlaylistId === ""
                        anchors.centerIn: parent
                        text: qsTr("← 在左侧选择一个播放列表")
                        font.pixelSize: themeManager.fontSizeBody
                        color: themeManager.textMuted
                    }
                }
            }
        }
    }  // End of RowLayout (mainLayout)
    
    Dialog {
        id: newPlaylistDialog
        title: qsTr("新建播放列表")
        modal: true
        width: 400
        standardButtons: Dialog.Ok | Dialog.Cancel
        
        contentItem: ColumnLayout {
            TextField {
                id: newPlaylistNameInput
                Layout.fillWidth: true
                placeholderText: qsTr("输入播放列表名称")
                font.pixelSize: themeManager.fontSizeBody
            }
        }
        
        onAccepted: {
            if (newPlaylistNameInput.text.trim().length > 0) {
                createNewPlaylist(newPlaylistNameInput.text.trim())
            }
        }
    }
    
    Dialog {
        id: smartRuleDialog
        title: qsTr("智能管理编辑器")
        modal: true
        width: 500
        
        contentItem: ColumnLayout {
            spacing: themeManager.spacingMedium
            
            Text {
                text: qsTr("筛选条件")
                font.pixelSize: themeManager.fontSizeBody
                font.weight: Font.Medium
                color: themeManager.textPrimary
            }
            
            GridLayout {
                columns: 2
                Layout.fillWidth: true
                rowSpacing: themeManager.spacingSmall
                columnSpacing: themeManager.spacingMedium
                
                Text { text: qsTr("风格:"); color: themeManager.textSecondary }
                ComboBox {
                    Layout.fillWidth: true
                    model: ["全部", "流行", "摇滚", "民谣", "电子", "爵士", "古典", "说唱"]
                }
                
                Text { text: qsTr("BPM范围:"); color: themeManager.textSecondary }
                RowLayout {
                    SpinBox { from: 60; to: 200; value: 80 }
                    Text { text: "-"; color: themeManager.textSecondary }
                    SpinBox { from: 60; to: 200; value: 160 }
                }
                
                Text { text: qsTr("发行年份:"); color: themeManager.textSecondary }
                RowLayout {
                    SpinBox { from: 1900; to: 2030; value: 2000 }
                    Text { text: "-"; color: themeManager.textSecondary }
                    SpinBox { from: 1900; to: 2030; value: 2026 }
                }
                
                Text { text: qsTr("其他:"); color: themeManager.textSecondary }
                RowLayout {
                    CheckBox { text: qsTr("只显示我喜欢的") }
                    CheckBox { text: qsTr("排除已播放的") }
                }
            }
            
            RowLayout {
                Layout.topMargin: themeManager.spacingMedium
                
                Item { Layout.fillWidth: true }
                
                Button {
                    text: qsTr("应用预设模板")
                    flat: true
                    onClicked: presetMenu.popup()
                }
                
                Menu {
                    id: presetMenu
                    MenuItem { text: qsTr("最近添加"); onTriggered: applyPreset("recent") }
                    MenuItem { text: qsTr("最常播放"); onTriggered: applyPreset("frequent") }
                    MenuItem { text: qsTr("探索发现"); onTriggered: applyPreset("discovery") }
                    MenuItem { text: qsTr("从未播放"); onTriggered: applyPreset("neverplayed") }
                }
            }
        }
        
        standardButtons: Dialog.Apply | Dialog.Close
        onApplied: applySmartRules()
    }
    
    Menu {
        id: playlistContextMenu
        MenuItem { text: qsTr("重命名"); onTriggered: renamePlaylist() }
        MenuItem { text: qsTr("复制列表"); onTriggered: duplicatePlaylist() }
        MenuSeparator {}
        MenuItem { text: qsTr("删除列表"); onTriggered: deleteSelectedPlaylist() }
    }
    
    property string selectedPlaylistId: ""
    property string selectedPlaylistName: ""
    
    property var playlistListModel: ListModel {
        ListElement {
            name: "我喜欢的音乐"
            playlistId: "fav_001"
            coverArt: ""
            songCount: 23
        }
        
        ListElement {
            name: "工作专注BGM"
            playlistId: "work_001"
            coverArt: ""
            songCount: 45
        }
        
        ListElement {
            name: "运动燃脂"
            playlistId: "sport_001"
            coverArt: ""
            songCount: 18
        }
        
        ListElement {
            name: "每周新发现"
            playlistId: "discover_001"
            coverArt: ""
            songCount: 30
        }
        
        ListElement {
            name: "深夜放松"
            playlistId: "relax_001"
            coverArt: ""
            songCount: 12
        }
    }
    
    property var currentSongListModel: ListModel {
        id: currentSongListModel
    }
    
    function selectPlaylist(playlistId) {
        selectedPlaylistId = playlistId
        
        for (var i = 0; i < playlistListModel.count; ++i) {
            if (playlistListModel.get(i).playlistId === playlistId) {
                selectedPlaylistName = playlistListModel.get(i).name
                break
            }
        }
        
        loadPlaylistSongs(playlistId)
    }
    
    function loadPlaylistSongs(playlistId) {
        currentSongListModel.clear()
        
        var sampleSongs = [
            {title: "夜空中最亮的星", artist: "逃跑计划", album: "世界", duration: "4:04"},
            {title: "平凡之路", artist: "朴树", album: "猎户星座", duration: "4:58"},
            {title: "光年之外", artist: "邓紫棋", album: "摩天动物园", duration: "4:29"},
            {title: "句号", artist: "邓紫棋", album: "摩天动物园", duration: "3:43"}
        ]
        
        for (var i = 0; i < sampleSongs.length; ++i) {
            currentSongListModel.append(sampleSongs[i])
        }
    }
    
    function createNewPlaylist(name) {
        playlistListModel.append({
            "name": name,
            "playlistId": "new_" + Date.now(),
            "coverArt": "",
            "songCount": 0
        })
    }
    
    function playSongAt(index) {
    }
    
    function clearCurrentPlaylist() {
        currentSongListModel.clear()
    }
    
    function importM3U() {
    }
    
    function importPLS() {
    }
    
    function exportCurrentPlaylist() {
    }
    
    function applySmartRules() {
        smartRuleDialog.close()
    }
    
    function applyPreset(presetType) {
    }
    
    function renamePlaylist() {
    }
    
    function duplicatePlaylist() {
    }
    
    function deleteSelectedPlaylist() {
    }
}
