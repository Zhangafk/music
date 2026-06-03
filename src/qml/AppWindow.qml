import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import QtQuick.Dialogs 1.3
import "theme"
import "widgets"
import "components"

ApplicationWindow {
    id: appWindow
    
    visible: true
    width: 1280
    height: 900
    minimumWidth: 1024
    minimumHeight: 768
    
    title: "MelodyMind"
    color: themeManager.backgroundPrimary
    
    Component.onCompleted: {
        // 不在这里调用 generateAIRecommendations()，因为 HomePage 会自行调用 generateDailyRecommendations()
        // 避免两者竞态导致搜索状态混乱
    }

    // 日志信号（开发调试用，生产环境已禁用转发）
    // Connections { target: qmlBridge; ignoreUnknownSignals: true; onLogMessage: console.log(message) }
    
    // ========== Theme Manager ==========
    ThemeManager { id: themeManager }
    
    // ========== 当前页面状态 ==========
    property string currentPage: "home"
    property string currentLibraryMode: "local"  // "local", "history", or "favorites"
    property string albumKeyword: ""
    property string albumTitle: ""
    property bool albumVisible: false
    property string searchKeyword: ""  // 搜索关键词，用于跳转搜索页时传递
    property real lyricsFontSize: 24  // QQ音乐风格歌词字号

    function openAlbum(keyword, title) {
        albumKeyword = keyword
        albumTitle = title || keyword
        albumVisible = true
    }

    function closeAlbum() {
        albumVisible = false
        albumKeyword = ""
        albumTitle = ""
        // 重置专辑搜索标志，防止影响后续推荐搜索
        if (qmlBridge) qmlBridge.setAlbumSearchActive(false)
    }

    function openSearch(keyword) {
        searchKeyword = keyword || ""
        currentPage = "search"
    }

    function formatFsTime(seconds) {
        if (!seconds || seconds < 0) return "00:00"
        var mins = Math.floor(seconds / 60)
        var secs = Math.floor(seconds % 60)
        return (mins < 10 ? "0" : "") + mins + ":" + (secs < 10 ? "0" : "") + secs
    }

    // ========== File Dialog for Music Scanner ==========
    FileDialog {
        id: musicFolderDialog
        title: "选择音乐文件夹"
        folder: shortcuts.home
        selectFolder: true
        nameFilters: ["音乐文件 (*.mp3 *.wav *.flac *.ogg *.aac *.m4a)"]
        
        onAccepted: {
            var selectedPath = fileUrl.toString().replace("file:///", "")
            qmlBridge.scanMusicLibrary(selectedPath)
            currentPage = "library"
        }
        
        onRejected: {
        }
    }
    
    // ========== Dialogs ==========
    Dialog {
        id: confirmClearHistoryDialog
        title: "确认清空历史"
        width: 400
        
        contentItem: ColumnLayout {
            spacing: 16
            
            Text {
                text: "确定要清空所有播放历史记录吗？\n此操作不可撤销！"
                font.pixelSize: themeManager.fontSizeBody
                color: themeManager.textPrimary
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
            
            RowLayout {
                spacing: 12
                
                Button {
                    text: "取消"
                    Layout.preferredWidth: 100
                    onClicked: confirmClearHistoryDialog.close()
                }
                
                Button {
                    text: "确认清空"
                    Layout.preferredWidth: 120
                    background: Rectangle {
                        radius: themeManager.radiusSmall
                        color: themeManager.dangerColor
                    }
                    contentItem: Text {
                        text: parent.text
                        font: parent.font
                        color: themeManager.textInverse
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        qmlBridge.clearPlayHistory()
                        confirmClearHistoryDialog.close()
                    }
                }
            }
        }
    }
    
    Dialog {
        id: resetSettingsDialog
        title: "重置设置"
        width: 400
        
        contentItem: ColumnLayout {
            spacing: 16
            
            Text {
                text: "确定要将所有设置重置为默认值吗？\n包括：主题、音量、音质、音乐文件夹等"
                font.pixelSize: themeManager.fontSizeBody
                color: themeManager.textPrimary
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
            
            RowLayout {
                spacing: 12
                
                Button {
                    text: "取消"
                    Layout.preferredWidth: 100
                    onClicked: resetSettingsDialog.close()
                }
                
                Button {
                    text: "确认重置"
                    Layout.preferredWidth: 120
                    background: Rectangle {
                        radius: themeManager.radiusSmall
                        color: themeManager.warningColor
                    }
                    contentItem: Text {
                        text: parent.text
                        font: parent.font
                        color: themeManager.textInverse
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        qmlBridge.resetToDefaults()
                        resetSettingsDialog.close()
                    }
                }
            }
        }
    }
    
    // ========== Keyboard Shortcuts ==========
    Shortcut {
        sequence: "F"
        context: Qt.ApplicationShortcut
        onActivated: {
            qmlBridge.isFullscreenLyrics = !qmlBridge.isFullscreenLyrics
        }
    }
    
    // ========== Main Content ==========
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: bottomPlayerBar.top
        color: "transparent"
        
        // Left Navigation
        LeftNavigationPane {
            id: leftNavigation
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: themeManager.leftNavWidth

            onPageSelected: function(page) {
                if (page === "library" || page === "local") {
                    currentPage = "library"
                    currentLibraryMode = "local"
                    if (qmlBridge.scannedSongsList.length === 0) {
                        musicFolderDialog.open()
                    }
                } else if (page === "history") {
                    currentPage = "library"
                    currentLibraryMode = "history"
                } else if (page === "favorites") {
                    currentPage = "library"
                    currentLibraryMode = "favorites"
                } else if (page === "recommendation") {
                    currentPage = "home"  // HomePage包含推荐功能
                } else {
                    currentPage = page
                }
            }

            onProfileRequested: {
                profilePanelLoader.panelOpen = true
            }
        }
        
        // Main Content Area - 使用Loader加载独立页面
        Rectangle {
            anchors.left: leftNavigation.right
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            color: themeManager.backgroundPrimary
            
            Loader {
                id: pageLoader
                anchors.fill: parent
                anchors.margins: themeManager.paddingLarge
                clip: true
                
                source: {
                    switch(currentPage) {
                        case "home": return "pages/HomePage.qml"
                        case "library": return "pages/LibraryPage.qml"
                        case "recommendation": return "pages/HomePage.qml"
                        case "search": return "pages/SearchPage.qml"
                        case "playlist": return "pages/PlaylistPage.qml"
                        case "settings": return "pages/SettingsPage.qml"
                        case "aiAssistant": return "pages/AIAssistantPage.qml"
                        default: return "pages/HomePage.qml"
                    }
                }
                
                Behavior on opacity {
                    NumberAnimation { duration: 200 }
                }
                
                onSourceChanged: {
                    opacity = 0
                    loadTimer.restart()
                }
                
                onLoaded: {
                    if (item) {
                        // 直接赋值，不依赖 hasOwnProperty (Qt 5.12 中不可靠)
                        item.appWindow = appWindow
                        item.qmlBridge = qmlBridge
                        if (searchKeyword !== "") {
                            item.searchKeyword = searchKeyword
                            if (item.performSearch) {
                                item.performSearch(searchKeyword)
                            }
                        }
                    }
                }
                
                Timer {
                    id: loadTimer
                    interval: 200
                    onTriggered: pageLoader.opacity = 1
                }
            }
        }
    }
    
    // ========== Bottom Player Bar ==========
    BottomPlayerBar {
        id: bottomPlayerBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        appWindow: appWindow
    }
    
    // ========== QmlBridge Connections ==========
    Connections {
        target: qmlBridge
        
        onErrorOccurred: {
            console.error("[错误]", errorMessage)
        }
        
        onScanProgressChanged: {
        }

        onScanCompleted: {
        }

        onScannedSongsUpdated: {
        }

        onAiRecommendationsUpdated: {
            if (qmlBridge.aiRecommendationList.length === 0 && currentPage === "recommendation") {
                qmlBridge.generateAIRecommendations()
            }
        }

        onGenerationStatusChanged: {
        }
        
        onAiErrorOccurred: {
            console.error("[UI] AI推荐错误:", errorMessage)
        }
        
        onFavoritesUpdated: {
        }

        onFavoritesCountChanged: {
        }

        onFavoriteToggled: {
        }

        // Toast signals (disabled - component not implemented)
    }
    
    // ========== Toast提示系统（暂禁用 - 组件待实现）==========
    // Toast {
    //     id: globalToast
    // }
    
    // ========== QQ音乐风格 全屏歌词浮层 ==========
    Rectangle {
        id: fullscreenLyricsLayer
        z: 1000
        anchors.fill: parent
        visible: qmlBridge ? qmlBridge.isFullscreenLyrics : false

        onVisibleChanged: {
        }

        Component.onCompleted: {
            // nothing
        }

        // 背景：深色底 + 模糊封面
        color: themeManager.lyricsBackground

        Image {
            anchors.fill: parent
            source: qmlBridge && qmlBridge.currentAlbumArt ? qmlBridge.currentAlbumArt : ""
            fillMode: Image.PreserveAspectCrop
            opacity: 0.25
            smooth: true
            visible: status === Image.Ready
        }

        // 暗色渐变遮罩（从上到下加深）
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#66000000" }
                GradientStop { position: 0.3; color: "#99000000" }
                GradientStop { position: 0.7; color: Qt.rgba(0,0,0,0.8) }
                GradientStop { position: 1.0; color: Qt.rgba(0,0,0,0.93) }
            }
        }

        // 顶部工具栏
        Rectangle {
            id: fsTopBar
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 52
            color: themeManager.lightOverlay
            z: 10

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: themeManager.paddingLarge
                anchors.rightMargin: themeManager.paddingLarge
                spacing: themeManager.spacingMedium

                Text {
                    text: "✕"
                    font.pixelSize: themeManager.fontSizeLarge
                    color: themeManager.lightOverlay
                    Layout.alignment: Qt.AlignVCenter
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: { if (qmlBridge) qmlBridge.isFullscreenLyrics = false }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1

                    Text {
                        text: qmlBridge ? (qmlBridge.currentSongTitle || "未在播放") : "未在播放"
                        font.pixelSize: themeManager.fontSizeNav
                        font.weight: Font.Medium
                        color: themeManager.textInverse
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Text {
                        text: qmlBridge ? (qmlBridge.currentSongArtist || "") : ""
                        font.pixelSize: themeManager.fontSizeTiny
                        color: themeManager.lyricsPastLine
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                    }
                }

                // 字体大小调节
                RowLayout {
                    spacing: 4
                    Layout.alignment: Qt.AlignVCenter

                    Text {
                        text: "A-"
                        font.pixelSize: themeManager.fontSizeTiny
                        color: themeManager.lyricsFutureLine
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: { if (appWindow.lyricsFontSize > 16) appWindow.lyricsFontSize -= 2 }
                        }
                    }

                    Text {
                        text: appWindow.lyricsFontSize.toFixed(0)
                        font.pixelSize: 10
                        color: themeManager.lyricsPastLine
                    }

                    Text {
                        text: "A+"
                        font.pixelSize: themeManager.fontSizeTiny
                        color: themeManager.lyricsFutureLine
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: { if (appWindow.lyricsFontSize < 40) appWindow.lyricsFontSize += 2 }
                        }
                    }
                }
            }

            Rectangle {
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                height: 1
                color: themeManager.darkOverlay
            }
        }

        // 歌词主区域 - QQ音乐风格：当前行居中、上下渐隐
        ListView {
            id: fsLyricsListView
            anchors.top: fsTopBar.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: fsBottomControl.top
            anchors.topMargin: 20
            anchors.bottomMargin: 20
            clip: true
            model: fsLyricsLineModel
            spacing: 18

            // 将外部属性绑定到ListView上，确保delegate中可通过ListView.view访问
            property int activeLineIdx: fullscreenLyricsLayer ? fullscreenLyricsLayer.fsActiveLineIndex : -1
            preferredHighlightBegin: height * 0.4
            preferredHighlightEnd: height * 0.4
            highlightRangeMode: ListView.ApplyRange
            highlightMoveDuration: 400
            highlightMoveVelocity: -1
            boundsBehavior: Flickable.DragOverBounds

            // 顶部渐隐遮罩
            Rectangle {
                z: 2
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                height: 60
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(10/255, 10/255, 20/255, 0.93) }
                    GradientStop { position: 1.0; color: "transparent" }
                }
            }

            // 底部渐隐遮罩
            Rectangle {
                z: 2
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                height: 80
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "transparent" }
                    GradientStop { position: 1.0; color: Qt.rgba(10/255, 10/255, 20/255, 0.93) }
                }
            }

            delegate: Item {
                width: fsLyricsListView.width
                height: fsLyricText.implicitHeight + 10

                property bool isActive: index === ListView.view.activeLineIdx
                property bool isPast: index < ListView.view.activeLineIdx

                // 当前播放行的进度条指示器 - 更醒目
                Rectangle {
                    visible: parent.isActive
                    anchors.left: parent.left
                    anchors.leftMargin: parent.width * 0.06
                    anchors.verticalCenter: parent.verticalCenter
                    width: 4
                    height: fsLyricText.implicitHeight * 0.8
                    radius: 2
                    color: themeManager.accent

                    SequentialAnimation on opacity {
                        loops: Animation.Infinite
                        NumberAnimation { to: 1.0; duration: 600 }
                        NumberAnimation { to: 0.3; duration: 600 }
                    }
                }

                // 当前行的高亮背景条
                Rectangle {
                    visible: parent.isActive
                    anchors.centerIn: parent
                    width: parent.width * 0.88
                    height: fsLyricText.implicitHeight + 16
                    radius: 12
                    color: themeManager.accentDim
                    opacity: 0.5

                    Behavior on opacity { NumberAnimation { duration: 300 } }
                }

                Text {
                    id: fsLyricText
                    anchors.centerIn: parent
                    width: parent.width * 0.82
                    text: model.text || ""
                    font.pixelSize: parent.isActive ? appWindow.lyricsFontSize + 6 : appWindow.lyricsFontSize - 2
                    font.weight: parent.isActive ? Font.Bold : Font.Normal
                    font.italic: parent.isActive
                    color: parent.isActive ? themeManager.lyricsActiveLine :
                           (parent.isPast ? themeManager.lyricsPastLine : themeManager.lyricsFutureLine)
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    lineHeight: parent.isActive ? 1.5 : 1.4
                    scale: parent.isActive ? 1.08 : 1.0

                    Behavior on font.pixelSize { NumberAnimation { duration: 300; easing.type: Easing.OutCubic } }
                    Behavior on color { ColorAnimation { duration: 300 } }
                    Behavior on scale { NumberAnimation { duration: 300; easing.type: Easing.OutCubic } }
                }

                // 翻译歌词
                Text {
                    visible: model.translation && model.translation !== ""
                    anchors.top: fsLyricText.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width * 0.72
                    text: model.translation || ""
                    font.pixelSize: appWindow.lyricsFontSize - 6
                    color: parent.isActive ? themeManager.lyricsTranslation : themeManager.lyricsPastLine
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        // 点击歌词行跳转到该时间（timestamp已是秒单位，直接seek）
                        if (qmlBridge && model.timestamp !== undefined) {
                            qmlBridge.seek(model.timestamp)
                        }
                    }
                }
            }

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
                width: 4
                contentItem: Rectangle {
                    radius: 2
                    color: themeManager.accent
                    opacity: 0.5
                }
            }
        }

        // 无歌词提示
        Rectangle {
            visible: fsLyricsLineModel.count === 0
            anchors.top: fsTopBar.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: fsBottomControl.top
            color: "transparent"
            z: 5

            ColumnLayout {
                anchors.centerIn: parent
                spacing: 16

                // 旋转唱片动画
                Rectangle {
                    width: 120
                    height: 120
                    radius: 60
                    color: themeManager.backgroundTertiary
                    Layout.alignment: Qt.AlignHCenter

                    Rectangle {
                        anchors.centerIn: parent
                        width: 80; height: 80; radius: 40
                        color: "transparent"
                        border.color: themeManager.borderColor; border.width: 1
                    }
                    Rectangle {
                        anchors.centerIn: parent
                        width: 50; height: 50; radius: 25
                        color: "transparent"
                        border.color: themeManager.borderColor; border.width: 1
                    }
                    Rectangle {
                        anchors.centerIn: parent
                        width: 28; height: 28; radius: 14
                        color: themeManager.accent
                    }

                    RotationAnimation on rotation {
                        loops: Animation.Infinite
                        from: 0; to: 360
                        duration: 8000
                        running: qmlBridge && qmlBridge.isPlaying
                    }
                }

                Text {
                    text: "暂无歌词"
                    font.pixelSize: themeManager.fontSizeSection
                    font.weight: Font.Medium
                    color: themeManager.lyricsPastLine
                    horizontalAlignment: Text.AlignHCenter
                    Layout.alignment: Qt.AlignHCenter
                }

                Text {
                    text: "当前歌曲没有可用歌词"
                    font.pixelSize: themeManager.fontSizeBody
                    color: themeManager.lyricsPastLine
                    horizontalAlignment: Text.AlignHCenter
                    Layout.alignment: Qt.AlignHCenter
                }

                Button {
                    text: "🔍 搜索歌词"
                    Layout.alignment: Qt.AlignHCenter
                    font.pixelSize: themeManager.fontSizeBody
                    onClicked: {
                        if (qmlBridge) {
                            qmlBridge.loadLyricsForCurrentSong()
                        }
                    }
                    background: Rectangle {
                        radius: 20
                        color: parent.pressed ? themeManager.accentDark : themeManager.accent
                        implicitWidth: 120
                        implicitHeight: 36
                    }
                    contentItem: Text {
                        text: parent.text
                        font.pixelSize: parent.font.pixelSize
                        color: themeManager.textInverse
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }
        }

        // 底部播放控制栏
        Rectangle {
            id: fsBottomControl
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: 64
            color: themeManager.lightOverlay
            z: 10

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: themeManager.paddingXLarge
                anchors.rightMargin: themeManager.paddingXLarge
                spacing: themeManager.spacingLarge

                Text {
                    text: "⏮"
                    font.pixelSize: themeManager.fontSizeTitle
                    color: themeManager.lightOverlay
                    Layout.alignment: Qt.AlignVCenter
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: if (qmlBridge) qmlBridge.previousTrack()
                    }
                }

                Rectangle {
                    width: 44; height: 44; radius: 22
                    color: themeManager.accent
                    Layout.alignment: Qt.AlignVCenter

                    Text {
                        anchors.centerIn: parent
                        text: qmlBridge && qmlBridge.isPlaying ? "⏸" : "▶"
                        font.pixelSize: themeManager.fontSizeTitle
                        color: themeManager.textInverse
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: if (qmlBridge) qmlBridge.togglePlayPause()
                    }
                }

                Text {
                    text: "⏭"
                    font.pixelSize: themeManager.fontSizeTitle
                    color: themeManager.lightOverlay
                    Layout.alignment: Qt.AlignVCenter
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: if (qmlBridge) qmlBridge.nextTrack()
                    }
                }

                Slider {
                    id: fsProgressSlider
                    Layout.fillWidth: true
                    from: 0
                    to: qmlBridge ? (qmlBridge.duration || 100) : 100
                    value: qmlBridge ? (qmlBridge.position || 0) : 0

                    background: Rectangle {
                        radius: themeManager.radiusSmall; height: 4; color: themeManager.darkOverlay
                        Rectangle {
                            width: fsProgressSlider.visualPosition * parent.width
                            height: parent.height; radius: themeManager.radiusSmall; color: themeManager.accent
                        }
                    }

                    handle: Rectangle {
                        x: fsProgressSlider.visualPosition * (fsProgressSlider.availableWidth - width)
                        y: (parent.height - height) / 2
                        width: 12; height: 12; radius: 6
                        color: themeManager.accent
                        visible: fsProgressSlider.pressed || fsProgressSlider.hovered
                    }

                    onPressedChanged: {
                        if (!pressed && qmlBridge) {
                            qmlBridge.seek(fsProgressSlider.value)
                        }
                    }
                }

                Text {
                    text: formatFsTime(qmlBridge ? qmlBridge.position : 0) + " / " + formatFsTime(qmlBridge ? qmlBridge.duration : 0)
                    font.pixelSize: themeManager.fontSizeTiny
                    color: themeManager.lyricsFutureLine
                    Layout.preferredWidth: 90
                    horizontalAlignment: Text.AlignRight
                }
            }
        }

        // 歌词数据和定时器
        ListModel {
            id: fsLyricsLineModel
        }

        property int fsActiveLineIndex: -1

        Timer {
            id: fsAutoScrollTimer
            interval: 150
            repeat: true
            running: fullscreenLyricsLayer.visible && fsLyricsLineModel.count > 0
            onTriggered: fullscreenLyricsLayer.fsUpdateActiveLine()
        }

        Connections {
            target: qmlBridge
            ignoreUnknownSignals: true

            onLyricsUpdated: {
                fullscreenLyricsLayer.fsLoadLyricsFromBridge()
            }

            onPositionChanged: {
                if (fsLyricsLineModel.count > 0) {
                    fullscreenLyricsLayer.fsUpdateActiveLine()
                }
            }

            onLyricLineChanged: {
                if (fsLyricsLineModel.count > 0) {
                    fullscreenLyricsLayer.fsUpdateActiveLine()
                }
            }

            onCurrentSongChanged: {
                fsLyricsLineModel.clear()
                fullscreenLyricsLayer.fsActiveLineIndex = -1
                if (fsDelayLoadTimer) fsDelayLoadTimer.restart()
            }

            onIsFullscreenLyricsChanged: {
                if (qmlBridge && qmlBridge.isFullscreenLyrics && fsLyricsLineModel.count === 0) {
                    if (qmlBridge.hasLyrics) {
                        fullscreenLyricsLayer.fsLoadLyricsFromBridge()
                    } else if (qmlBridge.currentSongTitle && qmlBridge.currentSongTitle !== "未在播放") {
                        if (fsDelayLoadTimer) fsDelayLoadTimer.restart()
                    }
                }
            }
        }

        Timer {
            id: fsDelayLoadTimer
            interval: 500
            onTriggered: {
                if (qmlBridge && qmlBridge.hasLyrics) {
                    fullscreenLyricsLayer.fsLoadLyricsFromBridge()
                } else if (qmlBridge && qmlBridge.currentSongTitle && qmlBridge.currentSongTitle !== "未在播放") {
                    qmlBridge.loadLyricsForCurrentSong()
                }
            }
        }

        function fsLoadLyricsFromBridge() {
            fsLyricsLineModel.clear()
            var lyrics = qmlBridge ? qmlBridge.lyricsList : null
            if (!lyrics || lyrics.length === 0) return
            var addedCount = 0
            for (var i = 0; i < lyrics.length; i++) {
                var line = lyrics[i]
                var text = line.text || ""
                var translation = line.translation || ""
                // C++ lyricsList() 返回的是 "time" 字段，不是 "timestamp"
                var timestamp = line.timestamp || line.time || 0
                if (text.length === 0) continue
                fsLyricsLineModel.append({
                    "text": text,
                    "translation": translation,
                    "timestamp": timestamp
                })
                addedCount++
            }
            fsActiveLineIndex = -1
        }

        function fsUpdateActiveLine() {
            if (!qmlBridge) return
            var newIndex = qmlBridge.currentLyricIndex
            if (newIndex !== fsActiveLineIndex && newIndex >= 0) {
                fsActiveLineIndex = newIndex
                if (fsLyricsListView.count > newIndex) {
                    fsLyricsListView.positionViewAtIndex(newIndex, ListView.Center)
                }
            }
        }

    }

    // ========== Album Page Overlay ==========
    // 半透明模态遮罩
    Rectangle {
        id: albumBackdrop
        z: 998
        anchors.fill: parent
        color: themeManager.darkOverlay
        visible: albumVisible
        opacity: albumVisible ? 1 : 0

        Behavior on opacity { NumberAnimation { duration: 200 } }

        MouseArea {
            anchors.fill: parent
            onClicked: { closeAlbum() }
        }
    }

    Loader {
        id: albumPageLoader
        z: 999
        anchors.fill: parent
        source: "pages/AlbumPage.qml"
        active: albumVisible
        // 不能用 asynchronous:true，否则 onLoaded 和属性绑定存在时序问题
        visible: albumVisible && status === Loader.Ready

        property string _boundKeyword: appWindow.albumKeyword
        property string _boundTitle: appWindow.albumTitle

        on_BoundKeywordChanged: {
            if (item && _boundKeyword) {
                item.albumKeyword = _boundKeyword
            }
        }
        on_BoundTitleChanged: {
            if (item && _boundTitle) {
                item.albumTitle = _boundTitle
            }
        }

        onLoaded: {
            if (item) {
                // 必须先设置 onlineMusic 和 qmlBridge，再设置 albumKeyword
                // 否则 onAlbumKeywordChanged 触发时 onlineMusic 还是 null
                item.onlineMusic = qmlBridge ? qmlBridge.onlineMusicService : null
                item.qmlBridge = qmlBridge
                item.appWindow = appWindow
                item.albumTitle = appWindow.albumTitle
                item.albumKeyword = appWindow.albumKeyword
                // 兜底：手动触发加载（防止 onAlbumKeywordChanged 因 onlineMusic=null 而跳过）
                if (item.initLoad && item.albumKeyword) {
                    item.hasInitialized = false
                    item.initLoad()
                }
            }
        }

        onActiveChanged: {
            // active state changed
        }

        Behavior on opacity {
            NumberAnimation { duration: 250 }
        }
    }

    // ========== 个人中心侧边面板 ==========
    Loader {
        id: profilePanelLoader
        z: 1001
        anchors.fill: parent
        source: "widgets/ProfilePanel.qml"
        active: true
        visible: status === Loader.Ready

        property bool panelOpen: false

        onPanelOpenChanged: {
            if (item) {
                item.panelOpen = panelOpen
            }
        }

        onLoaded: {
            if (item) {
                item.panelOpen = panelOpen
            }
        }
    }

    // ========== 播放队列面板（暂禁用 - 组件待实现）==========
    // QueuePanel {
    //     id: queuePanel
    //     y: appWindow.height - 140
    // }

    // ========== 评论弹出面板（网易云/QQ音乐风格）==========
    property bool commentPopupVisible: false

    Rectangle {
        id: commentPopupBackdrop
        z: 997
        anchors.fill: parent
        color: themeManager.darkOverlay
        visible: commentPopupVisible
        opacity: commentPopupVisible ? 1 : 0

        Behavior on opacity { NumberAnimation { duration: 200 } }

        MouseArea {
            anchors.fill: parent
            onClicked: commentPopupVisible = false
        }
    }

    Rectangle {
        id: commentPopup
        z: 998
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: Math.min(580, parent.height * 0.7)
        radius: 16
        clip: true
        color: themeManager.cardBg
        visible: commentPopupVisible
        y: commentPopupVisible ? 0 : height

        Behavior on y { NumberAnimation { duration: 300; easing.type: Easing.OutCubic } }

        // 顶部拖拽把手
        Rectangle {
            anchors.top: parent.top
            anchors.topMargin: 8
            anchors.horizontalCenter: parent.horizontalCenter
            width: 40
            height: 4
            radius: 2
            color: themeManager.textMuted
            opacity: 0.5
        }

        // 顶部栏：歌曲信息 + 关闭按钮
        Rectangle {
            id: commentPopupHeader
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 80
            color: "transparent"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 12

                // 封面
                Rectangle {
                    Layout.preferredWidth: 52
                    Layout.preferredHeight: 52
                    radius: 8
                    color: themeManager.backgroundTertiary
                    clip: true

                    Image {
                        anchors.fill: parent
                        source: qmlBridge ? qmlBridge.currentAlbumArt : ""
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        cache: true
                        visible: status === Image.Ready
                    }

                    Rectangle {
                        anchors.fill: parent
                        visible: !qmlBridge || !qmlBridge.currentAlbumArt || qmlBridge.currentAlbumArt === ""
                        color: themeManager.accent
                        opacity: 0.3

                        Text {
                            anchors.centerIn: parent
                            text: "\uD83C\uDFB5"
                            font.pixelSize: themeManager.fontSizeHeadline
                        }
                    }
                }

                // 歌曲信息
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        text: qmlBridge ? (qmlBridge.currentSongTitle || "\u672A\u5728\u64AD\u653E") : "\u672A\u5728\u64AD\u653E"
                        font.pixelSize: themeManager.fontSizeSection
                        font.weight: Font.Bold
                        color: themeManager.textPrimary
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    Text {
                        text: (qmlBridge && qmlBridge.commentManager) ?
                              (commentPopup.songCommentCount > 0 ? commentPopup.songCommentCount + " \u6761\u8BC4\u8BBA" : "\u6682\u65E0\u8BC4\u8BBA") : ""
                        font.pixelSize: themeManager.fontSizeSmall
                        color: themeManager.textSecondary
                    }
                }

                // 关闭按钮
                Rectangle {
                    Layout.preferredWidth: 32
                    Layout.preferredHeight: 32
                    radius: 16
                    color: closeCommentMouse.containsMouse ? themeManager.backgroundTertiary : "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: "\u2715"
                        font.pixelSize: themeManager.fontSizeSection
                        color: themeManager.textSecondary
                    }

                    MouseArea {
                        id: closeCommentMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingCursor
                        onClicked: commentPopupVisible = false
                    }
                }
            }

            Rectangle {
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                height: 1
                color: themeManager.dividerColor
            }
        }

        // 评论列表 — 直接通过 qmlBridge 访问 CommentManager
        property int songCommentCount: 0

        ListModel {
            id: commentPopupModel
        }

        function getCommentMgr() {
            return qmlBridge ? qmlBridge.commentManager : null
        }

        function loadCurrentSongComments() {
            commentPopupModel.clear()
            var mgr = getCommentMgr()
            if (!mgr || !qmlBridge) {
                return
            }
            var title = qmlBridge.currentSongTitle || ""
            var artist = qmlBridge.currentSongArtist || ""
            if (!title || title === "\u672A\u5728\u64AD\u653E") {
                songCommentCount = 0
                return
            }
            var comments = mgr.getComments(title, artist)
            songCommentCount = comments.length
            for (var i = comments.length - 1; i >= 0; i--) {
                var c = comments[i]
                commentPopupModel.append({
                    "text": c.text || "",
                    "timestamp": c.timestamp || "",
                    "rating": c.rating || 0,
                    "username": c.username || "匿名用户",
                    "commentId": c.commentId !== undefined ? String(c.commentId) : "",
                    "userId": c.userId !== undefined ? c.userId : 0
                })
            }
        }

        // 连接信号以自动刷新
        Connections {
            target: qmlBridge ? qmlBridge.commentManager : null
            ignoreUnknownSignals: true
            onCommentsChanged: {
                commentPopup.loadCurrentSongComments()
            }
        }

        // 评论面板可见时加载评论
        onVisibleChanged: {
            if (visible) {
                loadCurrentSongComments()
            }
        }

        ListView {
            id: commentPopupListView
            anchors.top: commentPopupHeader.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: commentInputBar.top
            anchors.margins: 0
            clip: true
            model: commentPopupModel
            spacing: 0

            // 空状态
            Text {
                visible: commentPopupListView.count === 0
                anchors.centerIn: parent
                text: "\uD83D\uDCAC \u8FD8\u6CA1\u6709\u8BC4\u8BBA\uFF0C\u8BF4\u70B9\u4EC0\u4E48\u5427"
                font.pixelSize: 15
                color: themeManager.textMuted
                horizontalAlignment: Text.AlignHCenter
            }

            delegate: Rectangle {
                width: commentPopupListView.width
                height: commentContentColumn.implicitHeight + 24
                color: index % 2 === 0 ? "transparent" : themeManager.backgroundSecondary

                ColumnLayout {
                    id: commentContentColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: themeManager.pageMargin
                    anchors.rightMargin: themeManager.pageMargin
                    spacing: 6

                    // 顶部：用户名 + 时间 + 评分
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Rectangle {
                            Layout.preferredWidth: 28
                            Layout.preferredHeight: 28
                            radius: 14
                            color: themeManager.accent
                            opacity: 0.7

                            Text {
                                anchors.centerIn: parent
                                text: "\uD83D\uDC64"
                                font.pixelSize: 14
                            }
                        }

                        Text {
                            text: model.username || "匿名用户"
                            font.pixelSize: 13
                            font.weight: Font.Medium
                            color: themeManager.textPrimary
                        }

                        // 星级评分
                        Text {
                            text: {
                                var r = model.rating || 0
                                var stars = ""
                                for (var i = 0; i < 5; i++) {
                                    stars += i < r ? "\u2B50" : "\u2606"
                                }
                                return stars
                            }
                            font.pixelSize: 10
                        }

                        Item { Layout.fillWidth: true }

                        Text {
                            text: model.timestamp || ""
                            font.pixelSize: 11
                            color: themeManager.textMuted
                        }

                        // 删除按钮（仅显示当前用户的评论）
                        Rectangle {
                            visible: {
                                var auth = qmlBridge ? qmlBridge.authService : null
                                return auth && auth.isLoggedIn && model.userId === auth.currentUserId
                            }
                            Layout.preferredWidth: 24
                            Layout.preferredHeight: 24
                            radius: 12
                            color: deleteCommentMouse.containsMouse ? "#FF4444" : "transparent"

                            Text {
                                anchors.centerIn: parent
                                text: "\uD83D\uDDD1"
                                font.pixelSize: 11
                            }

                            MouseArea {
                                id: deleteCommentMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    var mgr = getCommentMgr()
                                    if (!mgr || !qmlBridge) return
                                    var title = qmlBridge.currentSongTitle || ""
                                    var artist = qmlBridge.currentSongArtist || ""
                                    var commentId = model.commentId || ""
                                    if (commentId) {
                                        mgr.deleteCommentById(title, artist, commentId)
                                    } else {
                                        // 兼容旧评论（无commentId），使用索引
                                        mgr.deleteComment(title, artist, index)
                                    }
                                }
                            }
                        }
                    }

                    // 评论内容
                    Text {
                        text: model.text || ""
                        font.pixelSize: 14
                        color: themeManager.textPrimary
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                        lineHeight: 1.4
                    }
                }
            }

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
                width: 4
                contentItem: Rectangle {
                    radius: 2
                    color: themeManager.textMuted
                    opacity: 0.4
                }
            }
        }

        // 底部输入栏
        Rectangle {
            id: commentInputBar
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: 64
            color: themeManager.backgroundSecondary

            Rectangle {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                height: 1
                color: themeManager.dividerColor
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 10

                // 星级评分：点击第N颗星直接设为N星，支持悬停预览
                Row {
                    id: commentRatingRow
                    spacing: 2
                    property int rating: 0
                    property int hoverRating: 0

                    Repeater {
                        model: 5
                        Text {
                            id: starText
                            property int starIndex: index + 1
                            text: {
                                var active = commentRatingRow.hoverRating > 0
                                    ? commentRatingRow.hoverRating
                                    : commentRatingRow.rating
                                return starIndex <= active ? "\u2B50" : "\u2606"
                            }
                            font.pixelSize: 20
                            color: starIndex <= (commentRatingRow.hoverRating > 0 ? commentRatingRow.hoverRating : commentRatingRow.rating)
                                   ? "#FFD700" : themeManager.textMuted

                            MouseArea {
                                anchors.fill: parent
                                anchors.margins: -4
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor

                                onEntered: commentRatingRow.hoverRating = starText.starIndex
                                onExited: commentRatingRow.hoverRating = 0
                                onClicked: {
                                    commentRatingRow.rating = starText.starIndex
                                    commentRatingRow.hoverRating = 0
                                }
                            }
                        }
                    }
                }

                TextField {
                    id: commentInputField
                    Layout.fillWidth: true
                    Layout.preferredHeight: 38
                    placeholderText: "\u8BF4\u70B9\u4EC0\u4E48..."
                    font.pixelSize: 14
                    color: themeManager.textPrimary

                    background: Rectangle {
                        radius: 19
                        color: themeManager.backgroundTertiary
                        border.width: commentInputField.activeFocus ? 2 : 0
                        border.color: themeManager.accent
                    }

                    onAccepted: commentInputBar.submitComment()
                }

                Rectangle {
                    Layout.preferredWidth: 38
                    Layout.preferredHeight: 38
                    radius: 19
                    color: (commentInputField.text.trim().length > 0) ? themeManager.accent : themeManager.textMuted
                    opacity: (commentInputField.text.trim().length > 0) ? 1.0 : 0.5

                    Behavior on opacity { NumberAnimation { duration: 150 } }

                    Text {
                        anchors.centerIn: parent
                        text: "\u27A4"
                        font.pixelSize: themeManager.fontSizeLarge
                        color: themeManager.textInverse
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: commentInputBar.submitComment()
                    }
                }
            }

            function submitComment() {
                var mgr = qmlBridge ? qmlBridge.commentManager : null
                console.log("[CommentPopup] submitComment called, mgr=" + !!mgr + ", qmlBridge=" + !!qmlBridge)

                // 未登录提示
                var auth = qmlBridge ? qmlBridge.authService : null
                if (!auth || !auth.isLoggedIn) {
                    loginPromptText.visible = true
                    loginPromptTimer.start()
                    profilePanelLoader.panelOpen = true
                    return
                }
                loginPromptText.visible = false

                var text = commentInputField.text.trim()
                if (!text || !mgr || !qmlBridge) {
                    return
                }

                var title = qmlBridge.currentSongTitle || ""
                var artist = qmlBridge.currentSongArtist || ""
                var albumArt = qmlBridge.currentAlbumArt || ""

                if (!title || title === "\u672A\u5728\u64AD\u653E") {
                    return
                }

                var rating = commentRatingRow.rating
                var username = auth.currentNickname || auth.currentUsername || "匿名用户"

                var success = mgr.addComment(title, artist, albumArt, text, rating, username)

                if (success) {
                    commentInputField.text = ""
                    commentRatingRow.rating = 0
                    commentRatingRow.hoverRating = 0
                    commentPopupListView.positionViewAtEnd()
                }
            }
        }

        // 未登录提示
        Text {
            id: loginPromptText
            z: 999
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: commentInputBar.top
            anchors.bottomMargin: 8
            text: "\uD83D\uDD12 请先登录后再评论"
            font.pixelSize: 12
            color: themeManager.dangerColor
            visible: false
            opacity: visible ? 1 : 0

            Behavior on opacity { NumberAnimation { duration: 200 } }
        }

        Timer {
            id: loginPromptTimer
            interval: 3000
            repeat: false
            onTriggered: loginPromptText.visible = false
        }
    }

    // NOTE: Component.onCompleted已移到Window声明开头
}
