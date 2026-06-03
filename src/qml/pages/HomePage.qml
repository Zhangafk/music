import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

Page {
    id: homePage
    background: Rectangle { color: themeManager.backgroundPrimary }

    property var onlineMusic: (qmlBridge && qmlBridge.onlineMusicService) ? qmlBridge.onlineMusicService : null
    property var appWindow: null
    property var qmlBridge: null

    // qmlBridge 由 Loader 在 onLoaded 中赋值，不能用 onCompleted（执行时 qmlBridge 还是 null）
    property bool __hasInitialized: false
    onQmlBridgeChanged: {
        if (qmlBridge && !__hasInitialized) {
            __hasInitialized = true
            qmlBridge.generateDailyRecommendations()
        }
    }
    // Loader 重新加载同一个 source 时不会触发 onLoaded/qmlBridgeChanged
    // 用 onAppWindowChanged 兜底
    onAppWindowChanged: {
        if (qmlBridge && !__hasInitialized) {
            __hasInitialized = true
            qmlBridge.generateDailyRecommendations()
        }
    }
    Flickable {
        id: flickableContent
        anchors.fill: parent
        contentHeight: contentColumn.implicitHeight + 40
        clip: true
        
        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
            width: 6
        }
        
        ColumnLayout {
            id: contentColumn
            width: parent.width - themeManager.pageMargin * 2
            x: themeManager.pageMargin
            spacing: themeManager.spacingPage
            
            // Search Bar for Discovery Page
            RowLayout {
                Layout.fillWidth: true
                spacing: themeManager.spacingMedium

                SearchBar {
                    id: homeSearchBar
                    Layout.fillWidth: true
                    placeholderText: "搜索推荐歌曲、歌手..."

                    onSearchTriggered: {
                        if (query.trim().length > 0 && appWindow) {
                            // 跳转到搜索页面，不在推荐列表中搜索
                            appWindow.openSearch(query.trim())
                        }
                    }

                    onSearchCleared: {
                        clearRecommendationFilter()
                    }
                }

                Button {
                    text: "🔍 搜索"
                    implicitHeight: themeManager.buttonSizePrimary
                    onClicked: {
                        var query = homeSearchBar.text.trim()
                        if (query.length > 0 && appWindow) {
                            // 跳转到搜索页面
                            appWindow.openSearch(query)
                        }
                    }
                }
            }
            
            // Top Banner
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 200
                radius: themeManager.radiusCard
                color: themeManager.accent
                clip: true
                
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: themeManager.spacingXLarge
                    spacing: themeManager.spacingXLarge
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium

                        Text {
                            text: "发现好音乐"
                            font.pixelSize: themeManager.fontSizeBanner
                            font.weight: Font.Bold
                            color: themeManager.textInverse
                        }
                        
                        Rectangle {
                            Layout.preferredWidth: 120
                            Layout.preferredHeight: 36
                        radius: themeManager.radiusPill
                        color: themeManager.textInverse

                            Text {
                                anchors.centerIn: parent
                                text: "开始探索"
                                font.pixelSize: themeManager.fontSizeBody
                                font.weight: Font.Medium
                                color: themeManager.accent
                            }
                            
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    if (qmlBridge) {
                                        // Scroll to recommendations section and refresh
                                        qmlBridge.generateAIRecommendations()
                                        
                                        // Visual feedback - scroll to recommendations
                                        flickableContent.contentY = recommendationList.y - 100
                                    }
                                }
                            }
                        }
                    }
                    
                    Rectangle {
                        Layout.preferredWidth: 140
                        Layout.preferredHeight: 140
                        radius: 70
                        color: Qt.rgba(1,1,1,0.13)
                        
                        Text {
                            anchors.centerIn: parent
                            text: "🎵"
                            font.pixelSize: 60
                        }
                    }
                }
            }
            
            // Recommendations Section
            ColumnLayout {
                Layout.fillWidth: true
                spacing: themeManager.spacingLarge

                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        text: "推荐歌单"
                        font.pixelSize: themeManager.fontSizeTitle
                        font.weight: Font.Bold
                        color: themeManager.textPrimary
                    }
                    
                    Item { Layout.fillWidth: true }
                    
                    Button {
                        text: "🔄 刷新"
                        implicitHeight: themeManager.buttonSizeTextH
                        flat: true
                        font.pixelSize: themeManager.fontSizeSmall
                        contentItem: Text {
                            text: parent.text
                            font.pixelSize: parent.font.pixelSize
                            color: themeManager.textSecondary
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        
                        onClicked: {
                            if (qmlBridge) {
                                // Always use smart simulated recommendations for discovery page
                                // This provides diverse demo content rather than just reordering local songs
                                qmlBridge.generateAIRecommendations()
                            }
                        }
                    }
                    
                    Text {
                        text: "查看全部 >"
                        font.pixelSize: themeManager.fontSizeSmall
                        color: themeManager.textMuted

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (appWindow && qmlBridge) {
                                    qmlBridge.generateAIRecommendations()
                                    appWindow.currentPage = "aiAssistant"
                                }
                            }
                        }
                    }
                }
                
                // Horizontal scrolling cards
                ListView {
                    id: recommendationList
                    Layout.fillWidth: true
                    Layout.preferredHeight: 220
                    orientation: ListView.Horizontal
                    spacing: themeManager.spacingLarge
                    clip: true

                    // Use real recommendations if available, otherwise use placeholder data
                    // 歌单分类卡片始终在最前面，歌曲在后面
                    model: {
                        if (isFilteringRecommendations && filteredRecommendationList.length > 0) {
                            return filteredRecommendationList
                        }
                        // 始终在前面插入歌单分类卡片
                        var playlistCards = getRecommendationPlaceholders()
                        if (qmlBridge && qmlBridge.aiRecommendationList.length > 0) {
                            return playlistCards.concat(qmlBridge.aiRecommendationList)
                        } else {
                            return playlistCards
                        }
                    }
                    
                    delegate: Rectangle {
                        width: themeManager.cardWidth
                        height: 220
                        color: "transparent"

                        // Generate unique gradient colors for each card based on index
                        property var gradientColors: [
                            ["#5B6CFF", "#8B5CF6"],  // Purple-blue (fallback for non-index-0)
                            ["#f093fb", "#f5576c"],  // Pink-red
                            ["#4facfe", "#00f2fe"],  // Blue-cyan
                            ["#43e97b", "#38f9d7"],  // Green-teal
                            ["#fa709a", "#fee140"],  // Pink-yellow
                            ["#30cfd0", "#330867"]   // Cyan-purple
                        ]
                        
                        ColumnLayout {
                            anchors.fill: parent
                            spacing: themeManager.spacingSmall

                            Rectangle {
                                    Layout.preferredWidth: themeManager.cardWidth
                                    Layout.preferredHeight: themeManager.cardWidth
                                    radius: themeManager.radiusCard
                                    color: themeManager.backgroundTertiary
                                    clip: true

                                    // 歌曲卡片：显示专辑封面
                                    Image {
                                        anchors.fill: parent
                                        source: (modelData && modelData.albumArt) ?
                                               modelData.albumArt : ""
                                        fillMode: Image.PreserveAspectCrop
                                        asynchronous: true
                                        cache: true
                                        visible: (modelData && modelData.albumArt && modelData.albumArt !== "")

                                        onStatusChanged: {
                                            if (status === Image.Error) {
                                                console.error("[Home] Album art load error for:", modelData ? modelData.title : "unknown")
                                            }
                                        }
                                    }

                                    // 歌单卡片或封面加载失败时：显示自定义渐变背景
                                    Rectangle {
                                        anchors.fill: parent
                                        gradient: Gradient {
                                            GradientStop { position: 0.0; color: (modelData && modelData.coverGradient) ? modelData.coverGradient[0] : (index % 6 === 0 ? themeManager.gradientStart : gradientColors[index % 6][0]) }
                                            GradientStop { position: 1.0; color: (modelData && modelData.coverGradient) ? modelData.coverGradient[1] : (index % 6 === 0 ? themeManager.gradientEnd : gradientColors[index % 6][1]) }
                                        }
                                        visible: !(modelData && modelData.albumArt && modelData.albumArt !== "")
                                    }

                                    // 歌单卡片显示图标，歌曲卡片显示音乐符号
                                    Text {
                                        anchors.centerIn: parent
                                        text: (modelData && modelData.coverIcon) ? modelData.coverIcon : "🎵"
                                        font.pixelSize: 56
                                        visible: !(modelData && modelData.albumArt && modelData.albumArt !== "")
                                    }

                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    height: themeManager.buttonSizePrimary
                                    color: themeManager.darkOverlay

                                    RowLayout {
                                        anchors.verticalCenter: parent.verticalCenter
                                        anchors.left: parent.left
                                        anchors.leftMargin: themeManager.spacingSmall
                                        spacing: themeManager.spacingTiny

                                        Text {
                                            text: "▶"
                                            font.pixelSize: themeManager.fontSizeTiny
                                            color: themeManager.textInverse
                                        }
                                        
                                        Text {
                                            text: (modelData && modelData.playCount) ?
                                                  formatPlayCount(modelData.playCount) :
                                                  ((index + 1) * 10 + "万")
                                            font.pixelSize: themeManager.fontSizeTiny
                                            color: themeManager.textInverse
                                        }
                                    }
                                }
                                
                                Rectangle {
                                    anchors.fill: parent
                                    color: "transparent"

                                    Rectangle {
                                        anchors.centerIn: parent
                                        width: 40
                                        height: 40
                                        radius: 20
                                        color: themeManager.darkOverlay
                                        visible: cardMouse.containsMouse

                                        Text {
                                            anchors.centerIn: parent
                                            text: "▶"
                                            font.pixelSize: themeManager.fontSizeLarge
                                            color: themeManager.textInverse
                                        }
                                    }
                                    
                                    MouseArea {
                                        id: cardMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        
                                        onClicked: {
                                            var recTitle = (modelData && modelData.title) ? modelData.title : ""
                                            var recArtist = (modelData && modelData.artist) ? modelData.artist : ""
                                            var recFilePath = (modelData && modelData.filePath) ? modelData.filePath : ""
                                            var recId = (modelData && modelData.id) ? modelData.id : ""
                                            var recSongId = (modelData && modelData.songId) ? modelData.songId : 0

                                            // 优先级0: 歌单卡片（有 isPlaylist 标志的）
                                            if (modelData && modelData.isPlaylist) {
                                                var playlistSearchKey = modelData.searchKeyword || (recTitle + " " + recArtist)
                                                if (appWindow && appWindow.openAlbum) {
                                                    appWindow.openAlbum(playlistSearchKey, recTitle)
                                                } else {
                                                }
                                                return
                                            }

                                            // 优先级1: 本地文件，直接播放
                                            if (recFilePath && recFilePath.length > 0) {
                                                var dur = modelData.durationSeconds || modelData.duration || 240
                                                qmlBridge.playSongWithInfo(recFilePath, recTitle, recArtist, dur)
                                                return
                                            }
                                            // 优先级2: 有真实网易云ID，通过API获取URL播放
                                            var numericId = parseInt(recSongId || recId)
                                            if (!isNaN(numericId) && numericId > 0 && qmlBridge) {
                                                // 如果是在线歌曲，设置在线播放队列
                                                if (qmlBridge.aiRecommendationList.length > 0) {
                                                    qmlBridge.playOnlinePlaylist(qmlBridge.aiRecommendationList, index - playlistCards.length)
                                                } else {
                                                    var om = qmlBridge.onlineMusicService
                                                    if (om) {
                                                        om.getUrlById(numericId, recTitle, recArtist,
                                                            modelData.duration || 0, modelData.albumArt || "")
                                                    }
                                                }
                                                return
                                            }

                                            // 优先级3: 没有ID也没有文件，在线搜索播放
                                            if (qmlBridge && recTitle) {
                                                var searchKey = recTitle + " " + recArtist
                                                var om = qmlBridge.onlineMusicService
                                                if (om && searchKey.trim()) {
                                                    om.searchAndGetUrl(searchKey.trim())
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            
                            Text {
                                text: (modelData && modelData.title) ? 
                                      modelData.title : 
                                      getRecommendationTitle(index)
                                font.pixelSize: themeManager.fontSizeBody
                                font.weight: Font.Medium
                                color: themeManager.textPrimary
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }

                            Text {
                                text: (modelData && modelData.artist) ?
                                      modelData.artist :
                                      "AI推荐歌单"
                                font.pixelSize: themeManager.fontSizeTiny
                                color: themeManager.textSecondary
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }
                    }
                }
            }

            // ========== 今日推荐歌单 ==========
            ColumnLayout {
                Layout.fillWidth: true
                spacing: themeManager.spacingLarge

                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        text: "\uD83C\uDF1F \u4ECA\u65E5\u63A8\u8350"
                        font.pixelSize: themeManager.fontSizeTitle
                        font.weight: Font.Bold
                        color: themeManager.textPrimary
                    }

                    Item { Layout.fillWidth: true }

                    Button {
                        text: "\uD83D\uDD04 \u6362\u4E00\u6279"
                        implicitHeight: themeManager.buttonSizeTextH
                        flat: true
                        font.pixelSize: themeManager.fontSizeSmall
                        contentItem: Text {
                            text: parent.text
                            font.pixelSize: parent.font.pixelSize
                            color: themeManager.textSecondary
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            if (qmlBridge) {
                                qmlBridge.generateDailyRecommendations()
                            }
                        }
                    }
                }

                // 横向滚动卡片
                ListView {
                    id: dailyRecList
                    Layout.fillWidth: true
                    Layout.preferredHeight: 220
                    orientation: ListView.Horizontal
                    spacing: themeManager.spacingLarge
                    clip: true
                    model: qmlBridge ? qmlBridge.dailyRecommendationList : []

                    delegate: Rectangle {
                        width: themeManager.cardWidth
                        height: 220
                        color: "transparent"

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: themeManager.spacingSmall

                            Rectangle {
                                Layout.preferredWidth: themeManager.cardWidth
                                Layout.preferredHeight: themeManager.cardWidth
                                radius: themeManager.radiusCard
                                color: themeManager.backgroundTertiary
                                clip: true

                                Image {
                                    anchors.fill: parent
                                    source: (modelData && modelData.albumArt) ?
                                           modelData.albumArt : ""
                                    fillMode: Image.PreserveAspectCrop
                                    asynchronous: true
                                    cache: true
                                }

                                // 无封面时的渐变背景
                                Rectangle {
                                    anchors.fill: parent
                                    gradient: Gradient {
                                        GradientStop { position: 0.0; color: themeManager.accent }
                                        GradientStop { position: 1.0; color: themeManager.gradientEnd }
                                    }
                                    visible: !(modelData && modelData.albumArt && modelData.albumArt !== "")
                                }

                                Text {
                                    anchors.centerIn: parent
                                    text: "\uD83C\uDFB5"
                                    font.pixelSize: 48
                                    visible: !(modelData && modelData.albumArt && modelData.albumArt !== "")
                                }

                                // 播放次数/标签
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    height: themeManager.buttonSizePrimary
                                    color: themeManager.darkOverlay

                                    RowLayout {
                                        anchors.verticalCenter: parent.verticalCenter
                                        anchors.left: parent.left
                                        anchors.leftMargin: themeManager.spacingSmall
                                        spacing: themeManager.spacingTiny

                                        Text {
                                            text: "\u2B50 \u4ECA\u65E5\u63A8\u8350"
                                            font.pixelSize: themeManager.fontSizeTiny
                                            color: themeManager.starColor
                                        }
                                    }
                                }

                                // 悬浮播放按钮
                                Rectangle {
                                    anchors.fill: parent
                                    color: "transparent"

                                    Rectangle {
                                        anchors.centerIn: parent
                                        width: 40; height: 40; radius: 20
                                        color: themeManager.darkOverlay
                                        visible: dailyCardMouse.containsMouse

                                        Text {
                                            anchors.centerIn: parent
                                            text: "\u25B6"
                                            font.pixelSize: themeManager.fontSizeLarge
                                            color: themeManager.textInverse
                                        }
                                    }

                                    MouseArea {
                                        id: dailyCardMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            if (!modelData) return
                                            var om = qmlBridge ? qmlBridge.onlineMusicService : null
                                            if (om && qmlBridge && qmlBridge.dailyRecommendationList.length > 0) {
                                                // 使用在线播放队列实现连续播放
                                                qmlBridge.playOnlinePlaylist(qmlBridge.dailyRecommendationList, index)
                                            }
                                        }
                                    }
                                }
                            }

                            Text {
                                text: (modelData && modelData.title) ? modelData.title : ""
                                font.pixelSize: themeManager.fontSizeBody
                                font.weight: Font.Medium
                                color: themeManager.textPrimary
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }

                            Text {
                                text: (modelData && modelData.artist) ? modelData.artist : ""
                                font.pixelSize: themeManager.fontSizeTiny
                                color: themeManager.textSecondary
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }
                    }

                    // 空状态
                    Text {
                        visible: dailyRecList.count === 0
                        Layout.fillWidth: true
                        Layout.preferredHeight: 220
                        text: "\u70B9\u51FB\u201C\u6362\u4E00\u6279\u201D\u83B7\u53D6\u4ECA\u65E5\u63A8\u8350\u6B4C\u66F2"
                        font.pixelSize: 14
                        color: themeManager.textMuted
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }

            // Recent Plays Section
            ColumnLayout {
                Layout.fillWidth: true
                spacing: themeManager.spacingLarge

                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        text: "最近播放"
                        font.pixelSize: themeManager.fontSizeTitle
                        font.weight: Font.Bold
                        color: themeManager.textPrimary
                    }
                    
                    Item { Layout.fillWidth: true }
                    
                    Text {
                        text: "清空"
                        font.pixelSize: themeManager.fontSizeSmall
                        color: themeManager.textMuted
                        
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (qmlBridge) {
                                    qmlBridge.clearRecentPlays()
                                }
                            }
                        }
                    }
                }
                
                ListView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 280
                    model: qmlBridge.recentPlayList.length > 0 ? qmlBridge.recentPlayList : 5
                    clip: true
                    spacing: themeManager.spacingMicro

                    delegate: Rectangle {
                        width: parent.width
                        height: themeManager.listItemHeight
                        color: recentMouse.containsMouse ? themeManager.backgroundSecondary : "transparent"
                        radius: themeManager.radiusButton
                        
                        Behavior on color { ColorAnimation { duration: 100 } }
                        
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: themeManager.paddingNormal
                            anchors.rightMargin: themeManager.paddingNormal
                            
                            Text {
                                text: String(index + 1).padStart(2, '0')
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textMuted
                                Layout.preferredWidth: 28
                            }
                            
                            Rectangle {
                                Layout.preferredWidth: themeManager.buttonSizePrimary
                                Layout.preferredHeight: themeManager.buttonSizePrimary
                                radius: themeManager.radiusButton
                                color: themeManager.backgroundTertiary
                                clip: true

                                Image {
                                    anchors.fill: parent
                                    source: qmlBridge.recentPlayList.length > 0
                                           ? (qmlBridge.recentPlayList[index].albumArt || "qrc:/qml/images/default-cover.png")
                                           : "qrc:/qml/images/default-cover.png"
                                    fillMode: Image.PreserveAspectCrop
                                    asynchronous: true
                                }
                            }
                            
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: themeManager.spacingMicro
                                
                                Text {
                                    text: qmlBridge.recentPlayList.length > 0 
                                          ? (qmlBridge.recentPlayList[index].title || "未知歌曲")
                                          : "示例歌曲 " + (index + 1)
                                    font.pixelSize: themeManager.fontSizeBody
                                    color: themeManager.textPrimary
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                                
                                Text {
                                    text: qmlBridge.recentPlayList.length > 0
                                          ? (qmlBridge.recentPlayList[index].artist || "未知艺术家")
                                          : "示例艺术家"
                                    font.pixelSize: themeManager.fontSizeTiny
                                    color: themeManager.textSecondary
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }
                            
                            Text {
                                text: {
                                    if (qmlBridge.recentPlayList.length > 0) {
                                        var dur = qmlBridge.recentPlayList[index].duration || 0
                                        if (dur > 0) {
                                            var min = Math.floor(dur / 60)
                                            var sec = Math.floor(dur % 60)
                                            return (min < 10 ? "0" : "") + min + ":" + (sec < 10 ? "0" : "") + sec
                                        }
                                    }
                                    return "3:45"
                                }
                                font.pixelSize: themeManager.fontSizeTiny
                                color: themeManager.textMuted
                                Layout.preferredWidth: 36
                                horizontalAlignment: Text.AlignRight
                            }
                            
                            Text {
                                text: "♡"
                                font.pixelSize: themeManager.fontSizeNav
                                color: themeManager.textMuted
                                Layout.preferredWidth: 24
                                horizontalAlignment: Text.AlignHCenter
                                
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: { }
                                }
                            }
                        }
                        
                        MouseArea {
                            id: recentMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor

                            onClicked: {
                                if (qmlBridge && qmlBridge.recentPlayList.length > 0) {
                                    qmlBridge.playFromRecentPlays(index)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    
    // Helper functions for recommendation display
    function getRecommendationPlaceholders() {
        // searchKeyword 必须使用网易云搜索友好的短关键词（1-3个字，避免空格长组合）
        return [
            {title: "每日推荐", artist: "根据你的喜好智能推荐", playCount: 125000, isPlaylist: true, searchKeyword: "热歌榜", coverIcon: "☀️", coverGradient: ["#FF6B6B", "#FF8E53"]},
            {title: "热门新歌", artist: "本周最火", playCount: 89000, isPlaylist: true, searchKeyword: "新歌", coverIcon: "🔥", coverGradient: ["#FF416C", "#FF4B2B"]},
            {title: "华语金曲", artist: "经典华语流行", playCount: 234000, isPlaylist: true, searchKeyword: "经典", coverIcon: "🎼", coverGradient: ["#11998e", "#38ef7d"]},
            {title: "轻音乐", artist: "工作学习必备", playCount: 67000, isPlaylist: true, searchKeyword: "轻音乐", coverIcon: "🍃", coverGradient: ["#2193b0", "#6dd5ed"]},
            {title: "运动健身", artist: "燃脂节奏", playCount: 156000, isPlaylist: true, searchKeyword: "摇滚", coverIcon: "💪", coverGradient: ["#fc4a1a", "#f7b733"]},
            {title: "深夜电台", artist: "治愈系音乐", playCount: 98000, isPlaylist: true, searchKeyword: "治愈", coverIcon: "🌙", coverGradient: ["#4A00E0", "#8E2DE2"]}
        ]
    }
    
    function getRecommendationTitle(index) {
        var titles = ["每日推荐", "热门新歌", "怀旧经典", "轻音乐", "运动健身", "深夜电台"]
        return titles[index % titles.length]
    }
    
    function formatPlayCount(count) {
        if (count >= 10000) {
            return Math.floor(count / 10000) + "万"
        } else if (count >= 1000) {
            return (count / 1000).toFixed(1) + "k"
        }
        return count.toString()
    }
    
    // Search/Filter functions for recommendations
    property var filteredRecommendationList: []
    property bool isFilteringRecommendations: false
    
    function filterRecommendations(query) {
        if (!query || query.length === 0) {
            clearRecommendationFilter()
            return
        }
        
        var allRecommendations = (qmlBridge && qmlBridge.aiRecommendationList.length > 0) ?
                                 qmlBridge.aiRecommendationList :
                                 getRecommendationPlaceholders()
        
        var filtered = []
        var lowerQuery = query.toLowerCase()
        
        for (var i = 0; i < allRecommendations.length; i++) {
            var item = allRecommendations[i]
            var title = (item.title || "").toLowerCase()
            var artist = (item.artist || "").toLowerCase()
            
            if (title.indexOf(lowerQuery) !== -1 || 
                artist.indexOf(lowerQuery) !== -1) {
                filtered.push(item)
            }
        }
        
        filteredRecommendationList = filtered
        isFilteringRecommendations = true
    }
    
    function clearRecommendationFilter() {
        filteredRecommendationList = []
        isFilteringRecommendations = false
        homeSearchBar.text = ""
    }
}
