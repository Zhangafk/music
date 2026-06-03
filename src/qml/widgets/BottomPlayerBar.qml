import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

Rectangle {
    id: bottomPlayerBar
    height: themeManager.bottomBarHeight
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.bottom: parent.bottom

    // 外部传入 appWindow 引用，避免 parent 链遍历
    property var appWindow: null

    color: themeManager.backgroundPrimary

    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: themeManager.dividerColor
    }
    
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: themeManager.paddingLarge
        anchors.rightMargin: themeManager.paddingLarge
        spacing: themeManager.spacingLarge
        
        // Left: Song Info + Lyrics Preview
    RowLayout {
        Layout.preferredWidth: 280
        spacing: themeManager.spacingMedium

        Rectangle {
            Layout.preferredWidth: themeManager.coverSizeLarge
            Layout.preferredHeight: themeManager.coverSizeLarge
            radius: themeManager.radiusButton
            color: themeManager.backgroundTertiary
            clip: true
            
            Image {
                anchors.fill: parent
                source: getCurrentAlbumArt()
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                cache: true

                // 当图片加载失败时显示默认图标
                Rectangle {
                    anchors.fill: parent
                    color: themeManager.backgroundTertiary
                    visible: parent.status === Image.Error || parent.status === Image.Null

                    Text {
                        anchors.centerIn: parent
                        text: "\uD83C\uDFB5"
                        font.pixelSize: 22
                        color: themeManager.textMuted
                    }
                }

                onStatusChanged: {
                }
            }
            
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    if (qmlBridge) {
                        qmlBridge.isFullscreenLyrics = true
                    }
                }
            }
        }
        
        ColumnLayout {
            Layout.fillWidth: true
            spacing: themeManager.spacingMicro

            Text {
                text: qmlBridge.currentSongTitle || "未在播放"
                font.pixelSize: themeManager.fontSizeBody
                font.weight: Font.Medium
                color: themeManager.textPrimary
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            
            Text {
                text: qmlBridge.currentSongArtist || "未知艺术家"
                font.pixelSize: themeManager.fontSizeTiny
                color: themeManager.textSecondary
                elide: Text.ElideRight
                Layout.fillWidth: true
            }

            // Lyrics preview (single line)
            Text {
                visible: qmlBridge.hasLyrics && qmlBridge.currentLyricLine !== ""
                text: qmlBridge.currentLyricLine || ""
                font.pixelSize: 10
                color: themeManager.accent
                elide: Text.ElideRight
                Layout.fillWidth: true

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    hoverEnabled: true

                    onEntered: parent.color = themeManager.textPrimary
                    onExited: parent.color = themeManager.accent

                    onClicked: {
                        if (qmlBridge) {
                            qmlBridge.isFullscreenLyrics = true
                        }
                    }
                }
            }
        }
        
        Button {
            id: favoriteButton
            property bool isFav: false
            text: isFav ? "❤️" : "♡"
            implicitWidth: themeManager.buttonSizeTextH
            implicitHeight: themeManager.buttonSizeTextH
            flat: true
            font.pixelSize: 16

            Component.onCompleted: updateFavoriteState()
            
            contentItem: Text {
                text: parent.text
                font: parent.font
                color: parent.isFav ? themeManager.dangerColor : themeManager.textMuted
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            
            function updateFavoriteState() {
                if (qmlBridge && qmlBridge.currentSongTitle) {
                    var songId = qmlBridge.currentSongTitle + "|" + (qmlBridge.currentSongArtist || "")
                    isFav = qmlBridge.isFavorite(songId)
                } else {
                    isFav = false
                }
            }
            
            Connections {
                target: qmlBridge
                onFavoriteToggled: {
                    if (qmlBridge && qmlBridge.currentSongTitle) {
                        var currentId = qmlBridge.currentSongTitle + "|" + (qmlBridge.currentSongArtist || "")
                        if (songId === currentId) {
                            favoriteButton.isFav = isFavorite
                        }
                    }
                }
                onCurrentSongChanged: {
                    favoriteButton.updateFavoriteState()
                }
                onCurrentSongArtistChanged: {
                    favoriteButton.updateFavoriteState()
                }
            }
            
            onClicked: {
                if (qmlBridge) {
                    var title = qmlBridge.currentSongTitle || "Unknown"
                    var artist = qmlBridge.currentSongArtist || "Unknown Artist"
                    var songId = qmlBridge.currentOnlineSongId || ""
                    var albumArt = qmlBridge.currentAlbumArt || ""
                    qmlBridge.toggleFavorite(title, artist, 0, "", songId, albumArt)
                }
            }
        }
    }
        
        // Center: Controls + Progress
        ColumnLayout {
            Layout.fillWidth: true
            Layout.maximumWidth: 500
            spacing: themeManager.spacingTiny

            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 20

                Button {
                    text: "🔀"
                    implicitWidth: themeManager.buttonSizeSmall
                    implicitHeight: themeManager.buttonSizeSmall
                    flat: true
                    font.pixelSize: themeManager.fontSizeNav
                    checkable: true
                }

                Button {
                    text: "⏮"
                    implicitWidth: themeManager.buttonSizeSmall
                    implicitHeight: themeManager.buttonSizeSmall
                    flat: true
                    font.pixelSize: 16
                    onClicked: qmlBridge.previousTrack()
                }

                Rectangle {
                    width: themeManager.buttonSizePrimary
                    height: themeManager.buttonSizePrimary
                    radius: 20
                    color: themeManager.accent

                    Text {
                        anchors.centerIn: parent
                        text: qmlBridge.isPlaying ? "⏸" : "▶"
                        font.pixelSize: 16
                        color: themeManager.textInverse
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: qmlBridge.togglePlayPause()
                    }
                }

                Button {
                    text: "⏭"
                    implicitWidth: themeManager.buttonSizeSmall
                    implicitHeight: themeManager.buttonSizeSmall
                    flat: true
                    font.pixelSize: 16
                    onClicked: qmlBridge.nextTrack()
                }

                Button {
                    text: "🔁"
                    implicitWidth: themeManager.buttonSizeSmall
                    implicitHeight: themeManager.buttonSizeSmall
                    flat: true
                    font.pixelSize: themeManager.fontSizeNav
                    checkable: true
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: themeManager.spacingSmall
                
                Text {
                    text: formatTime(qmlBridge.position || 0)
                    font.pixelSize: 10
                    color: themeManager.textMuted
                    Layout.preferredWidth: themeManager.buttonSizeSmall
                    horizontalAlignment: Text.AlignRight
                }
                
                Slider {
                    id: progressSlider
                    Layout.fillWidth: true
                    from: 0
                    to: qmlBridge.duration || 100
                    value: qmlBridge.position || 0
                    
                    background: Rectangle {
                        radius: 2
                        color: themeManager.backgroundTertiary
                        
                        Rectangle {
                            width: progressSlider.visualPosition * parent.width
                            height: parent.height
                            radius: 2
                            color: themeManager.accent
                        }
                    }
                    
                    handle: Rectangle {
                        x: progressSlider.visualPosition * (progressSlider.availableWidth - width)
                        y: (parent.height - height) / 2
                        width: 10
                        height: 10
                        radius: 5
                        color: themeManager.accent
                        visible: progressSlider.pressed || progressSlider.hovered
                    }
                    
                    onPressedChanged: {
                        if (!pressed) {
                            qmlBridge.seek(progressSlider.value)
                        }
                    }
                }
                
                Text {
                    text: formatTime(qmlBridge.duration || 0)
                    font.pixelSize: 10
                    color: themeManager.textMuted
                    Layout.preferredWidth: themeManager.buttonSizeSmall
                }
            }
        }

        // Right: Volume + Extra
        RowLayout {
            Layout.preferredWidth: 220
            spacing: themeManager.spacingSmall

            Text {
                text: qmlBridge.volume > 66 ? "🔊" :
                      qmlBridge.volume > 33 ? "🔉" : "🔈"
                font.pixelSize: themeManager.fontSizeNav
            }
            
            Slider {
                id: volumeSlider
                Layout.preferredWidth: 80
                from: 0
                to: 100
                value: qmlBridge.volume || 70
                
                background: Rectangle {
                    radius: 2
                    color: themeManager.backgroundTertiary
                    
                    Rectangle {
                        width: volumeSlider.visualPosition * parent.width
                        height: parent.height
                        radius: 2
                        color: themeManager.accent
                    }
                }
                
                handle: Rectangle {
                    x: volumeSlider.visualPosition * (volumeSlider.availableWidth - width)
                    y: (parent.height - height) / 2
                    width: 8
                    height: 8
                    radius: themeManager.radiusButton
                    color: themeManager.accent
                    visible: volumeSlider.pressed || volumeSlider.hovered
                }
                
                onValueChanged: qmlBridge.volume = value
            }
            
            Button {
                id: commentBtn
                implicitWidth: themeManager.buttonSizeTextH
                implicitHeight: themeManager.buttonSizeTextH
                flat: true
                onClicked: {
                    if (appWindow) {
                        appWindow.commentPopupVisible = true
                    }
                }
                contentItem: Text {
                    text: "\uD83D\uDCAC"
                    font.pixelSize: themeManager.fontSizeNav
                    color: themeManager.textMuted
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: "transparent"
                }
            }

            Button {
                id: playlistBtn
                implicitWidth: themeManager.buttonSizeTextH
                implicitHeight: themeManager.buttonSizeTextH
                flat: true
                onClicked: {}
                contentItem: Text {
                    text: "\uD83D\uDCCB"
                    font.pixelSize: themeManager.fontSizeNav
                    color: themeManager.textMuted
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: "transparent"
                }
            }
        }
    }
    
    function formatTime(seconds) {
        if (!seconds || seconds < 0) return "00:00"
        
        var mins = Math.floor(seconds / 60)
        var secs = Math.floor(seconds % 60)
        
        return (mins < 10 ? "0" : "") + mins + ":" + (secs < 10 ? "0" : "") + secs
    }
    
    // 获取当前播放歌曲的封面图
    function getCurrentAlbumArt() {
        // 优先使用 QmlBridge 暴露的当前封面属性（在线歌曲会正确设置此值）
        if (qmlBridge && qmlBridge.currentAlbumArt && qmlBridge.currentAlbumArt !== "") {
            return qmlBridge.currentAlbumArt
        }
        // 其次从扫描列表中查找当前歌曲的封面
        if (qmlBridge && qmlBridge.scannedSongsList) {
            var title = qmlBridge.currentSongTitle
            var artist = qmlBridge.currentSongArtist
            for (var i = 0; i < qmlBridge.scannedSongsList.length; i++) {
                var song = qmlBridge.scannedSongsList[i]
                if (song.title === title && song.artist === artist) {
                    if (song.albumArt && song.albumArt !== "qrc:/qml/images/default-cover.png") {
                        return song.albumArt
                    }
                    break
                }
            }
        }
        return "qrc:/qml/images/default-cover.png"
    }
    
    // QQ音乐风格 - 迷你歌曲信息弹窗（点击底部栏非封面区域时弹出）
    Rectangle {
        id: miniPlayerPopup
        x: 0
        y: -themeManager.miniPlayerCoverSize - themeManager.spacingXLarge - themeManager.spacingLarge
        width: parent.width
        height: themeManager.miniPlayerCoverSize + themeManager.spacingXLarge + themeManager.spacingLarge
        visible: false
        color: themeManager.lyricsBackground
        z: 100

        // 模糊封面背景
        Image {
            anchors.fill: parent
            source: qmlBridge && qmlBridge.currentAlbumArt ? qmlBridge.currentAlbumArt : ""
            fillMode: Image.PreserveAspectCrop
            opacity: 0.2
            smooth: true
            visible: status === Image.Ready
        }

        // 暗色遮罩
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(10/255,10/255,20/255,0.67) }
                GradientStop { position: 1.0; color: Qt.rgba(10/255,10/255,20/255,0.93) }
            }
        }

        // 顶部关闭栏
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 40
            color: "transparent"

            Text {
                anchors.left: parent.left
                anchors.leftMargin: themeManager.paddingLarge
                anchors.verticalCenter: parent.verticalCenter
                text: "✕"
                font.pixelSize: 16
                color: themeManager.lightOverlay
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: miniPlayerPopup.visible = false
                }
            }

            Text {
                anchors.centerIn: parent
                text: "正在播放"
                font.pixelSize: themeManager.fontSizeBody
                color: themeManager.lyricsFutureLine
            }

            Text {
                anchors.right: parent.right
                anchors.rightMargin: themeManager.paddingLarge
                anchors.verticalCenter: parent.verticalCenter
                text: "展开歌词 >"
                font.pixelSize: themeManager.fontSizeBody
                color: themeManager.accent
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        miniPlayerPopup.visible = false
                        if (qmlBridge) qmlBridge.isFullscreenLyrics = true
                    }
                }
            }
        }

        // 中间：封面 + 歌曲信息
        RowLayout {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: 10
            spacing: themeManager.spacingXLarge

            // 封面
            Rectangle {
                Layout.preferredWidth: themeManager.miniPlayerCoverSize
                Layout.preferredHeight: themeManager.miniPlayerCoverSize
                radius: themeManager.radiusCard
                color: themeManager.backgroundTertiary
                clip: true

                Image {
                    anchors.fill: parent
                    source: getCurrentAlbumArt()
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    cache: true
                    visible: status === Image.Ready
                }

                Rectangle {
                    anchors.fill: parent
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: themeManager.gradientStart }
                        GradientStop { position: 1.0; color: themeManager.gradientEnd }
                    }
                    visible: getCurrentAlbumArt() === "qrc:/qml/images/default-cover.png"

                    Text {
                        anchors.centerIn: parent
                        text: "🎵"
                        font.pixelSize: 56
                    }
                }

                // 播放动画
                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 40
                    height: 3
                    radius: 1.5
                    color: themeManager.accent

                    SequentialAnimation on opacity {
                        loops: Animation.Infinite
                        NumberAnimation { to: 1.0; duration: 300 }
                        NumberAnimation { to: 0.3; duration: 300 }
                    }

                    visible: qmlBridge && qmlBridge.isPlaying
                }
            }

            // 歌曲信息
            ColumnLayout {
                Layout.preferredWidth: 240
                spacing: 8

                Text {
                    text: qmlBridge ? (qmlBridge.currentSongTitle || "未在播放") : "未在播放"
                    font.pixelSize: themeManager.fontSizeLarge
                    font.weight: Font.Bold
                    color: themeManager.textInverse
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                Text {
                    text: qmlBridge ? (qmlBridge.currentSongArtist || "") : ""
                    font.pixelSize: themeManager.fontSizeNav
                    color: themeManager.lyricsPastLine
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                // 迷你进度条
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 4
                    radius: 2
                    color: themeManager.darkOverlay

                    Rectangle {
                        width: qmlBridge ? (parent.width * Math.min(1, (qmlBridge.position || 0) / Math.max(1, qmlBridge.duration || 1))) : 0
                        height: parent.height
                        radius: 2
                        color: themeManager.accent
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: formatTime(qmlBridge ? qmlBridge.position : 0)
                        font.pixelSize: themeManager.fontSizeTiny
                        color: themeManager.lyricsFutureLine
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: formatTime(qmlBridge ? qmlBridge.duration : 0)
                        font.pixelSize: themeManager.fontSizeTiny
                        color: themeManager.lyricsFutureLine
                    }
                }

                // 播放控制
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: themeManager.spacingXLarge

                    Text {
                        text: "⏮"
                        font.pixelSize: 22
                        color: themeManager.lightOverlay
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: if (qmlBridge) qmlBridge.previousTrack()
                        }
                    }

                    Rectangle {
                        width: themeManager.coverSizeLarge; height: themeManager.coverSizeLarge; radius: themeManager.coverSizeLarge / 2
                        color: themeManager.accent

                        Text {
                            anchors.centerIn: parent
                            text: qmlBridge && qmlBridge.isPlaying ? "⏸" : "▶"
                            font.pixelSize: 22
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
                        font.pixelSize: 22
                        color: themeManager.lightOverlay
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: if (qmlBridge) qmlBridge.nextTrack()
                        }
                    }
                }
            }
        }
    }
}
