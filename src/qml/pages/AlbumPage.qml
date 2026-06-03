import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12

Page {
    id: albumPage
    background: Rectangle {
        color: themeManager.backgroundPrimary

        // 顶部半透明渐变遮罩
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 120
            opacity: 0.8
            gradient: Gradient {
                GradientStop { position: 0.0; color: themeManager.gradientStart }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }
    }

    property string albumTitle: ""
    property string albumKeyword: ""
    property var onlineMusic: null
    property var qmlBridge: null
    property var discoveryListModel: null
    property var appWindow: null

    property int currentPage: 1
    property bool isLoading: false
    property bool hasMore: true
    property bool hasInitialized: false

    // 当前正在播放的歌曲ID（用于在列表中高亮显示）
    property int currentlyPlayingSongId: 0
    property string currentlyPlayingTitle: ""

    function loadMore() {
        if (isLoading || !hasMore || !onlineMusic) return
        isLoading = true
        // 标记为专辑搜索，防止搜索结果污染推荐列表
        if (qmlBridge) qmlBridge.setAlbumSearchActive(true)
        onlineMusic.searchWithDetails(albumKeyword, 20)
    }

    function initLoad() {
        if (hasInitialized) return  // 防止重复初始化
        hasInitialized = true
        albumSongList.clear()
        currentPage = 1
        isLoading = false
        hasMore = true
        if (albumKeyword && onlineMusic) {
            loadMore()
        } else if (!albumKeyword) {
        } else if (!onlineMusic) {
            retryTimer.start()
        }
    }

    // 延迟重试定时器 - 确保onlineMusic设置后再加载
    Timer {
        id: retryTimer
        interval: 300
        onTriggered: {
            if (albumKeyword && onlineMusic) {
                hasInitialized = false  // 重置以便重新初始化
                initLoad()
            } else {
            }
        }
    }

    onAlbumKeywordChanged: {
        hasInitialized = false  // 关键词变了，重置初始化状态
        if (albumKeyword && onlineMusic) {
            initLoad()
        }
    }

    onOnlineMusicChanged: {
        if (albumKeyword && onlineMusic && !hasInitialized) {
            initLoad()
        }
    }

    Component.onCompleted: {
        if (albumKeyword && onlineMusic) {
            initLoad()
        }
    }

    ListModel {
        id: albumSongList
    }

    // 监听播放状态变化，更新当前播放歌曲的高亮
    Connections {
        target: qmlBridge
        ignoreUnknownSignals: true

        onCurrentSongChanged: {
            if (qmlBridge) {
                currentlyPlayingTitle = qmlBridge.currentSongTitle || ""
            }
        }

        onPlayerStateChanged: {
            // 播放状态变化时更新UI
        }
    }

    Connections {
        target: onlineMusic
        ignoreUnknownSignals: true

        onSearchWithDetailsCompleted: {
            isLoading = false
            if (songs && songs.length > 0) {
                for (var i = 0; i < Math.min(songs.length, 20); i++) {
                    var s = songs[i]
                    albumSongList.append({
                        "title": s.title || "",
                        "artist": s.artist || "",
                        "albumArt": s.albumArt || s.coverUrl || "",
                        "id": s.id || "",
                        "songId": s.songId || 0,
                        "duration": s.duration || 0,
                        "isOnline": true
                    })
                }
                // 批量预取封面到本地缓存
                if (qmlBridge) {
                    for (var j = 0; j < Math.min(songs.length, 20); j++) {
                        var art = songs[j].albumArt || songs[j].coverUrl || ""
                        if (art && art !== "") {
                            qmlBridge.getCachedCoverUrl(art)
                        }
                    }
                }
                hasMore = songs.length >= 20
            } else {
                hasMore = false
            }
            currentPage++
        }

        onSearchFailed: {
            isLoading = false
            hasMore = false
            if (albumSongList.count === 0) {
                albumSongList.append({
                    "title": "\u26A0 加载失败，请稍后重试",
                    "artist": errorMsg || "网络请求失败",
                    "albumArt": "",
                    "id": "",
                    "songId": 0,
                    "duration": 0,
                    "isOnline": false
                })
            }
        }
    }

    // 底部迷你播放条 - 在专辑页底部显示当前播放歌曲的进度
    Rectangle {
        id: albumMiniPlayer
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: themeManager.miniPlayerHeight
        color: themeManager.surfaceOverlay
        visible: qmlBridge && qmlBridge.isPlaying && qmlBridge.currentSongTitle && qmlBridge.currentSongTitle !== "未在播放"
        z: 50

        // 顶部细线
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 1
            color: themeManager.gradientStart; opacity: 0.2
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: themeManager.paddingNormal
            anchors.rightMargin: themeManager.paddingNormal
            spacing: 10

            // 当前播放封面
            Rectangle {
                Layout.preferredWidth: themeManager.buttonSizePrimary
                Layout.preferredHeight: themeManager.buttonSizePrimary
                radius: themeManager.radiusButton
                color: themeManager.surfaceElevated
                clip: true

                Image {
                    anchors.fill: parent
                    source: qmlBridge ? (qmlBridge.currentAlbumArt || "") : ""
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                }

                // 播放动画条
                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 24
                    height: 2
                    radius: 1
                    color: themeManager.accent
                    visible: qmlBridge && qmlBridge.isPlaying

                    SequentialAnimation on opacity {
                        loops: Animation.Infinite
                        NumberAnimation { to: 1.0; duration: 500 }
                        NumberAnimation { to: 0.3; duration: 500 }
                    }
                }
            }

            // 歌曲信息 + 进度
            ColumnLayout {
                Layout.fillWidth: true
                spacing: themeManager.spacingMicro

                Text {
                    text: qmlBridge ? (qmlBridge.currentSongTitle || "") : ""
                    font.pixelSize: themeManager.fontSizeSmall
                    font.weight: Font.Medium
                    color: themeManager.textInverse
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                // 迷你进度条
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 3
                    radius: 1.5
                    color: themeManager.darkOverlay

                    Rectangle {
                        width: parent.width * Math.min(1, (qmlBridge ? (qmlBridge.position || 0) : 0) / Math.max(1, qmlBridge ? (qmlBridge.duration || 1) : 1))
                        height: parent.height
                        radius: 1.5
                        color: themeManager.accent
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: formatAlbumTime(qmlBridge ? qmlBridge.position : 0)
                        font.pixelSize: themeManager.fontSizeMicro
                        color: themeManager.lyricsFutureLine
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: formatAlbumTime(qmlBridge ? qmlBridge.duration : 0)
                        font.pixelSize: themeManager.fontSizeMicro
                        color: themeManager.lyricsFutureLine
                    }
                }
            }

            // 播放/暂停按钮
            Rectangle {
                Layout.preferredWidth: themeManager.buttonSizePrimary
                Layout.preferredHeight: themeManager.buttonSizePrimary
                radius: themeManager.radiusPill
                color: themeManager.accent

                Text {
                    anchors.centerIn: parent
                    text: qmlBridge && qmlBridge.isPlaying ? "⏸" : "▶"
                    font.pixelSize: themeManager.fontSizeNav
                    color: themeManager.textInverse
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: if (qmlBridge) qmlBridge.togglePlayPause()
                }
            }

            // 打开全屏歌词按钮
            Text {
                text: "歌词"
                font.pixelSize: themeManager.fontSizeTiny
                color: themeManager.accent
                Layout.alignment: Qt.AlignVCenter

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (qmlBridge) qmlBridge.isFullscreenLyrics = true
                    }
                }
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: themeManager.paddingLarge
        anchors.bottomMargin: albumMiniPlayer.visible ? (themeManager.miniPlayerHeight + themeManager.spacingLarge) : themeManager.paddingLarge
        spacing: themeManager.spacingMedium

        RowLayout {
            Layout.fillWidth: true

            Button {
                text: "< 返回"
                onClicked: {
                    if (appWindow && appWindow.closeAlbum) {
                        appWindow.closeAlbum()
                    }
                }
                background: Rectangle { color: "transparent" }
                contentItem: Text {
                    text: parent.text
                    font.pixelSize: themeManager.fontSizeNav
                    color: themeManager.gradientStart
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Text {
                text: albumTitle || "专辑浏览"
                font.pixelSize: themeManager.fontSizeTitle
                font.bold: true
                color: themeManager.textPrimary
                Layout.fillWidth: true
            }

            Text {
                text: albumSongList.count + " 首歌曲"
                font.pixelSize: themeManager.fontSizeBody
                color: themeManager.textMuted
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: themeManager.textMuted
            opacity: 0.2
        }

        ListView {
            id: albumListView
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: albumSongList
            clip: true
            spacing: themeManager.spacingSix
            boundsBehavior: Flickable.StopAtBounds

            delegate: Rectangle {
                width: albumListView.width
                height: themeManager.songRowHeightXLarge
                radius: themeManager.radiusCard

                // 判断当前行是否正在播放
                property bool isCurrentlyPlaying: {
                    if (!qmlBridge || !qmlBridge.isPlaying) return false
                    var songTitle = model.title || ""
                    var currentTitle = qmlBridge.currentSongTitle || ""
                    return songTitle === currentTitle && songTitle !== ""
                }

                color: isCurrentlyPlaying ?
                       (themeManager.isDarkMode ? themeManager.accentDim : "#E8EAF6") :
                       (themeManager.isDarkMode ? themeManager.surfaceElevated : themeManager.surfaceColor)

                // 左侧播放指示条
                Rectangle {
                    visible: parent.isCurrentlyPlaying
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: 3
                    radius: 1.5
                    color: themeManager.accent
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: isCurrentlyPlaying ? themeManager.paddingNormal : themeManager.spacingSmall
                    anchors.rightMargin: themeManager.spacingSmall
                    anchors.topMargin: themeManager.spacingSix
                    anchors.bottomMargin: themeManager.spacingSix
                    spacing: themeManager.spacingMedium

                    Rectangle {
                        Layout.preferredWidth: themeManager.coverSizeLarge
                        Layout.preferredHeight: themeManager.coverSizeLarge
                        radius: themeManager.radiusCover
                        color: themeManager.backgroundSecondary
                        clip: true

                        property bool imageLoaded: false
                        property bool imageError: false

                        Image {
                            id: albumArtImage
                            anchors.fill: parent
                            source: model.albumArt || ""
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                            cache: true

                            onStatusChanged: {
                                if (status === Image.Ready) {
                                    parent.imageLoaded = true
                                    parent.imageError = false
                                } else if (status === Image.Error) {
                                    parent.imageError = true
                                    parent.imageLoaded = false
                                }
                            }
                        }

                        // 加载失败或没有封面时显示渐变占位
                        Rectangle {
                            anchors.fill: parent
                            gradient: Gradient {
                                GradientStop { position: 0.0; color: themeManager.gradientStart }
                                GradientStop { position: 1.0; color: themeManager.gradientEnd }
                            }
                            visible: !parent.imageLoaded || parent.imageError || !model.albumArt
                        }

                        Text {
                            anchors.centerIn: parent
                            text: model.title ? model.title.charAt(0).toUpperCase() : "🎵"
                            font.pixelSize: themeManager.fontSizeTitle
                            color: themeManager.textInverse
                            visible: !parent.imageLoaded || parent.imageError || !model.albumArt
                        }

                        // 正在播放的动画覆盖
                        Rectangle {
                            anchors.fill: parent
                            radius: themeManager.radiusCover
                            color: themeManager.overlayDark
                            visible: parent.parent.parent.isCurrentlyPlaying

                            // 音波动画
                            Row {
                                anchors.centerIn: parent
                                spacing: 3

                                Repeater {
                                    model: 3
                                    Rectangle {
                                        width: 3
                                        height: 8 + Math.random() * 10
                                        radius: 1.5
                                        color: themeManager.accent

                                        SequentialAnimation on height {
                                            loops: Animation.Infinite
                                            NumberAnimation {
                                                to: 6 + Math.random() * 14
                                                duration: 300 + Math.random() * 200
                                            }
                                            NumberAnimation {
                                                to: 4 + Math.random() * 6
                                                duration: 300 + Math.random() * 200
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMicro

                        Text {
                            text: model.title || "未知歌曲"
                            font.pixelSize: themeManager.fontSizeNav
                            font.bold: true
                            color: isCurrentlyPlaying ? themeManager.accent : themeManager.textPrimary
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        Text {
                            text: model.artist || "未知艺术家"
                            font.pixelSize: themeManager.fontSizeSmall
                            color: themeManager.textMuted
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        // 当前播放歌曲的进度条
                        Rectangle {
                            visible: isCurrentlyPlaying
                            Layout.fillWidth: true
                            Layout.preferredHeight: 2
                            radius: 1
                            color: themeManager.gradientStart; opacity: 0.2

                            Rectangle {
                                width: parent.width * Math.min(1, (qmlBridge ? (qmlBridge.position || 0) : 0) / Math.max(1, qmlBridge ? (qmlBridge.duration || 1) : 1))
                                height: parent.height
                                radius: 1
                                color: themeManager.accent
                            }
                        }
                    }

                    Text {
                        text: {
                            var dur = model.duration || 0
                            if (dur <= 0) return ""
                            var m = Math.floor(dur / 60)
                            var s = Math.floor(dur % 60)
                            return m + ":" + (s < 10 ? "0" : "") + s
                        }
                        font.pixelSize: themeManager.fontSizeSmall
                        color: themeManager.textMuted
                    }

                    // 播放按钮 - 当前播放时显示暂停图标
                    Button {
                        Layout.preferredWidth: themeManager.buttonSizePrimary
                        Layout.preferredHeight: themeManager.buttonSizePrimary
                        onClicked: {
                            if (isCurrentlyPlaying && qmlBridge) {
                                // 如果点击正在播放的歌曲，切换暂停/播放
                                qmlBridge.togglePlayPause()
                            } else {
                                var sid = parseInt(model.songId) || parseInt(model.id) || 0
                                if (onlineMusic && sid > 0) {
                                    onlineMusic.getUrlById(sid, model.title, model.artist, parseInt(model.duration) || 0, model.albumArt)
                                    currentlyPlayingTitle = model.title
                                }
                            }
                        }
                        background: Rectangle {
                            radius: themeManager.radiusPill
                            color: isCurrentlyPlaying ? themeManager.accent : themeManager.gradientStart
                        }
                        contentItem: Text {
                            text: isCurrentlyPlaying ?
                                  (qmlBridge && qmlBridge.isPlaying ? "⏸" : "▶") : "▶"
                            font.pixelSize: themeManager.fontSizeNav
                            color: themeManager.textInverse
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }

            footer: Item {
                width: albumListView.width
                height: 60

                RowLayout {
                    anchors.centerIn: parent
                    visible: isLoading || hasMore
                    spacing: themeManager.spacingSmall

                    Button {
                        text: isLoading ? "⏳ 加载中..." : "加载更多"
                        enabled: !isLoading && hasMore && onlineMusic
                        onClicked: loadMore()
                        Layout.alignment: Qt.AlignHCenter
                        background: Rectangle {
                            radius: 8
                            color: parent.enabled ? themeManager.gradientStart : themeManager.textMuted
                        }
                        contentItem: Text {
                            text: parent.text
                            font.pixelSize: themeManager.fontSizeBody
                            color: themeManager.textInverse
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }

            onContentYChanged: {
                if (contentY + height >= contentHeight - 100 && !isLoading && hasMore) {
                    loadMore()
                }
            }
        }
    }

    function formatAlbumTime(seconds) {
        if (!seconds || seconds < 0) return "00:00"
        var mins = Math.floor(seconds / 60)
        var secs = Math.floor(seconds % 60)
        return (mins < 10 ? "0" : "") + mins + ":" + (secs < 10 ? "0" : "") + secs
    }
}