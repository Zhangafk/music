import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

Rectangle {
    id: leftNavigationPane
    
    width: themeManager.leftNavWidth
    anchors.top: parent.top
    anchors.bottom: parent.bottom
    color: themeManager.navBgColor
    
    Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 1
        color: themeManager.dividerColor
    }
    
    signal pageSelected(string page)
    signal profileRequested()
    
    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        
        // Logo Area
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: themeManager.logoAreaHeight
            color: "transparent"
            
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: themeManager.pageMargin
                anchors.rightMargin: themeManager.paddingLarge

                Rectangle {
                    Layout.preferredWidth: themeManager.buttonSizeSmall
                    Layout.preferredHeight: themeManager.buttonSizeSmall
                    radius: themeManager.radiusPill
                    color: themeManager.accent
                    
                    Text {
                        anchors.centerIn: parent
                        text: "♪"
                        font.pixelSize: themeManager.fontSizeLarge
                        color: themeManager.textInverse
                    }
                }
                
                Text {
                    text: "MelodyMind"
                    font.pixelSize: themeManager.fontSizeLarge
                    font.weight: Font.Bold
                    color: themeManager.textPrimary
                }
                
                Item { Layout.fillWidth: true }
            }
        }
        
        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: themeManager.paddingLarge
            Layout.rightMargin: themeManager.paddingLarge
            height: 1
            color: themeManager.dividerColor
        }
        
        // Main Navigation
        ListView {
            id: mainNavList
            Layout.fillWidth: true
            Layout.preferredHeight: contentHeight
            interactive: false
            
            model: ListModel {
                ListElement { label: "发现音乐"; page: "home" }
                ListElement { label: "🔍 搜索"; page: "search" }
                ListElement { label: "音乐库"; page: "library" }
                ListElement { label: "推荐"; page: "recommendation" }
                ListElement { label: "播放列表"; page: "playlist" }
                ListElement { label: "🤖 AI助手"; page: "aiAssistant" }
            }
            
            delegate: Rectangle {
                width: mainNavList.width
                height: themeManager.navItemHeight
                color: {
                    if (mainNavList.currentIndex === index) return themeManager.navHoverBg
                    if (navMouse.containsMouse) return themeManager.navHoverBg
                    return "transparent"
                }
                
                Behavior on color { ColorAnimation { duration: 150 } }
                
                Rectangle {
                    visible: mainNavList.currentIndex === index
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: 3
                    color: themeManager.accent
                }
                
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.leftMargin: themeManager.pageMargin
                    text: model.label
                    font.pixelSize: themeManager.fontSizeNav
                    font.weight: mainNavList.currentIndex === index ? Font.Medium : Font.Normal
                    color: mainNavList.currentIndex === index ? themeManager.navTextActive : themeManager.navTextColor
                }
                
                MouseArea {
                    id: navMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    
                    onClicked: {
                        mainNavList.currentIndex = index
                        leftNavigationPane.pageSelected(model.page)
                    }
                }
            }
            
            currentIndex: 0
        }
        
        // My Music Section Header
        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: themeManager.paddingLarge
            Layout.preferredHeight: themeManager.navItemHeightSmall
            color: "transparent"
            
            Text {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: themeManager.pageMargin
                text: "我的音乐"
                font.pixelSize: themeManager.fontSizeTiny
                color: themeManager.textMuted
            }
        }
        
        // My Music List
        ListView {
            id: myMusicList
            Layout.fillWidth: true
            Layout.preferredHeight: contentHeight
            interactive: false
            
            model: ListModel {
                ListElement { label: "最近播放"; page: "history" }
                ListElement { label: "我的收藏"; page: "favorites" }
                ListElement { label: "本地音乐"; page: "local" }
            }
            
            delegate: Rectangle {
                width: myMusicList.width
                height: themeManager.navItemHeightSmall
                color: myMusicMouse.containsMouse ? themeManager.navHoverBg : "transparent"
                
                Behavior on color { ColorAnimation { duration: 150 } }
                
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.leftMargin: themeManager.pageMargin
                    text: model.label
                    font.pixelSize: themeManager.fontSizeBody
                    color: themeManager.navTextColor
                }
                
                MouseArea {
                    id: myMusicMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    
                    onClicked: {
                        leftNavigationPane.pageSelected(model.page)
                    }
                }
            }
        }
        
        Item { Layout.fillHeight: true }
        
        // User avatar at bottom
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 50
            color: userAvatarMouse.containsMouse ? themeManager.navHoverBg : "transparent"

            Behavior on color { ColorAnimation { duration: 150 } }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: themeManager.pageMargin
                anchors.rightMargin: themeManager.paddingLarge
                spacing: 10

                // 头像圆
                Rectangle {
                    Layout.preferredWidth: 28
                    Layout.preferredHeight: 28
                    radius: 14
                    color: themeManager.accent
                    opacity: 0.85
                    clip: true

                    // 头像图片
                    Image {
                        id: navAvatarImg
                        anchors.fill: parent
                        source: {
                            var auth = qmlBridge ? qmlBridge.authService : null
                            return (auth && auth.isLoggedIn && auth.currentAvatarPath && auth.currentAvatarPath !== "") ?
                                   "file:///" + auth.currentAvatarPath : ""
                        }
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        cache: true
                        visible: source !== ""
                    }

                    Text {
                        anchors.centerIn: parent
                        text: {
                            var auth = qmlBridge ? qmlBridge.authService : null
                            if (!auth || !auth.isLoggedIn) return "\uD83D\uDC64"
                            var nick = auth.currentNickname || auth.currentUsername
                            return nick.charAt(0).toUpperCase()
                        }
                        font.pixelSize: authExists.isLoggedIn ? 14 : 16
                        font.weight: authExists.isLoggedIn ? Font.Bold : Font.Normal
                        color: themeManager.textInverse
                        visible: navAvatarImg.source === ""
                    }

                    // 用于响应式更新的绑定辅助
                    property var authExists: qmlBridge ? qmlBridge.authService : null
                }

                // 用户名或登录提示
                Text {
                    text: {
                        var auth = qmlBridge ? qmlBridge.authService : null
                        if (!auth || !auth.isLoggedIn) return "点击登录"
                        return auth.currentNickname || auth.currentUsername
                    }
                    font.pixelSize: themeManager.fontSizeBody
                    color: themeManager.navTextColor
                    font.weight: {
                        var auth = qmlBridge ? qmlBridge.authService : null
                        return (auth && auth.isLoggedIn) ? Font.Medium : Font.Normal
                    }
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                // 右侧箭头
                Text {
                    text: "\u203A"
                    font.pixelSize: 16
                    color: themeManager.textMuted
                }
            }

            MouseArea {
                id: userAvatarMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: leftNavigationPane.profileRequested()
            }
        }

        // Settings at bottom
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 50
            color: settingsMouse.containsMouse ? themeManager.navHoverBg : "transparent"
            
            Behavior on color { ColorAnimation { duration: 150 } }
            
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: themeManager.pageMargin
                anchors.rightMargin: themeManager.paddingLarge

                Text {
                    text: "设置"
                    font.pixelSize: themeManager.fontSizeBody
                    color: themeManager.navTextColor
                }
                
                Item { Layout.fillWidth: true }
                
                Text {
                    text: themeManager.isDarkMode ? "🌙" : "☀"
                    font.pixelSize: themeManager.fontSizeNav
                }
            }
            
            MouseArea {
                id: settingsMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                
                onClicked: {
                    leftNavigationPane.pageSelected("settings")
                }
            }
        }
    }
}
