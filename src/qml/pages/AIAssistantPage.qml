import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12

Page {
    id: aiAssistantPage
    title: qsTr("AI \u667A\u80FD\u97F3\u4E50\u52A9\u624B")
    property var appWindow

    property var aiAssistant: (qmlBridge && qmlBridge.aiAssistant) ? qmlBridge.aiAssistant : null
    property var deepSeek: (qmlBridge && qmlBridge.deepSeekService) ? qmlBridge.deepSeekService : null
    property var onlineMusic: (qmlBridge && qmlBridge.onlineMusicService) ? qmlBridge.onlineMusicService : null
    property var behaviorTracker: (qmlBridge && qmlBridge.behaviorTracker) ? qmlBridge.behaviorTracker : null
    property var behaviorAnalyzer: (qmlBridge && qmlBridge.behaviorAnalyzer) ? qmlBridge.behaviorAnalyzer : null
    property int currentTab: 0
    property string lastSearchKeyword: ""
    property string lastDetectedEmotion: ""

    Flickable {
        id: flickable
        anchors.fill: parent
        contentHeight: contentColumn.height + 60
        clip: true

        ColumnLayout {
            id: contentColumn
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            spacing: 0
            anchors.margins: 0

            // Header
            Rectangle {
                Layout.preferredWidth: parent.width
                Layout.preferredHeight: 100
                gradient: Gradient {
                    GradientStop { position: 0.0; color: themeManager.gradientStart }
                    GradientStop { position: 1.0; color: themeManager.gradientEnd }
                }

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 6

                    Text {
                        text: "\uD83E\uDD16 AI \u667A\u80FD\u97F3\u4E50\u52A9\u624B"
                        font.pixelSize: themeManager.fontSizeHero
                        font.bold: true
                        color: themeManager.textInverse
                        Layout.alignment: Qt.AlignHCenter
                    }

                    Text {
                        text: deepSeek && deepSeek.isAvailable ?
                              "\u2714 DeepSeek AI \u5DF2\u8FDE\u63A5 \xB7 \u5728\u7EBF\u64AD\u653E \xB7 \u667A\u80FD\u63A8\u8350" +
                              (lastDetectedEmotion ? " \xB7 \u60C5\u7EEA: " + lastDetectedEmotion : "") :
                              "\u26A0 \u672A\u914D\u7F6EAPI Key \xB7 \u8BF7\u5728\u8BBE\u7F6E\u4E2D\u914D\u7F6E"
                        font.pixelSize: 13
                        color: themeManager.accentLight
                        Layout.alignment: Qt.AlignHCenter
                    }
                }
            }

            // Tab Bar (2 tabs: Chat + Discover, Profile removed)
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 46
                color: themeManager.backgroundSecondary

                RowLayout {
                    anchors.fill: parent
                    spacing: 0

                    Repeater {
                        model: ["\uD83D\uDCAC \u5BF9\u8BDD", "\uD83C\uDFB5 \u53D1\u73B0"]

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            color: currentTab === index ?
                                   (themeManager.isDarkMode ? themeManager.backgroundTertiary : themeManager.backgroundPrimary) :
                                   "transparent"

                            Text {
                                anchors.centerIn: parent
                                text: modelData
                                font.pixelSize: themeManager.fontSizeNav
                                font.bold: currentTab === index
                                color: currentTab === index ? themeManager.gradientStart : themeManager.textSecondary
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    if (currentTab !== index) {
                                        currentTab = index
                                        // 切换到发现Tab时自动生成推荐
                                        if (index === 1 && qmlBridge) {
                                            loadKeywordsFromAnalyzer()
                                            if (qmlBridge.aiRecommendationList.length === 0) {
                                                qmlBridge.generateAIRecommendations()
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // ==========================================
            // Tab 0: Chat
            // ==========================================
            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: currentTab === 0 ? chatTabColumn.implicitHeight + 30 : 0
                visible: currentTab === 0
                clip: true

                ColumnLayout {
                    id: chatTabColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.margins: themeManager.paddingLarge
                    spacing: themeManager.spacingMedium

                    Text {
                        text: deepSeek && deepSeek.isAvailable ?
                              "\u4E0E\u300C\u5C0F\u97F5\u300D\u5BF9\u8BDD\uFF0C\u83B7\u53D6\u4E2A\u6027\u5316\u97F3\u4E50\u63A8\u8350\u548C\u60C5\u7EEA\u5206\u6790" :
                              "\u8BF7\u914D\u7F6EDeepSeek API Key\u540E\u5F00\u59CB\u4F7F\u7528AI\u5BF9\u8BDD\u529F\u80FD"
                        font.pixelSize: themeManager.fontSizeBody
                        color: themeManager.textSecondary
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                        Layout.topMargin: 10
                    }

                    // Chat messages area
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 300
                        radius: themeManager.radiusLarge
                        color: themeManager.surfaceColor
                        border.width: 1
                        border.color: themeManager.borderColor

                        ListView {
                            id: chatListView
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: themeManager.spacingSmall
                            clip: true
                            model: chatMessages

                            ScrollBar.vertical: ScrollBar {
                                policy: ScrollBar.AsNeeded
                                width: 6
                            }

                            delegate: Item {
                                width: chatListView.width
                                height: msgColumn.implicitHeight + 24

                                ColumnLayout {
                                    id: msgColumn
                                    anchors.left: model.isUser ? parent.left : undefined
                                    anchors.right: model.isUser ? undefined : parent.right
                                    anchors.leftMargin: model.isUser ? 0 : 50
                                    anchors.rightMargin: model.isUser ? 50 : 0
                                    spacing: themeManager.spacingSix

                                    // Message bubble
                                    Rectangle {
                                        Layout.preferredWidth: Math.min(msgText.implicitWidth + 22, chatListView.width * 0.72)
                                        Layout.preferredHeight: msgText.implicitHeight + 18
                                        Layout.alignment: model.isUser ? Qt.AlignLeft : Qt.AlignRight
                                        radius: 10
                                        color: model.isUser ? themeManager.gradientStart : (themeManager.isDarkMode ? themeManager.backgroundTertiary : themeManager.backgroundTertiary)

                                        Text {
                                            id: msgText
                                            anchors.centerIn: parent
                                            anchors.margins: 11
                                            width: parent.width - 22
                                            text: model.text
                                            font.pixelSize: themeManager.fontSizeNav
                                            color: model.isUser ? themeManager.textInverse : themeManager.textPrimary
                                            wrapMode: Text.Wrap
                                        }
                                    }

                                    // Sender label
                                    Text {
                                        Layout.alignment: model.isUser ? Qt.AlignLeft : Qt.AlignRight
                                        text: model.isUser ? "\uD83D\uDC64 \u4F60" : "\uD83E\uDD16 \u5C0F\u97F5"
                                        font.pixelSize: 10
                                        color: themeManager.textMuted
                                    }

                                    // Play button for AI recommendations (non-user, non-error messages)
                                    Rectangle {
                                        Layout.alignment: Qt.AlignRight
                                        Layout.preferredWidth: playBtnText.implicitWidth + 24
                                        Layout.preferredHeight: themeManager.buttonSizeTextH
                                        radius: themeManager.radiusCover
                                        color: playBtnMa.containsMouse ? themeManager.gradientStart : themeManager.gradientStart
                                        visible: !model.isUser && model.text.indexOf(" - ") !== -1 &&
                                                 model.text.indexOf("\u274C") === -1 &&
                                                 model.text.length > 20
                                        Behavior on color { ColorAnimation { duration: 150 } }

                                        Text {
                                            id: playBtnText
                                            anchors.centerIn: parent
                                            text: "\uD83C\uDFB5 \u641C\u7D22\u5E76\u64AD\u653E"
                                            font.pixelSize: 11
                                            color: themeManager.textInverse
                                        }

                                        MouseArea {
                                            id: playBtnMa
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: {
                                                // Extract song names from AI response
                                                var songNames = extractSongNames(model.text)
                                                if (songNames.length > 0 && onlineMusic) {
                                                    // Search for first extracted song
                                                    var searchKey = songNames[0]
                                                    if (songNames.length > 1) {
                                                        searchKey = songNames[0] + " " + songNames[1]
                                                    }
                                                    addChatMessage("assistant", "\uD83D\uDD0D \u6B63\u5728\u641C\u7D22: " + searchKey)
                                                    qmlBridge.searchOnlineMusic(searchKey)
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            onCountChanged: {
                                if (chatMessages.count > 0) positionViewAtEnd()
                            }
                        }
                    }

                    // Typing indicator
                    Row {
                        Layout.leftMargin: 10
                        spacing: themeManager.spacingTiny
                        visible: deepSeek && deepSeek.isProcessing

                        Repeater {
                            model: 3

                            Rectangle {
                                width: 8
                                height: 8
                                radius: themeManager.radiusButton
                                color: themeManager.gradientStart
                                opacity: 0.3

                                SequentialAnimation on opacity {
                                    loops: Animation.Infinite
                                    PauseAnimation { duration: index * 200 }
                                    NumberAnimation { to: 1.0; duration: 300 }
                                    NumberAnimation { to: 0.3; duration: 300 }
                                }

                                y: {
                                    // Bounce animation
                                    var phase = (new Date().getTime() / 300 + index) % 2
                                    return phase < 1 ? -3 : 0
                                }
                            }
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: "\u5C0F\u97F5\u6B63\u5728\u601D\u8003..."
                            font.pixelSize: themeManager.fontSizeSmall
                            color: themeManager.textMuted
                        }
                    }

                    // Quick action buttons
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingSmall

                        Repeater {
                            model: [
                                {text: "\uD83C\uDFB5 \u63A8\u8350\u6B4C\u66F2", prompt: "\u6839\u636E\u6211\u7684\u542C\u6B4C\u559C\u597D\uFF0C\u63A8\u83503-5\u9996\u6B4C\u66F2\uFF0C\u7ED9\u51FA\u63A8\u8350\u7406\u7531"},
                                {text: "\uD83C\uDFB8 \u6309\u5FC3\u60C5\u627E\u6B4C", prompt: "\u6211\u73B0\u5728\u60F3\u542C\u70B9\u653E\u677E\u7684\u97F3\u4E50\uFF0C\u63A8\u8350\u51E0\u9996\u9002\u5408\u5F53\u524D\u5FC3\u60C5\u7684\u6B4C"},
                                {text: "\uD83D\uDD0D \u641C\u7D22\u97F3\u4E50", prompt: "\u641C\u7D22"},
                                {text: "\uD83D\uDCAB \u6362\u53E3\u5473", prompt: "\u7ED9\u6211\u63A8\u8350\u4E00\u4E9B\u6211\u5E73\u65F6\u4E0D\u600E\u4E48\u542C\u7684\u97F3\u4E50\u98CE\u683C\uFF0C\u5E2E\u6211\u5F00\u62D3\u97F3\u4E50\u89C6\u91CE"}
                            ]

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 34
                                radius: themeManager.radiusPill
                                color: quickMa.containsMouse ? themeManager.gradientStart : (themeManager.isDarkMode ? themeManager.backgroundTertiary : themeManager.backgroundSecondary)
                                border.width: 1
                                border.color: quickMa.containsMouse ? themeManager.gradientStart : themeManager.borderColor
                                Behavior on color { ColorAnimation { duration: 150 } }
                                Behavior on border.color { ColorAnimation { duration: 150 } }

                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.text
                                    font.pixelSize: themeManager.fontSizeSmall
                                    color: quickMa.containsMouse ? themeManager.textInverse : themeManager.textSecondary
                                }

                                MouseArea {
                                    id: quickMa
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        var p = modelData.prompt
                                        if (p === "\u641C\u7D22") {
                                            // Focus on search - switch to a mode where user types
                                            chatInput.forceActiveFocus()
                                            chatInput.placeholderText = "\u8F93\u5165\u6B4C\u540D\u6216\u6B4C\u624B\u540D\u8FDB\u884C\u641C\u7D22..."
                                        } else {
                                            chatInput.text = p
                                            sendChatMessage()
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // Input area
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingSmall

                        TextField {
                            id: chatInput
                            Layout.fillWidth: true
                            Layout.preferredHeight: themeManager.buttonSizePrimary
                            placeholderText: "\u8F93\u5165\u6D88\u606F\uFF0C\u4E0E\u5C0F\u97F5\u5BF9\u8BDD... (\u5982\uFF1A\u63A8\u8350\u6447\u6EDA\u6B4C\u66F2\u3001\u627E\u5468\u6770\u4F26\u7684\u6B4C)"
                            font.pixelSize: themeManager.fontSizeNav
                            enabled: deepSeek && deepSeek.isAvailable && !deepSeek.isProcessing

                            background: Rectangle {
                                radius: 8
                                color: themeManager.isDarkMode ? themeManager.backgroundTertiary : themeManager.backgroundPrimary
                                border.width: chatInput.activeFocus ? 2 : 1
                                border.color: chatInput.activeFocus ? themeManager.gradientStart : themeManager.borderColor
                            }
                            onAccepted: sendChatMessage()
                        }

                        Button {
                            text: "\uD83D\uDD0D"
                            implicitWidth: 44
                            implicitHeight: themeManager.buttonSizePrimary
                            enabled: chatInput.text.trim().length > 0 && onlineMusic && appWindow && appWindow.openAlbum
                            onClicked: {
                                var kw = chatInput.text.trim()
                                if (kw.length > 0) {
                                    addChatMessage("user", "\u641C\u7D22: " + kw)
                                    appWindow.openAlbum(kw, kw)
                                    chatInput.text = ""
                                }
                            }
                            background: Rectangle {
                                radius: themeManager.radiusCard
                                color: parent.enabled ? themeManager.accent : themeManager.textMuted
                            }
                            contentItem: Text {
                                text: parent.text
                                font.pixelSize: themeManager.fontSizeBody
                                color: parent.enabled ? themeManager.textInverse : themeManager.dividerColor
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                        }

                        Button {
                            text: "\uD83D\uDE80"
                            implicitWidth: themeManager.coverSizeLarge
                            implicitHeight: themeManager.buttonSizePrimary
                            enabled: deepSeek && deepSeek.isAvailable && !deepSeek.isProcessing && chatInput.text.trim().length > 0
                            onClicked: sendChatMessage()
                            background: Rectangle {
                                radius: 8
                                gradient: Gradient {
                                    GradientStop { position: 0.0; color: themeManager.gradientStart }
                                    GradientStop { position: 1.0; color: themeManager.gradientEnd }
                                }
                                opacity: parent.enabled ? 1.0 : 0.5
                            }
                        }
                    }
                }
            }

            // ==========================================
            // Tab 1: Discover (Redesigned - Shows songs, not playlists)
            // ==========================================
            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: currentTab === 1 ? discoverColumn.implicitHeight + 30 : 0
                visible: currentTab === 1
                clip: true

                ColumnLayout {
                    id: discoverColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.margins: themeManager.paddingLarge
                    spacing: 14

                    // Recommendation reason card
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: reasonCardContent.implicitHeight + 30
                        radius: themeManager.radiusLarge
                        gradient: Gradient {
                            GradientStop { position: 0.0; color: themeManager.gradientStart }
                            GradientStop { position: 1.0; color: themeManager.gradientEnd }
                        }

                        ColumnLayout {
                            id: reasonCardContent
                            anchors.centerIn: parent
                            spacing: themeManager.spacingSix
                            width: parent.width - 30

                            Text {
                                text: "\uD83C\uDFB6 \u4E2A\u6027\u5316\u63A8\u8350"
                                font.pixelSize: themeManager.fontSizeSection
                                font.bold: true
                                color: themeManager.textInverse
                                Layout.alignment: Qt.AlignHCenter
                            }

                            Text {
                                text: {
                                    if (behaviorAnalyzer && behaviorAnalyzer.hasData) {
                                        var p = behaviorAnalyzer.userProfile
                                        var info = "\u57FA\u4E8E\u4F60\u7684\u542C\u6B4C\u4E60\u60EF"
                                        if (p.topArtists && p.topArtists.length > 0)
                                            info += "\uFF1A\u504F\u7231 " + p.topArtists.slice(0,3).join("\u3001")
                                        if (p.activeSlot)
                                            info += "\uFF0C\u6D3B\u8DC3\u65F6\u6BB5 " + p.activeSlot
                                        if (p.preferredGenres)
                                            info += "\uFF0C\u98CE\u683C " + p.preferredGenres.join("\u3001")
                                        return info
                                    }
                                    return "\u591A\u542C\u51E0\u9996\u6B4C\uFF0CAI \u4F1A\u66F4\u4E86\u89E3\u4F60 \uD83C\uDFB6\n\u70B9\u51FB\u4E0B\u65B9\u6309\u94AE\u83B7\u53D6\u4E2A\u6027\u5316\u63A8\u8350"
                                }
                                font.pixelSize: themeManager.fontSizeBody
                                color: themeManager.accentLight
                                horizontalAlignment: Text.AlignHCenter
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                            }
                        }
                    }

                    // Refresh button row
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Button {
                            text: qmlBridge && qmlBridge.isGeneratingRecommendations ?
                                  "\u23F3 AI\u63A8\u8350\u751F\u6210\u4E2D..." : "\uD83D\uDD04 \u5237\u65B0\u63A8\u8350"
                            Layout.alignment: Qt.AlignLeft
                            enabled: qmlBridge && !qmlBridge.isGeneratingRecommendations
                            onClicked: {
                                if (qmlBridge) {
                                    qmlBridge.refreshAllRecommendations()
                                }
                            }
                            contentItem: Text {
                                text: parent.text
                                font.pixelSize: themeManager.fontSizeBody
                                color: parent.enabled ? themeManager.textInverse : themeManager.textMuted
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: themeManager.radiusCard
                                gradient: Gradient {
                                    GradientStop { position: 0.0; color: themeManager.gradientStart }
                                    GradientStop { position: 1.0; color: themeManager.gradientEnd }
                                }
                                opacity: parent.enabled ? 1.0 : 0.6
                            }
                        }

                        // Emotion-based recommend button
                        Button {
                            text: "\uD83C\uDFB8 \u6309\u5FC3\u60C5\u63A8\u8350"
                            Layout.alignment: Qt.AlignLeft
                            enabled: qmlBridge && !qmlBridge.isGeneratingRecommendations
                            onClicked: {
                                if (qmlBridge) {
                                    // 使用最近检测到的情绪，默认calm
                                    qmlBridge.generateEmotionRecommendations(lastDetectedEmotion || "calm")
                                }
                            }
                            contentItem: Text {
                                text: parent.text
                                font.pixelSize: themeManager.fontSizeBody
                                color: parent.enabled ? themeManager.textInverse : themeManager.textMuted
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: themeManager.radiusCard
                                color: parent.enabled ? themeManager.accent : themeManager.textMuted
                                opacity: parent.enabled ? 1.0 : 0.6
                            }
                        }

                        Item { Layout.fillWidth: true }
                    }

                    // Song list section title
                    RowLayout {
                        Layout.fillWidth: true

                        Text {
                            text: "\uD83C\uDFB5 AI \u63A8\u8350\u6B4C\u66F2"
                            font.pixelSize: themeManager.fontSizeLarge
                            font.bold: true
                            color: themeManager.textPrimary
                        }

                        Text {
                            text: qmlBridge && qmlBridge.isGeneratingRecommendations ? "\u23F3 \u751F\u6210\u4E2D..." :
                                  qmlBridge && qmlBridge.aiRecommendationList.length > 0 ?
                                  "(" + qmlBridge.aiRecommendationList.length + "\u9996)" : ""
                            font.pixelSize: themeManager.fontSizeBody
                            color: qmlBridge && qmlBridge.isGeneratingRecommendations ? themeManager.accent : themeManager.textMuted
                        }

                        Item { Layout.fillWidth: true }
                    }

                    // Empty state / loading indicator
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 120
                        visible: qmlBridge && qmlBridge.aiRecommendationList.length === 0
                        radius: themeManager.radiusCard
                        color: themeManager.backgroundSecondary

                        ColumnLayout {
                            anchors.centerIn: parent
                            spacing: 8

                            Text {
                                text: qmlBridge && qmlBridge.isGeneratingRecommendations ?
                                      "\u23F3 AI\u6B63\u5728\u5206\u6790\u4F60\u7684\u97F3\u4E50\u504F\u597D..." :
                                      "\uD83C\uDFB6 \u70B9\u51FB\u4E0A\u65B9\u5237\u65B0\u6309\u94AE\u83B7\u53D6\u63A8\u8350"
                                font.pixelSize: themeManager.fontSizeBody
                                color: themeManager.textMuted
                                horizontalAlignment: Text.AlignHCenter
                                Layout.alignment: Qt.AlignHCenter
                            }

                            // Simple loading spinner
                            Text {
                                visible: qmlBridge && qmlBridge.isGeneratingRecommendations
                                text: "\u2022 \u2022 \u2022"
                                font.pixelSize: 24
                                color: themeManager.accent
                                horizontalAlignment: Text.AlignHCenter
                                Layout.alignment: Qt.AlignHCenter

                                SequentialAnimation on opacity {
                                    loops: Animation.Infinite
                                    NumberAnimation { to: 0.3; duration: 500 }
                                    NumberAnimation { to: 1.0; duration: 500 }
                                }
                            }
                        }
                    }

                    // Song list (not playlist cards!)
                    ListView {
                        id: aiSongList
                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.min(aiSongList.count * themeManager.songRowHeightLarge, 420)
                        clip: true
                        spacing: 2
                        model: qmlBridge && qmlBridge.aiRecommendationList.length > 0 ?
                               qmlBridge.aiRecommendationList : []

                        delegate: Rectangle {
                            width: aiSongList.width
                            height: 60
                            radius: themeManager.radiusCard
                            color: songMouseArea.containsMouse ?
                                   (themeManager.isDarkMode ? themeManager.backgroundTertiary : themeManager.hoverBackgroundColor) : "transparent"

                            Behavior on color { ColorAnimation { duration: 150 } }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: themeManager.spacingMedium

                                // Cover image
                                Rectangle {
                                    Layout.preferredWidth: themeManager.coverSizeMedium
                                    Layout.preferredHeight: themeManager.coverSizeMedium
                                    radius: themeManager.radiusCover
                                    color: themeManager.backgroundTertiary
                                    clip: true

                                    Image {
                                        anchors.fill: parent
                                        source: modelData.albumArt || ""
                                        fillMode: Image.PreserveAspectCrop
                                        asynchronous: true
                                        cache: true

                                        Rectangle {
                                            anchors.fill: parent
                                            gradient: Gradient {
                                                GradientStop { position: 0.0; color: themeManager.gradientStart }
                                                GradientStop { position: 1.0; color: themeManager.gradientEnd }
                                            }
                                            visible: parent.status === Image.Error || parent.status === Image.Null
                                        }
                                        Text {
                                            anchors.centerIn: parent
                                            text: "\uD83C\uDFB5"
                                            font.pixelSize: themeManager.fontSizeTitle
                                            visible: parent.parent.visible && (parent.status === Image.Error || parent.status === Image.Null)
                                        }
                                    }
                                }

                                // Song info
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 3

                                    Text {
                                        text: modelData.title || "\u672A\u77E5"
                                        font.pixelSize: themeManager.fontSizeNav
                                        font.bold: true
                                        color: themeManager.textPrimary
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }

                                    Text {
                                        text: modelData.artist || "\u672A\u77E5\u827A\u672F\u5BB6"
                                        font.pixelSize: themeManager.fontSizeSmall
                                        color: themeManager.textSecondary
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }

                                // Duration
                                Text {
                                    text: {
                                        var dur = modelData.duration || 0
                                        if (dur > 0) {
                                            var min = Math.floor(dur / 60)
                                            var sec = Math.floor(dur % 60)
                                            return (min < 10 ? "0" : "") + min + ":" + (sec < 10 ? "0" : "") + sec
                                        }
                                        return ""
                                    }
                                    font.pixelSize: themeManager.fontSizeSmall
                                    color: themeManager.textMuted
                                    Layout.preferredWidth: 44
                                    horizontalAlignment: Text.AlignRight
                                }

                                // Play button
                                Rectangle {
                                    Layout.preferredWidth: themeManager.buttonSizeSmall
                                    Layout.preferredHeight: themeManager.buttonSizeSmall
                                    radius: themeManager.radiusPill
                                    color: songMouseArea.containsMouse ? themeManager.gradientStart : themeManager.borderColor
                                    visible: songMouseArea.containsMouse

                                    Behavior on color { ColorAnimation { duration: 150 } }

                                    Text {
                                        anchors.centerIn: parent
                                        text: "\u25B6"
                                        font.pixelSize: themeManager.fontSizeSmall
                                        color: songMouseArea.containsMouse ? themeManager.textInverse : themeManager.textPrimary
                                    }
                                }
                            }

                            MouseArea {
                                id: songMouseArea
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    if (!modelData) return
                                    var recTitle = modelData.title || ""
                                    var recArtist = modelData.artist || ""
                                    var recSongId = modelData.songId || modelData.id || 0
                                    var numericId = parseInt(recSongId)
                                    var om = qmlBridge ? qmlBridge.onlineMusicService : null

                                    if (om && recTitle && numericId > 0) {
                                        // Set online playlist context for continuous playback
                                        if (qmlBridge.aiRecommendationList.length > 0) {
                                            qmlBridge.playOnlinePlaylist(qmlBridge.aiRecommendationList, index)
                                        }
                                    } else if (om && recTitle) {
                                        om.searchAndGetUrl(recTitle + " " + recArtist)
                                    }
                                }
                            }
                        }

                        ScrollBar.vertical: ScrollBar {
                            policy: ScrollBar.AsNeeded
                            width: 6
                        }
                    }

                    // Empty state
                    Text {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredHeight: 80
                        visible: aiSongList.count === 0
                        text: "\uD83C\uDFB5 \u70B9\u51FB\u4E0A\u65B9\u201C\u5237\u65B0\u63A8\u8350\u201D\u6309\u94AE\nAI\u5C06\u5206\u6790\u4F60\u7684\u542C\u6B4C\u884C\u4E3A\uFF0C\u63A8\u8350\u4E2A\u6027\u5316\u6B4C\u66F2"
                        font.pixelSize: themeManager.fontSizeBody
                        color: themeManager.textMuted
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                    }
                }
            }
        }
    }

    ListModel { id: chatMessages }
    ListModel { id: albumCategoryList }

    function loadKeywordsFromAnalyzer() {
        albumCategoryList.clear()
        if (!behaviorAnalyzer) return
        var keywords = behaviorAnalyzer.recommendationKeywords
        if (keywords && keywords.length > 0) {
            for (var i = 0; i < keywords.length; i++) {
                var kw = keywords[i]
                var keywordStr = kw.keyword || kw.displayName || ""
                var displayStr = kw.displayName || kw.keyword || ""
                albumCategoryList.append({
                    "keyword": keywordStr,
                    "displayName": displayStr,
                    "emoji": getEmojiForKeyword(keywordStr)
                })
            }
        }
    }

    function getEmojiForKeyword(kw) {
        var lower = (kw || "").toLowerCase()
        if (lower.indexOf("\u5B89\u9759") >= 0 || lower.indexOf("\u653E\u677E") >= 0 || lower.indexOf("\u8212\u7F13") >= 0) return "\uD83C\uDF19"
        if (lower.indexOf("\u6447\u6EDA") >= 0 || lower.indexOf("\u529B\u91CF") >= 0 || lower.indexOf("\u71C3") >= 0) return "\uD83C\uDFB8"
        if (lower.indexOf("\u6D41\u884C") >= 0 || lower.indexOf("\u70ED\u95E8") >= 0) return "\uD83C\uDFB5"
        if (lower.indexOf("\u7535\u5B50") >= 0 || lower.indexOf("\u821E\u66F2") >= 0 || lower.indexOf("DJ") >= 0) return "\u26A1"
        if (lower.indexOf("\u6C11\u8C23") >= 0 || lower.indexOf("\u5409\u4ED6") >= 0 || lower.indexOf("\u6E29\u6696") >= 0) return "\uD83C\uDF3F"
        if (lower.indexOf("\u53E4\u5178") >= 0 || lower.indexOf("\u94A2\u7434") >= 0 || lower.indexOf("\u7EAF\u97F3\u4E50") >= 0) return "\uD83C\uDFB9"
        if (lower.indexOf("\u8BF4\u5531") >= 0 || lower.indexOf("\u5632\u54C8") >= 0 || lower.indexOf("Rap") >= 0) return "\uD83C\uDFA4"
        if (lower.indexOf("RNB") >= 0 || lower.indexOf("\u84DD\u8C03") >= 0 || lower.indexOf("\u7235\u58EB") >= 0) return "\uD83C\uDFB7"
        if (lower.indexOf("\u53E4\u98CE") >= 0 || lower.indexOf("\u56FD\u98CE") >= 0) return "\uD83C\uDF8F"
        if (lower.indexOf("\u6000\u65E7") >= 0 || lower.indexOf("\u7ECF\u5178") >= 0 || lower.indexOf("\u8001\u6B4C") >= 0) return "\uD83D\uDD70"
        if (lower.indexOf("\u6B27\u7F8E") >= 0 || lower.indexOf("\u82F1\u8BED") >= 0) return "\uD83C\uDF0D"
        if (lower.indexOf("K-pop") >= 0 || lower.indexOf("\u97E9\u56FD") >= 0) return "\uD83C\uDDF0\uD83C\uDDF7"
        if (lower.indexOf("\u6E05\u65B0") >= 0 || lower.indexOf("\u9633\u5149") >= 0 || lower.indexOf("\u6D3B\u529B") >= 0) return "\u2600\uFE0F"
        if (lower.indexOf("\u72EC\u7ACB") >= 0 || lower.indexOf("\u5C0F\u4F17") >= 0 || lower.indexOf("\u5B9D\u85CF") >= 0) return "\uD83D\uDC8E"
        if (lower.indexOf("\u6CBB\u6108") >= 0 || lower.indexOf("\u6E29\u6696") >= 0) return "\uD83D\uDC9A"
        if (lower.indexOf("\u8FD0\u52A8") >= 0 || lower.indexOf("\u5065\u8EAB") >= 0) return "\uD83C\uDFC3"
        if (lower.indexOf("\u5B66\u4E60") >= 0 || lower.indexOf("\u4E13\u6CE8") >= 0) return "\uD83D\uDCDA"
        return "\uD83C\uDFB6"
    }

    // Extract song names from AI response text
    function extractSongNames(text) {
        var names = []
        // Pattern: "歌手 - 歌名" or "歌名 - 歌手"
        var pattern = /[\u4e00-\u9fa5a-zA-Z0-9\s]+ - [\u4e00-\u9fa5a-zA-Z0-9\s]+/g
        var matches = text.match(pattern)
        if (matches) {
            for (var i = 0; i < Math.min(matches.length, 3); i++) {
                var name = matches[i].trim()
                // Remove leading numbers like "1. ", "2) "
                name = name.replace(/^\d+[\.\)\u3001]\s*/, "")
                if (name.length > 2 && name.length < 50) {
                    names.push(name)
                }
            }
        }
        return names
    }

    // Build user context string for DeepSeek
    function buildUserContext() {
        if (!behaviorTracker) return ""
        var totalPlays = behaviorTracker.getTotalPlays()
        if (totalPlays < 3) return ""

        var ctx = "[\u5F53\u524D\u7528\u6237\u97F3\u4E50\u504F\u597D]\n"
        var artists = behaviorTracker.getTopArtists(3)
        if (artists.length > 0) {
            ctx += "\u6700\u7231\u6B4C\u624B: " + artists.join("\u3001") + "\n"
        }
        var slot = behaviorTracker.getActiveTimeSlot()
        if (slot) {
            ctx += "\u6D3B\u8DC3\u65F6\u6BB5: " + slot + "\n"
        }
        ctx += "\u603B\u64AD\u653E\u91CF: " + totalPlays + "\u6B21\n"
        if (lastDetectedEmotion) {
            ctx += "\u5F53\u524D\u60C5\u7EEA: " + lastDetectedEmotion + "\n"
        }
        return ctx
    }

    Connections {
        target: qmlBridge
        ignoreUnknownSignals: true

        onAiChatResponse: {
            if (response && response.length > 0) {
                var lastMsg = chatMessages.count > 0 ? chatMessages.get(chatMessages.count - 1) : null
                if (lastMsg && !lastMsg.isUser) {
                    lastMsg.text += response
                    chatMessages.set(chatMessages.count - 1, {"text": lastMsg.text, "isUser": false})
                } else {
                    chatMessages.append({"text": response, "isUser": false})
                }
                chatListView.positionViewAtEnd()
            }
        }

        onAiErrorOccurred: {
            chatMessages.append({"text": "\u274C " + errorMsg, "isUser": false})
            chatListView.positionViewAtEnd()
        }

        // Handle emotion analysis results
        onAiEmotionAnalyzed: {
            if (emotion && emotion.length > 0 && emotion !== "calm") {
                lastDetectedEmotion = emotion
                // Track emotion in behavior tracker
                if (behaviorTracker) {
                    behaviorTracker.trackEmotion(emotion)
                }
                // Show emotion feedback in chat
                var emotionEmoji = emotion === "happy" ? "\uD83D\uDE04" :
                                   emotion === "sad" ? "\uD83D\uDE22" :
                                   emotion === "calm" ? "\u98CE" :
                                   emotion === "energetic" ? "\uD83D\uDD25" :
                                   emotion === "romantic" ? "\uD83D\uDC95" : "\uD83C\uDF1F"
                chatMessages.append({
                    "text": emotionEmoji + " \u68C0\u6D4B\u5230\u60C5\u7EEA: " + emotion + "\n" + description,
                    "isUser": false
                })
                chatListView.positionViewAtEnd()
            }
        }
    }

    Connections {
        target: deepSeek
        ignoreUnknownSignals: true

        onErrorOccurred: {
            chatMessages.append({"text": "\u274C " + errorMsg, "isUser": false})
            chatListView.positionViewAtEnd()
        }
    }

    Connections {
        target: onlineMusic
        ignoreUnknownSignals: true
    }

    // When behaviorTracker data updates (background, no UI refresh needed since Profile tab is removed)
    Connections {
        target: behaviorTracker
        ignoreUnknownSignals: true

        onStatsUpdated: {
            // Data is collected silently in background for AI recommendations
        }
    }

    Connections {
        target: behaviorAnalyzer
        ignoreUnknownSignals: true

        onRecommendationsReady: {
            loadKeywordsFromAnalyzer()
        }

        onRecommendationKeywordsChanged: {
            loadKeywordsFromAnalyzer()
        }

        onAnalyzingChanged: { }
        onHasDataChanged: { }
    }

    function sendChatMessage() {
        var userText = chatInput.text.trim()
        if (userText.length === 0) return

        addChatMessage("user", userText)
        chatInput.text = ""

        // Restore default placeholder
        chatInput.placeholderText = "\u8F93\u5165\u6D88\u606F\uFF0C\u4E0E\u5C0F\u97F5\u5BF9\u8BDD... (\u5982\uFF1A\u63A8\u8350\u6447\u6EDA\u6B4C\u66F2\u3001\u627E\u5468\u6770\u4F26\u7684\u6B4C)"

        // Try local command parsing (quick album search)
        var musicKeywords = processMusicCommand(userText)
        if (musicKeywords) {
            if (onlineMusic && appWindow && appWindow.openAlbum) {
                addChatMessage("assistant", "\uD83D\uDD0D \u6B63\u5728\u4E3A\u60A8\u6253\u5F00\u4E13\u8F91: " + musicKeywords + " ...")
                appWindow.openAlbum(musicKeywords, musicKeywords)
            }
        }

        // Use DeepSeek for AI chat
        if (deepSeek && deepSeek.isAvailable) {
            // Build conversation history
            var hist = []
            for (var i = 0; i < chatMessages.count - 1; i++) {
                var msg = chatMessages.get(i)
                hist.push({"role": msg.isUser ? "user" : "assistant", "content": msg.text})
            }

            // Inject user context for personalization
            var context = buildUserContext()
            deepSeek.chat(userText, hist, context)

            // Asynchronously analyze user emotion (fire and forget)
            deepSeek.analyzeEmotion(userText)
        } else if (aiAssistant) {
            var response = aiAssistant.processNaturalLanguageQuery(userText)
            addChatMessage("assistant", response.message || "\u65E0\u6CD5\u7406\u89E3\u60A8\u7684\u8BF7\u6C42")
        } else {
            addChatMessage("assistant", "\u26A0 AI\u670D\u52A1\u672A\u521D\u59CB\u5316")
        }
    }

    function processMusicCommand(text) {
        var lower = text.toLowerCase()

        var genreMap = {
            "\u6447\u6EDA": "\u6447\u6EDA Rock", "rock": "Rock \u6447\u6EDA",
            "\u6D41\u884C": "\u6D41\u884C Pop", "pop": "Pop \u6D41\u884C",
            "\u53E4\u5178": "\u53E4\u5178 Classical", "classical": "Classical \u53E4\u5178",
            "\u7535\u5B50": "\u7535\u5B50 Electronic", "electronic": "Electronic \u7535\u5B50",
            "\u8BF4\u5531": "\u8BF4\u5531 \u5632\u54C8 Rap", "rap": "Rap Hip-hop",
            "\u6C11\u8C23": "\u6C11\u8C23 Folk", "folk": "Folk \u6C11\u8C23",
            "\u8F7B\u97F3\u4E50": "\u8F7B\u97F3\u4E50 \u94A2\u7434", "jazz": "Jazz \u7235\u58EB",
            "\u53E4\u98CE": "\u53E4\u98CE \u56FD\u98CE \u4E2D\u56FD\u98CE",
            "\u6000\u65E7": "\u6000\u65E7 \u7ECF\u5178 \u8001\u6B4C",
            "\u6CBB\u6108": "\u6CBB\u6108 \u6E29\u6696 \u5B89\u9759",
            "\u8FD0\u52A8": "\u8FD0\u52A8 \u71C3 \u5065\u8EAB",
            "\u5B66\u4E60": "\u5B66\u4E60 \u5DE5\u4F5C \u4E13\u6CE8",
            "RNB": "R&B \u8282\u594F\u84DD\u8C03", "r&b": "R&B \u8282\u594F\u84DD\u8C03",
            "kpop": "K-pop \u97E9\u56FD", "KPOP": "K-pop \u97E9\u56FD",
        }

        for (var key in genreMap) {
            if (lower.indexOf(key.toLowerCase()) !== -1) {
                return genreMap[key]
            }
        }

        if (lower.indexOf("\u63A8\u8350\u6B4C") !== -1 || lower.indexOf("\u63A8\u8350\u97F3\u4E50") !== -1 ||
            lower.indexOf("\u60F3\u542C") !== -1 || lower.indexOf("\u627E\u6B4C") !== -1 ||
            lower.indexOf("\u6709\u4EC0\u4E48\u6B4C") !== -1 || lower.indexOf("\u6709\u4EC0\u4E48\u597D\u6B4C") !== -1 ||
            lower.indexOf("\u63A8\u8350\u51E0\u9996") !== -1) {
            return "\u70ED\u95E8 \u63A8\u8350 \u65B0\u6B4C"
        }

        if (lower.indexOf("\u5468\u6770\u4F26") !== -1) return "\u5468\u6770\u4F26"
        if (lower.indexOf("\u9093\u7D2B\u68CB") !== -1) return "\u9093\u7D2B\u68CB"
        if (lower.indexOf("\u6797\u4FCA\u6770") !== -1) return "\u6797\u4FCA\u6770"
        if (lower.indexOf("\u9648\u5955\u8FC5") !== -1) return "\u9648\u5955\u8FC5"
        if (lower.indexOf("\u4E94\u6708\u5929") !== -1) return "\u4E94\u6708\u5929"
        if (lower.indexOf("Taylor") !== -1 || lower.indexOf("\u9709\u9709") !== -1) return "Taylor Swift"
        if (lower.indexOf("BTS") !== -1 || lower.indexOf("\u9632\u5F39") !== -1) return "BTS"
        if (lower.indexOf("Blackpink") !== -1) return "BLACKPINK"

        var searchPatterns = ["\u641C\u7D22", "\u627E", "\u64AD\u653E", "\u653E\u4E00\u9996", "\u6765\u4E00\u9996", "\u70B9\u6B4C"]
        for (var j = 0; j < searchPatterns.length; j++) {
            var idx = lower.indexOf(searchPatterns[j])
            if (idx !== -1) {
                var keyword = text.substring(idx + searchPatterns[j].length).trim()
                if (keyword.length > 0) return keyword
                return "\u70ED\u95E8 \u63A8\u8350"
            }
        }

        return null
    }

    function addChatMessage(isUser, text) {
        chatMessages.append({"text": text, "isUser": isUser})
        chatListView.positionViewAtEnd()
    }
}
