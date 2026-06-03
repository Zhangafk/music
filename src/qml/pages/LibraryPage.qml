import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

Page {
    id: libraryPage
    background: Rectangle { color: themeManager.backgroundPrimary }
    
    property bool isGridView: false
    
    // Library mode: "local", "history", or "favorites"
    // 通过直接引用 appWindow id 来绑定（AppWindow 是根 ApplicationWindow 的 id）
    property string libraryMode: (typeof appWindow !== 'undefined') ? 
                                  appWindow.currentLibraryMode : "local"
    
    // 信号：通知 AppWindow 打开文件夹选择对话框
    signal requestFolderScan()
    
    // Dynamic title based on mode
    property string pageTitle: {
        switch(libraryMode) {
            case "history": return "最近播放"
            case "favorites": return "我的收藏"
            default: return "音乐库"
        }
    }
    
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: themeManager.pageMargin
        spacing: themeManager.spacingLarge

        // Header
        RowLayout {
            Layout.fillWidth: true
            spacing: themeManager.spacingMedium
            
            Text {
                text: pageTitle
                font.pixelSize: themeManager.fontSizeHeadline
                font.weight: Font.Bold
                color: themeManager.textPrimary
            }
            
            Item { Layout.fillWidth: true }
            
            SearchBar {
                id: librarySearchBar
                implicitWidth: 240
                placeholderText: "搜索歌曲、歌手、专辑..."
                
                onSearchTriggered: {
                    filterSongs(query)
                }

                onSearchCleared: {
                    clearSearch()
                }
            }
            
            Button {
                text: "🔄"
                implicitWidth: themeManager.buttonSizeSmall
                implicitHeight: themeManager.buttonSizeSmall
                flat: true
                font.pixelSize: themeManager.fontSizeNav
                
                onClicked: {
                    if (libraryMode === "local") {
                        // 本地音乐模式：请求打开文件夹选择
                        if (qmlBridge && qmlBridge.scannedSongsList.length === 0) {
                            requestFolderScan()
                        } else {
                            // 已有本地音乐数据，刷新列表
                            refreshLibraryModel()
                        }
                    } else {
                        // 其他模式：刷新当前列表数据
                        refreshLibraryModel()
                    }
                }
            }
            
            Button {
                text: isGridView ? "☰" : "⊞"
                implicitWidth: themeManager.buttonSizeSmall
                implicitHeight: themeManager.buttonSizeSmall
                flat: true
                font.pixelSize: themeManager.fontSizeNav
                onClicked: isGridView = !isGridView
            }
            
            Button {
                text: "⇅"
                implicitWidth: themeManager.buttonSizeSmall
                implicitHeight: themeManager.buttonSizeSmall
                flat: true
                font.pixelSize: themeManager.fontSizeNav
                onClicked: sortMenu.popup()
                
                Menu {
                    id: sortMenu
                    MenuItem { text: "按歌名 升序"; onTriggered: sortBy("title", true) }
                    MenuItem { text: "按歌名 降序"; onTriggered: sortBy("title", false) }
                    MenuSeparator {}
                    MenuItem { text: "按艺术家"; onTriggered: sortBy("artist") }
                    MenuItem { text: "按专辑"; onTriggered: sortBy("album") }
                    MenuItem { text: "按时长"; onTriggered: sortBy("duration") }
                }
            }
        }
        
        // Filter Tabs
        RowLayout {
            Layout.fillWidth: true
            spacing: 0
            
            Repeater {
                model: ["全部", "最近添加", "最常播放", "未播放"]
                
                Rectangle {
                    Layout.preferredWidth: 80
                    Layout.preferredHeight: themeManager.buttonSizeSmall
                    color: filterMouse.containsMouse ? themeManager.backgroundSecondary : "transparent"
                    radius: themeManager.radiusButton
                    
                    Text {
                        anchors.centerIn: parent
                        text: modelData
                        font.pixelSize: themeManager.fontSizeBody
                        color: index === 0 ? themeManager.accent : themeManager.textSecondary
                        font.weight: index === 0 ? Font.Medium : Font.Normal
                    }
                    
                    MouseArea {
                        id: filterMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: applyFilter(modelData)
                    }
                }
            }
            
            Item { Layout.fillWidth: true }
            
            Text {
                text: "共 " + libraryModel.count + " 首"
                font.pixelSize: themeManager.fontSizeSmall
                color: themeManager.textMuted
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: themeManager.dividerColor
        }
        
        // Song List Header (Table Header)
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: themeManager.buttonSizePrimary
            color: themeManager.backgroundSecondary
            radius: themeManager.radiusButton
            visible: !isGridView

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: themeManager.paddingNormal
                anchors.rightMargin: themeManager.paddingNormal

                Text {
                    text: "#"
                    font.pixelSize: themeManager.fontSizeTiny
                    color: themeManager.textMuted
                    Layout.preferredWidth: themeManager.buttonSizeTextH
                }

                Text {
                    text: "歌曲"
                    font.pixelSize: themeManager.fontSizeTiny
                    color: themeManager.textMuted
                    Layout.fillWidth: true
                }

                Text {
                    text: "艺术家"
                    font.pixelSize: themeManager.fontSizeTiny
                    color: themeManager.textMuted
                    Layout.preferredWidth: 120
                }

                Text {
                    text: "专辑"
                    font.pixelSize: themeManager.fontSizeTiny
                    color: themeManager.textMuted
                    Layout.preferredWidth: 120
                }

                Text {
                    text: "时长"
                    font.pixelSize: themeManager.fontSizeTiny
                    color: themeManager.textMuted
                    Layout.preferredWidth: 50
                    horizontalAlignment: Text.AlignRight
                }
            }
        }
        
        // Content
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: isGridView ? 1 : 0
            
            // List View (Performance Optimized)
            ListView {
                id: listView
                clip: true
                model: libraryModel
                spacing: 2
                
                // Performance optimization: Pre-cache 8 screens of content
                cacheBuffer: 800  
                
                delegate: Rectangle {
                    id: songDelegate
                    width: listView.width
                    height: 44
                    color: songMouse.containsMouse ? themeManager.backgroundSecondary : "transparent"
                    radius: 4
                    
                    // 动态检查收藏状态 - 每次列表渲染时重新检查
                    property bool isFavorited: {
                        if (!qmlBridge || !qmlBridge.favoritesList) return false
                        var currentSong = libraryModel[index]
                        if (!currentSong) return false
                        var songTitle = currentSong.title || currentSong.fileName || ""
                        var songArtist = currentSong.artist || ""
                        for (var i = 0; i < qmlBridge.favoritesList.length; i++) {
                            var fav = qmlBridge.favoritesList[i]
                            if (fav.title === songTitle && fav.artist === songArtist) {
                                return true
                            }
                        }
                        return false
                    }
                    
                    // Optimized: Disable complex animation for better performance
                    Behavior on color { 
                        enabled: false
                        ColorAnimation { duration: 0 } 
                    }
                    
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: themeManager.paddingNormal
                        anchors.rightMargin: themeManager.paddingNormal

                        Text {
                            text: String(index + 1).padStart(2, '0')
                            font.pixelSize: themeManager.fontSizeSmall
                            color: themeManager.textMuted
                            Layout.preferredWidth: themeManager.buttonSizeTextH
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: themeManager.spacingSmall

                            Rectangle {
                                Layout.preferredWidth: themeManager.buttonSizePrimary
                                Layout.preferredHeight: themeManager.buttonSizePrimary
                                radius: themeManager.radiusButton
                                color: themeManager.backgroundTertiary
                                clip: true
                                
                                Image {
                                    anchors.fill: parent
                                    source: (modelData && modelData.albumArt && modelData.albumArt !== "qrc:/qml/images/default-cover.png") ?
                                           modelData.albumArt : "qrc:/qml/images/default-cover.png"
                                    fillMode: Image.PreserveAspectCrop

                                    // Performance optimization: Async decoding + caching
                                    asynchronous: true
                                    cache: true
                                }
                            }

                            Text {
                                text: modelData ? (modelData.title || modelData.fileName || "Unknown") : "Unknown"
                                font.pixelSize: themeManager.fontSizeBody
                                color: themeManager.textPrimary
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        Text {
                            text: modelData ? (modelData.artist || "Unknown Artist") : "Unknown Artist"
                            font.pixelSize: themeManager.fontSizeSmall
                            color: themeManager.textSecondary
                            elide: Text.ElideRight
                            Layout.preferredWidth: 120
                        }

                        Text {
                            text: modelData ? (modelData.album || "-") : "-"
                            font.pixelSize: themeManager.fontSizeSmall
                            color: themeManager.textSecondary
                            elide: Text.ElideRight
                            Layout.preferredWidth: 120
                        }

                        Text {
                            text: modelData ? (modelData.duration || "0:00") : "0:00"
                            font.pixelSize: themeManager.fontSizeSmall
                            color: themeManager.textMuted
                            Layout.preferredWidth: 50
                            horizontalAlignment: Text.AlignRight
                        }
                        
                        // Favorite button
                        Rectangle {
                            Layout.preferredWidth: themeManager.buttonSizeTextH
                            Layout.preferredHeight: themeManager.buttonSizeTextH
                            radius: 14
                            color: favMouse.containsMouse ? Qt.rgba(1, 0.89, 0.88, 1.0) : "transparent"
                            
                            Text {
                                anchors.centerIn: parent
                                text: isFavorited ? "❤️" : "🤍"
                                font.pixelSize: themeManager.fontSizeNav
                            }
                            
                            MouseArea {
                                id: favMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                
                                onClicked: {
                                    try {
                                        if (qmlBridge && libraryModel.length > 0) {
                                            var songData = libraryModel[index]

                                            // Extract parameters with defaults
                                            var title = songData.title || songData.fileName || "Unknown Song"
                                            var artist = songData.artist || "Unknown Artist"
                                            var duration = songData.durationSeconds || songData.duration || 0
                                            var filePath = songData.filePath || ""
                                            var songId = songData.songId || ""
                                            var albumArt = songData.albumArt || ""

                                            qmlBridge.toggleFavorite(title, artist, duration, filePath, songId, albumArt)
                                        }
                                    } catch (e) {
                                    }
                                }
                            }
                        }
                    }
                    
                    MouseArea {
                        id: songMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        
                        onClicked: {
                            if (!qmlBridge || libraryModel.length === 0) {
                                return
                            }
                            if (libraryMode === "favorites") {
                                qmlBridge.playFromFavorites(index)
                            } else if (libraryMode === "history") {
                                qmlBridge.playFromRecentPlays(index)
                            } else {
                                qmlBridge.playScannedSong(index)
                            }
                        }

                        onDoubleClicked: {
                            showSongDetails(index)
                        }
                    }
                }
                
                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                    width: 6
                }
            }
            
            // Grid View (Performance Optimized)
            GridView {
                id: gridView
                clip: true
                cellWidth: (width - 24) / 4
                cellHeight: 220
                model: libraryModel
                
                // Performance optimization: Pre-cache content
                cacheBuffer: 400  
                
                delegate: MusicCard {
                    width: gridView.cellWidth - 12
                    height: gridView.cellHeight - 12
                    title: modelData ? (modelData.title || modelData.fileName || "Unknown") : "Unknown"
                    artist: modelData ? (modelData.artist || "Unknown Artist") : "Unknown Artist"
                }
                
                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                    width: 6
                }
            }
        }
    }
    
    // Dynamic model that syncs with QmlBridge scanned songs - FIXED: Use proper model binding
    property var libraryModel: []
    
    // Update model when scanned songs change
    Connections {
        target: qmlBridge
        
        onScannedSongsUpdated: {
            refreshLibraryModel()
        }
    }

    // Watch for library mode changes
    onLibraryModeChanged: {
        refreshLibraryModel()
    }
    
    function refreshLibraryModel() {
        var songs = []

        // Select data source based on library mode
        if (libraryMode === "history") {
            if (qmlBridge && qmlBridge.playHistoryList && qmlBridge.playHistoryList.length > 0) {
                songs = qmlBridge.playHistoryList
            } else if (qmlBridge && qmlBridge.recentPlayList && qmlBridge.recentPlayList.length > 0) {
                songs = qmlBridge.recentPlayList
            }
        } else if (libraryMode === "favorites") {
            if (qmlBridge && qmlBridge.favoritesList && qmlBridge.favoritesList.length > 0) {
                songs = qmlBridge.favoritesList
            }
        } else {
            if (qmlBridge && qmlBridge.scannedSongsList.length > 0) {
                songs = qmlBridge.scannedSongsList
            }
        }
        
        // Apply search filter if active
        if (currentSearchQuery && currentSearchQuery.length > 0 && songs.length > 0) {
            songs = filterSongsByQuery(songs, currentSearchQuery)
        }
        
        // Update model
        if (songs.length > 0) {
            libraryModel = songs
        } else {
            // Show placeholder when no data
            var placeholder = getPlaceholderModel()
            if (currentSearchQuery && currentSearchQuery.length > 0) {
                placeholder = filterSongsByQuery(placeholder, currentSearchQuery)
            }
            libraryModel = placeholder
        }
    }
    
    property string currentSearchQuery: ""
    
    function filterSongsByQuery(songList, query) {
        var filtered = []
        var lowerQuery = query.toLowerCase()
        
        for (var i = 0; i < songList.length; i++) {
            var song = songList[i]
            var title = (song.title || "").toLowerCase()
            var artist = (song.artist || "").toLowerCase()
            var album = (song.album || "").toLowerCase()
            
            if (title.indexOf(lowerQuery) !== -1 || 
                artist.indexOf(lowerQuery) !== -1 || 
                album.indexOf(lowerQuery) !== -1) {
                filtered.push(song)
            }
        }
        
        return filtered
    }
    
    function getPlaceholderModel() {
        return [
            {title: "夜空中最亮的星", artist: "逃跑计划", album: "世界", duration: "4:04"},
            {title: "平凡之路", artist: "朴树", album: "猎户星座", duration: "4:58"},
            {title: "光年之外", artist: "邓紫棋", album: "摩天动物园", duration: "4:29"},
            {title: "句号", artist: "邓紫棋", album: "摩天动物园", duration: "3:43"},
            {title: "晴天", artist: "周杰伦", album: "叶惠美", duration: "5:15"},
            {title: "孤勇者", artist: "陈奕迅", album: "孤勇者", duration: "4:16"},
            {title: "成都", artist: "赵雷", album: "无法长大", duration: "5:28"},
            {title: "稻香", artist: "周杰伦", album: "魔杰座", duration: "4:16"}
        ]
    }
    
    Component.onCompleted: {
        refreshLibraryModel()
    }

    function filterSongs(query) {
        currentSearchQuery = query
        refreshLibraryModel()
    }

    function clearSearch() {
        currentSearchQuery = ""
        librarySearchBar.text = ""

        if (qmlBridge && qmlBridge.scannedSongsList.length > 0) {
            libraryModel = qmlBridge.scannedSongsList.slice()
        } else {
            libraryModel = getPlaceholderModel()
        }
    }
    
    function showSongDetails(index) {
        if (index >= 0 && index < libraryModel.length) {
            var song = libraryModel[index]
            songDetailDialog.songData = song
            songDetailDialog.open()
        }
    }

    function sortBy(field, ascending) {
    }

    function applyFilter(filterTag) {
    }
    
    // Song Detail Dialog
    Dialog {
        id: songDetailDialog
        title: "歌曲详情"
        width: 450
        modal: true
        
        property var songData: null
        
        contentItem: ColumnLayout {
            spacing: themeManager.spacingLarge

            // Album Art
            Rectangle {
                Layout.preferredWidth: 200
                Layout.preferredHeight: 200
                Layout.alignment: Qt.AlignHCenter
                radius: themeManager.radiusCard
                color: themeManager.backgroundTertiary
                
                gradient: Gradient {
                    GradientStop { position: 0.0; color: themeManager.gradientStart }
                    GradientStop { position: 1.0; color: themeManager.gradientEnd }
                }
                
                Text {
                    anchors.centerIn: parent
                    text: "🎵"
                    font.pixelSize: 64
                }
            }
            
            // Song Info Grid
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                rowSpacing: themeManager.spacingMedium
                columnSpacing: themeManager.spacingLarge
                
                Text { 
                    text: "歌曲名称:"; 
                    font.pixelSize: 13; 
                    color: themeManager.textSecondary;
                    font.weight: Font.Medium 
                }
                Text { 
                    text: songDetailDialog.songData ? (songDetailDialog.songData.title || "Unknown") : ""; 
                    font.pixelSize: 13; 
                    color: themeManager.textPrimary;
                    Layout.fillWidth: true 
                }
                
                Text { 
                    text: "艺术家:"; 
                    font.pixelSize: 13; 
                    color: themeManager.textSecondary;
                    font.weight: Font.Medium 
                }
                Text { 
                    text: songDetailDialog.songData ? (songDetailDialog.songData.artist || "Unknown Artist") : ""; 
                    font.pixelSize: 13; 
                    color: themeManager.textPrimary;
                    Layout.fillWidth: true 
                }
                
                Text { 
                    text: "专辑:"; 
                    font.pixelSize: 13; 
                    color: themeManager.textSecondary;
                    font.weight: Font.Medium 
                }
                Text { 
                    text: songDetailDialog.songData ? (songDetailDialog.songData.album || "-") : ""; 
                    font.pixelSize: 13; 
                    color: themeManager.textPrimary;
                    Layout.fillWidth: true 
                }
                
                Text { 
                    text: "时长:"; 
                    font.pixelSize: 13; 
                    color: themeManager.textSecondary;
                    font.weight: Font.Medium 
                }
                Text { 
                    text: songDetailDialog.songData ? (songDetailDialog.songData.duration || "0:00") : ""; 
                    font.pixelSize: 13; 
                    color: themeManager.textPrimary;
                    Layout.fillWidth: true 
                }
                
                Text { 
                    text: "文件路径:"; 
                    font.pixelSize: 13; 
                    color: themeManager.textSecondary;
                    font.weight: Font.Medium 
                }
                Text { 
                    text: songDetailDialog.songData ? (songDetailDialog.songData.filePath || "-") : ""; 
                    font.pixelSize: 11; 
                    color: themeManager.textMuted;
                    elide: Text.ElideMiddle;
                    Layout.fillWidth: true 
                }
                
                Text { 
                    text: "类型:"; 
                    font.pixelSize: 13; 
                    color: themeManager.textSecondary;
                    font.weight: Font.Medium 
                }
                Text { 
                    text: songDetailDialog.songData ? (songDetailDialog.songData.genre || "Unknown") : ""; 
                    font.pixelSize: 13; 
                    color: themeManager.textPrimary;
                    Layout.fillWidth: true 
                }
            }
            
            // Action Buttons
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                
                Button {
                    text: "▶ 播放"
                    Layout.preferredWidth: 120
                    onClicked: {
                        songDetailDialog.close()
                    }
                }

                Button {
                    text: "❤️ 收藏"
                    Layout.preferredWidth: 120
                    onClicked: {
                        if (songDetailDialog.songData && qmlBridge) {
                            var song = songDetailDialog.songData
                            qmlBridge.toggleFavorite(
                                song.title || song.fileName || "Unknown",
                                song.artist || "Unknown Artist",
                                song.durationSeconds || 0,
                                song.filePath || "",
                                song.songId || qmlBridge.currentOnlineSongId || "",
                                song.albumArt || qmlBridge.currentAlbumArt || ""
                            )
                        }
                    }
                }
                
                Item { Layout.fillWidth: true }
                
                Button {
                    text: "关闭"
                    flat: true
                    onClicked: songDetailDialog.close()
                }
            }
        }
    }
}
