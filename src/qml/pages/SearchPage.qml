import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12

Page {
    id: searchPage
    background: Rectangle { color: themeManager.backgroundPrimary }

    property var onlineMusic: (qmlBridge && qmlBridge.onlineMusicService) ? qmlBridge.onlineMusicService : null
    property var qmlBridge: null
    property var appWindow: null

    property string searchKeyword: ""
    property bool isSearching: false

    ListModel {
        id: searchResultList
    }

    // 当页面显示时自动聚焦搜索栏
    onVisibleChanged: {
        if (visible) {
            searchInput.forceActiveFocus()
        }
    }

    Component.onCompleted: {
        // 优先恢复外部传入的搜索关键词
        if (searchKeyword !== "") {
            searchInput.text = searchKeyword
            performSearch(searchKeyword)
            return
        }
        // 否则尝试从 QmlBridge 恢复上次搜索状态和结果
        if (qmlBridge && qmlBridge.lastSearchKeyword) {
            searchInput.text = qmlBridge.lastSearchKeyword
            searchKeyword = qmlBridge.lastSearchKeyword
            var lastResults = qmlBridge.lastSearchResults
            if (lastResults && lastResults.length > 0) {
                searchResultList.clear()
                for (var i = 0; i < lastResults.length; i++) {
                    var s = lastResults[i]
                    searchResultList.append({
                        "title": s.title || "",
                        "artist": s.artist || "",
                        "albumArt": s.albumArt || s.coverUrl || "",
                        "id": s.id || "",
                        "songId": s.songId || 0,
                        "duration": s.duration || 0,
                        "isOnline": true
                    })
                }
                emptyHint.visible = false
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // 搜索栏
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: themeManager.searchRowHeight
            color: themeManager.backgroundSecondary

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: themeManager.paddingLarge
                anchors.rightMargin: themeManager.paddingLarge
                spacing: themeManager.spacingMedium

                Button {
                    text: "<"
                    implicitWidth: themeManager.buttonSizeSmall
                    implicitHeight: themeManager.buttonSizeSmall
                    flat: true
                    font.pixelSize: themeManager.fontSizeLarge
                    onClicked: {
                        // 返回首页
                        if (appWindow) appWindow.currentPage = "home"
                    }
                    contentItem: Text {
                        text: parent.text
                        font.pixelSize: themeManager.fontSizeLarge
                        color: themeManager.textPrimary
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: themeManager.buttonSizePrimary
                    radius: themeManager.radiusPill
                    color: themeManager.backgroundTertiary

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        spacing: 8

                        Text {
                            text: "🔍"
                            font.pixelSize: themeManager.fontSizeNav
                        }

                        TextField {
                            id: searchInput
                            Layout.fillWidth: true
                            font.pixelSize: themeManager.fontSizeNav
                            color: themeManager.textPrimary
                            verticalAlignment: Text.AlignVCenter
                            placeholderText: "搜索歌曲、歌手、专辑..."
                            placeholderTextColor: themeManager.textMuted
                            background: Rectangle { color: "transparent" }

                            onAccepted: {
                                performSearch(text.trim())
                            }

                            onTextChanged: {
                                searchKeyword = text.trim()
                            }
                        }

                        // 清除按钮
                        Text {
                            visible: searchInput.text.length > 0
                            text: "✕"
                            font.pixelSize: themeManager.fontSizeNav
                            color: themeManager.textMuted

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    searchInput.text = ""
                                    searchResultList.clear()
                                    searchKeyword = ""
                                    emptyHint.visible = true
                                    if (qmlBridge) {
                                        qmlBridge.setLastSearchKeyword("")
                                    }
                                }
                            }
                        }
                    }
                }

                Button {
                    text: "搜索"
                    implicitHeight: themeManager.buttonSizePrimary
                    font.pixelSize: themeManager.fontSizeBody
                    onClicked: performSearch(searchInput.text.trim())

                    background: Rectangle {
                        radius: themeManager.radiusPill
                        color: themeManager.gradientStart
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

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: themeManager.dividerColor
        }

        // 搜索结果区域
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "transparent"

            // 空状态提示
            ColumnLayout {
                id: emptyHint
                anchors.centerIn: parent
                spacing: themeManager.spacingLarge
                visible: searchResultList.count === 0 && !isSearching

                Text {
                    text: searchKeyword.length > 0 ? "未找到相关歌曲" : "输入关键词搜索歌曲"
                    font.pixelSize: themeManager.fontSizeSection
                    color: themeManager.textMuted
                    horizontalAlignment: Text.AlignHCenter
                    Layout.alignment: Qt.AlignHCenter
                }

                Text {
                    text: searchKeyword.length > 0 ?
                          "尝试换个关键词搜索" :
                          "可以搜索歌曲名、歌手或专辑"
                    font.pixelSize: themeManager.fontSizeBody
                    color: themeManager.textMuted
                    opacity: 0.7
                    horizontalAlignment: Text.AlignHCenter
                    Layout.alignment: Qt.AlignHCenter
                }
            }

            // 加载中提示
            ColumnLayout {
                anchors.centerIn: parent
                spacing: themeManager.spacingLarge
                visible: isSearching

                BusyIndicator {
                    running: isSearching
                    Layout.alignment: Qt.AlignHCenter
                }

                Text {
                    text: "正在搜索 \"" + searchKeyword + "\" ..."
                    font.pixelSize: themeManager.fontSizeNav
                    color: themeManager.textMuted
                    horizontalAlignment: Text.AlignHCenter
                    Layout.alignment: Qt.AlignHCenter
                }
            }

            // 搜索结果列表
            ListView {
                id: searchListView
                anchors.fill: parent
                model: searchResultList
                clip: true
                spacing: 4
                boundsBehavior: Flickable.StopAtBounds
                visible: searchResultList.count > 0

                header: Rectangle {
                    width: searchListView.width
                    height: themeManager.navItemHeight
                    color: "transparent"

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: themeManager.paddingLarge
                        anchors.rightMargin: themeManager.paddingLarge

                        Text {
                            text: "搜索结果"
                            font.pixelSize: themeManager.fontSizeNav
                            font.weight: Font.Medium
                            color: themeManager.textSecondary
                        }

                        Item { Layout.fillWidth: true }

                        Text {
                            text: searchResultList.count + " 首歌曲"
                            font.pixelSize: themeManager.fontSizeSmall
                            color: themeManager.textMuted
                        }
                    }
                }

                delegate: Rectangle {
                    width: searchListView.width
                    height: themeManager.songRowHeightLarge
                    color: songMouse.containsMouse ?
                           themeManager.backgroundTertiary :
                           "transparent"

                    // 判断是否是当前播放歌曲
                    property bool isCurrentlyPlaying: {
                        if (!qmlBridge || !qmlBridge.isPlaying) return false
                        return (model.title || "") === (qmlBridge.currentSongTitle || "") &&
                               (model.title || "") !== ""
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: themeManager.paddingLarge
                        anchors.rightMargin: themeManager.paddingLarge
                        spacing: themeManager.spacingMedium

                        // 序号
                        Text {
                            text: String(index + 1).padStart(2, '0')
                            font.pixelSize: themeManager.fontSizeSmall
                            color: isCurrentlyPlaying ? themeManager.accent : themeManager.textMuted
                            Layout.preferredWidth: 28
                            horizontalAlignment: Text.AlignRight
                        }

                        // 封面
                        Rectangle {
                            Layout.preferredWidth: 44
                            Layout.preferredHeight: 44
                            radius: themeManager.radiusCover
                            color: themeManager.borderColor
                            clip: true

                            Image {
                                anchors.fill: parent
                                source: model.albumArt || ""
                                fillMode: Image.PreserveAspectCrop
                                asynchronous: true
                            }

                            Text {
                                anchors.centerIn: parent
                                text: "🎵"
                                font.pixelSize: themeManager.fontSizeLarge
                                visible: !model.albumArt
                            }

                            // 正在播放覆盖
                            Rectangle {
                                anchors.fill: parent
                                radius: themeManager.radiusCover
                                color: themeManager.darkOverlay
                                visible: isCurrentlyPlaying

                                Row {
                                    anchors.centerIn: parent
                                    spacing: 2

                                    Repeater {
                                        model: 3
                                        Rectangle {
                                            width: 2
                                            height: 6 + Math.random() * 8
                                            radius: 1
                                            color: themeManager.accent

                                            SequentialAnimation on height {
                                                loops: Animation.Infinite
                                                NumberAnimation { to: 6 + Math.random() * 10; duration: 300 }
                                                NumberAnimation { to: 3 + Math.random() * 5; duration: 300 }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // 歌曲信息
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            Text {
                                text: model.title || "未知歌曲"
                                font.pixelSize: themeManager.fontSizeNav
                                font.weight: Font.Medium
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
                        }

                        // 时长
                        Text {
                            text: formatSearchTime(model.duration || 0)
                            font.pixelSize: themeManager.fontSizeSmall
                            color: themeManager.textMuted
                            Layout.preferredWidth: 36
                            horizontalAlignment: Text.AlignRight
                        }

                        // 播放按钮
                        Rectangle {
                            Layout.preferredWidth: themeManager.buttonSizeSmall
                            Layout.preferredHeight: themeManager.buttonSizeSmall
                            radius: themeManager.radiusPill
                            color: isCurrentlyPlaying ? themeManager.accent : themeManager.gradientStart

                            Text {
                                anchors.centerIn: parent
                                text: isCurrentlyPlaying ?
                                      (qmlBridge && qmlBridge.isPlaying ? "⏸" : "▶") : "▶"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textInverse
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: playSearchResult(index)
                            }
                        }
                    }

                    MouseArea {
                        id: searchMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onDoubleClicked: playSearchResult(index)
                    }
                }

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                    width: 6
                }
            }
        }
    }

    // 搜索信号处理
    Connections {
        target: qmlBridge
        ignoreUnknownSignals: true

        onOnlineSearchCompleted: {
            isSearching = false
            searchResultList.clear()

            if (songs && songs.length > 0) {
                for (var i = 0; i < songs.length; i++) {
                    var s = songs[i]
                    searchResultList.append({
                        "title": s.title || "",
                        "artist": s.artist || "",
                        "albumArt": s.albumArt || s.coverUrl || "",
                        "id": s.id || "",
                        "songId": s.songId || 0,
                        "duration": s.duration || 0,
                        "isOnline": true
                    })
                }
                emptyHint.visible = false
            } else {
                emptyHint.visible = true
            }
        }

        onOnlineSearchFailed: {
            isSearching = false
            emptyHint.visible = true
        }
    }

    function performSearch(keyword) {
        if (!keyword || keyword.length === 0) return
        searchKeyword = keyword
        isSearching = true
        searchResultList.clear()
        emptyHint.visible = false

        // 保存搜索关键词到 QmlBridge，切换页面后可恢复
        if (qmlBridge) {
            qmlBridge.setLastSearchKeyword(keyword)
        }

        if (qmlBridge) {
            // 使用 QmlBridge 的 searchOnlineMusic，正确标记 m_isUserSearch
            qmlBridge.searchOnlineMusic(keyword)
        } else if (onlineMusic) {
            // 兜底：直接调用在线音乐服务
            onlineMusic.searchWithDetails(keyword, 30)
        } else {
            isSearching = false
            emptyHint.visible = true
        }
    }

    function playSearchResult(index) {
        if (index < 0 || index >= searchResultList.count) return

        var item = searchResultList.get(index)
        var sid = parseInt(item.songId) || parseInt(item.id) || 0

        if (isCurrentlyPlaying && qmlBridge) {
            qmlBridge.togglePlayPause()
            return
        }

        if (onlineMusic && sid > 0) {
            onlineMusic.getUrlById(sid, item.title, item.artist, parseInt(item.duration) || 0, item.albumArt)
        } else if (qmlBridge) {
            // 尝试搜索并获取URL
            var searchKey = item.title + " " + item.artist
            onlineMusic.searchAndGetUrl(searchKey.trim())
        }
    }

    // 判断当前是否是播放中的歌曲
    property bool isCurrentlyPlaying: false

    function formatSearchTime(seconds) {
        if (!seconds || seconds <= 0) return ""
        var m = Math.floor(seconds / 60)
        var s = Math.floor(seconds % 60)
        return m + ":" + (s < 10 ? "0" : "") + s
    }
}