import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import QtQuick.Dialogs 1.3
import "../theme"

// 毛玻璃拟态风格个人中心侧边面板
Rectangle {
    id: profilePanel

    // 外部属性
    property bool panelOpen: false
    property string currentView: {
        // 启动时根据登录状态自动选择视图
        var auth = qmlBridge ? qmlBridge.authService : null
        return (auth && auth.isLoggedIn) ? "profile" : "login"
    }  // "login", "register", "profile"

    visible: panelOpen
    opacity: panelOpen ? 1 : 0

    Behavior on opacity {
        NumberAnimation { duration: 200 }
    }

    signal closePanel()

    // 关闭面板：直接设置自身 panelOpen
    function closeThisPanel() {
        profilePanel.panelOpen = false
        if (parent && typeof parent.panelOpen !== "undefined") {
            parent.panelOpen = false
        }
    }

    // 面板宽度
    width: 340
    anchors.top: parent.top
    anchors.bottom: parent.bottom
    anchors.right: parent.right
    color: "transparent"

    // 遮罩层
    Rectangle {
        id: panelOverlay
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: parent.width - profileContent.width
        color: Qt.rgba(0, 0, 0, 0.3)
        visible: profilePanel.panelOpen
        opacity: profilePanel.panelOpen ? 1 : 0

        Behavior on opacity { NumberAnimation { duration: 250; easing.type: Easing.InOutCubic } }

        MouseArea {
            anchors.fill: parent
            onClicked: profilePanel.closeThisPanel()
        }
    }

    // 毛玻璃面板主体
    Rectangle {
        id: profileContent
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        width: 340
        color: Qt.rgba(0.12, 0.12, 0.12, 0.78)

        // 毛玻璃模糊层 (Qt 5.12 使用半透明矩形模拟)
        Rectangle {
            anchors.fill: parent
            color: themeManager.isDarkMode
                   ? Qt.rgba(0.08, 0.08, 0.10, 0.88)
                   : Qt.rgba(0.96, 0.96, 0.97, 0.92)
            radius: 0

            // 内边框高光
            Rectangle {
                anchors.fill: parent
                anchors.margins: 0
                color: "transparent"
                border.width: 1
                border.color: Qt.rgba(1, 1, 1, 0.08)
            }
        }

        ColumnLayout {
            id: panelColumn
            anchors.fill: parent
            spacing: 0

            // ========== 顶部栏 ==========
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 56
                color: "transparent"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 16
                    spacing: 12

                    Text {
                        text: {
                            if (profilePanel.currentView === "login") return "登录"
                            if (profilePanel.currentView === "register") return "注册"
                            return "个人中心"
                        }
                        font.pixelSize: themeManager.fontSizeLarge
                        font.weight: Font.Bold
                        color: themeManager.textPrimary
                    }

                    Item { Layout.fillWidth: true }

                    // 关闭按钮
                    Rectangle {
                        Layout.preferredWidth: 32
                        Layout.preferredHeight: 32
                        radius: 16
                        color: closeBtnMouse.containsMouse
                               ? themeManager.backgroundTertiary : "transparent"

                        Behavior on color { ColorAnimation { duration: 150 } }

                        Text {
                            anchors.centerIn: parent
                            text: "\u2715"
                            font.pixelSize: 16
                            color: themeManager.textSecondary
                        }

                        MouseArea {
                            id: closeBtnMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: profilePanel.closeThisPanel()
                        }
                    }
                }
            }

            // 分割线
            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                height: 1
                color: themeManager.dividerColor
            }

            // ========== 内容区域 ==========
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                clip: true

                // 登录视图
                Item {
                    id: loginView
                    anchors.fill: parent
                    visible: profilePanel.currentView === "login"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.topMargin: 32
                        spacing: 20

                        // Logo
                        Column {
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 12

                            Rectangle {
                                width: 64
                                height: 64
                                radius: 32
                                color: themeManager.accent
                                anchors.horizontalCenter: parent.horizontalCenter

                                Text {
                                    anchors.centerIn: parent
                                    text: "\u266B"
                                    font.pixelSize: 28
                                    color: themeManager.textInverse
                                }
                            }

                            Text {
                                text: "欢迎回来"
                                font.pixelSize: themeManager.fontSizeTitle
                                font.weight: Font.Bold
                                color: themeManager.textPrimary
                                anchors.horizontalCenter: parent.horizontalCenter
                            }

                            Text {
                                text: "登录 MelodyMind，开启音乐之旅"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textMuted
                                anchors.horizontalCenter: parent.horizontalCenter
                            }
                        }

                        Item { Layout.preferredHeight: 8 }

                        // 用户名输入框
                        Column {
                            Layout.fillWidth: true
                            spacing: 6

                            Text {
                                text: "用户名"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textSecondary
                            }

                            Rectangle {
                                width: parent.width
                                height: 44
                                radius: themeManager.radiusCard
                                color: themeManager.isDarkMode
                                       ? Qt.rgba(1, 1, 1, 0.06)
                                       : Qt.rgba(0, 0, 0, 0.04)
                                border.width: loginUsernameField.activeFocus ? 2 : 1
                                border.color: loginUsernameField.activeFocus
                                                ? themeManager.accent : themeManager.borderColor

                                Behavior on border.color { ColorAnimation { duration: 200 } }

                                TextField {
                                    id: loginUsernameField
                                    anchors.fill: parent
                                    anchors.leftMargin: 14
                                    anchors.rightMargin: 14
                                    background: null
                                    placeholderText: "请输入用户名"
                                    font.pixelSize: themeManager.fontSizeBody
                                    color: themeManager.textPrimary
                                    selectByMouse: true
                                    onAccepted: loginPasswordField.forceActiveFocus()
                                }
                            }
                        }

                        // 密码输入框
                        Column {
                            Layout.fillWidth: true
                            spacing: 6

                            Text {
                                text: "密码"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textSecondary
                            }

                            Rectangle {
                                width: parent.width
                                height: 44
                                radius: themeManager.radiusCard
                                color: themeManager.isDarkMode
                                       ? Qt.rgba(1, 1, 1, 0.06)
                                       : Qt.rgba(0, 0, 0, 0.04)
                                border.width: loginPasswordField.activeFocus ? 2 : 1
                                border.color: loginPasswordField.activeFocus
                                                ? themeManager.accent : themeManager.borderColor

                                Behavior on border.color { ColorAnimation { duration: 200 } }

                                TextField {
                                    id: loginPasswordField
                                    anchors.fill: parent
                                    anchors.leftMargin: 14
                                    anchors.rightMargin: 14
                                    background: null
                                    placeholderText: "请输入密码"
                                    font.pixelSize: themeManager.fontSizeBody
                                    color: themeManager.textPrimary
                                    echoMode: TextInput.Password
                                    selectByMouse: true
                                    onAccepted: loginView.doLogin()
                                }
                            }
                        }

                        // 错误提示
                        Text {
                            id: loginErrorText
                            Layout.fillWidth: true
                            visible: false
                            font.pixelSize: themeManager.fontSizeTiny
                            color: themeManager.dangerColor
                            wrapMode: Text.Wrap
                        }

                        // 登录按钮
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 46
                            radius: themeManager.radiusCard
                            color: loginBtnMouse.containsMouse ? themeManager.accentDark : themeManager.accent

                            Behavior on color { ColorAnimation { duration: 150 } }

                            Text {
                                anchors.centerIn: parent
                                text: "登 录"
                                font.pixelSize: themeManager.fontSizeSection
                                font.weight: Font.Medium
                                color: themeManager.textInverse
                            }

                            MouseArea {
                                id: loginBtnMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: loginView.doLogin()
                            }
                        }

                        // 切换到注册
                        Row {
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 4

                            Text {
                                text: "没有账号？"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textMuted
                            }

                            Text {
                                text: "立即注册"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.accent
                                font.underline: true

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: profilePanel.currentView = "register"
                                }
                            }
                        }

                        Item { Layout.fillHeight: true }
                    }

                    function doLogin() {
                        var auth = qmlBridge ? qmlBridge.authService : null
                        if (!auth) {
                            loginErrorText.text = "系统未就绪，请稍后重试"
                            loginErrorText.visible = true
                            return
                        }
                        var user = loginUsernameField.text.trim()
                        var pass = loginPasswordField.text
                        if (!user || !pass) {
                            loginErrorText.text = "请填写用户名和密码"
                            loginErrorText.visible = true
                            return
                        }
                        var ok = auth.login(user, pass)
                        if (ok) {
                            loginErrorText.visible = false
                            loginUsernameField.text = ""
                            loginPasswordField.text = ""
                            profilePanel.currentView = "profile"
                        }
                    }
                }

                // 注册视图
                Item {
                    id: registerView
                    anchors.fill: parent
                    visible: profilePanel.currentView === "register"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.topMargin: 24
                        spacing: 16

                        Column {
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 8

                            Text {
                                text: "创建账号"
                                font.pixelSize: themeManager.fontSizeTitle
                                font.weight: Font.Bold
                                color: themeManager.textPrimary
                                anchors.horizontalCenter: parent.horizontalCenter
                            }

                            Text {
                                text: "加入 MelodyMind，发现更多音乐"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textMuted
                                anchors.horizontalCenter: parent.horizontalCenter
                            }
                        }

                        // 用户名
                        Column {
                            Layout.fillWidth: true
                            spacing: 5

                            Text {
                                text: "用户名 (3-32个字符)"
                                font.pixelSize: themeManager.fontSizeTiny
                                color: themeManager.textSecondary
                            }

                            Rectangle {
                                width: parent.width
                                height: 42
                                radius: themeManager.radiusCard
                                color: themeManager.isDarkMode
                                       ? Qt.rgba(1, 1, 1, 0.06)
                                       : Qt.rgba(0, 0, 0, 0.04)
                                border.width: regUsernameField.activeFocus ? 2 : 1
                                border.color: regUsernameField.activeFocus
                                                ? themeManager.accent : themeManager.borderColor

                                TextField {
                                    id: regUsernameField
                                    anchors.fill: parent
                                    anchors.leftMargin: 14
                                    anchors.rightMargin: 14
                                    background: null
                                    placeholderText: "设置用户名"
                                    font.pixelSize: themeManager.fontSizeBody
                                    color: themeManager.textPrimary
                                    selectByMouse: true
                                }
                            }
                        }

                        // 昵称
                        Column {
                            Layout.fillWidth: true
                            spacing: 5

                            Text {
                                text: "昵称 (可选)"
                                font.pixelSize: themeManager.fontSizeTiny
                                color: themeManager.textSecondary
                            }

                            Rectangle {
                                width: parent.width
                                height: 42
                                radius: themeManager.radiusCard
                                color: themeManager.isDarkMode
                                       ? Qt.rgba(1, 1, 1, 0.06)
                                       : Qt.rgba(0, 0, 0, 0.04)
                                border.width: regNicknameField.activeFocus ? 2 : 1
                                border.color: regNicknameField.activeFocus
                                                ? themeManager.accent : themeManager.borderColor

                                TextField {
                                    id: regNicknameField
                                    anchors.fill: parent
                                    anchors.leftMargin: 14
                                    anchors.rightMargin: 14
                                    background: null
                                    placeholderText: "设置昵称"
                                    font.pixelSize: themeManager.fontSizeBody
                                    color: themeManager.textPrimary
                                    selectByMouse: true
                                }
                            }
                        }

                        // 密码
                        Column {
                            Layout.fillWidth: true
                            spacing: 5

                            Text {
                                text: "密码 (至少4个字符)"
                                font.pixelSize: themeManager.fontSizeTiny
                                color: themeManager.textSecondary
                            }

                            Rectangle {
                                width: parent.width
                                height: 42
                                radius: themeManager.radiusCard
                                color: themeManager.isDarkMode
                                       ? Qt.rgba(1, 1, 1, 0.06)
                                       : Qt.rgba(0, 0, 0, 0.04)
                                border.width: regPasswordField.activeFocus ? 2 : 1
                                border.color: regPasswordField.activeFocus
                                                ? themeManager.accent : themeManager.borderColor

                                TextField {
                                    id: regPasswordField
                                    anchors.fill: parent
                                    anchors.leftMargin: 14
                                    anchors.rightMargin: 14
                                    background: null
                                    placeholderText: "设置密码"
                                    font.pixelSize: themeManager.fontSizeBody
                                    color: themeManager.textPrimary
                                    echoMode: TextInput.Password
                                    selectByMouse: true
                                }
                            }
                        }

                        // 确认密码
                        Column {
                            Layout.fillWidth: true
                            spacing: 5

                            Text {
                                text: "确认密码"
                                font.pixelSize: themeManager.fontSizeTiny
                                color: themeManager.textSecondary
                            }

                            Rectangle {
                                width: parent.width
                                height: 42
                                radius: themeManager.radiusCard
                                color: themeManager.isDarkMode
                                       ? Qt.rgba(1, 1, 1, 0.06)
                                       : Qt.rgba(0, 0, 0, 0.04)
                                border.width: regConfirmField.activeFocus ? 2 : 1
                                border.color: regConfirmField.activeFocus
                                                ? themeManager.accent : themeManager.borderColor

                                TextField {
                                    id: regConfirmField
                                    anchors.fill: parent
                                    anchors.leftMargin: 14
                                    anchors.rightMargin: 14
                                    background: null
                                    placeholderText: "再次输入密码"
                                    font.pixelSize: themeManager.fontSizeBody
                                    color: themeManager.textPrimary
                                    echoMode: TextInput.Password
                                    selectByMouse: true
                                    onAccepted: registerView.doRegister()
                                }
                            }
                        }

                        // 错误/成功提示
                        Text {
                            id: regErrorText
                            Layout.fillWidth: true
                            visible: false
                            font.pixelSize: themeManager.fontSizeTiny
                            color: themeManager.dangerColor
                            wrapMode: Text.Wrap
                        }
                        Text {
                            id: regSuccessText
                            Layout.fillWidth: true
                            visible: false
                            font.pixelSize: themeManager.fontSizeTiny
                            color: themeManager.successColor
                            wrapMode: Text.Wrap
                        }

                        // 注册按钮
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 44
                            radius: themeManager.radiusCard
                            color: regBtnMouse.containsMouse ? themeManager.accentDark : themeManager.accent

                            Behavior on color { ColorAnimation { duration: 150 } }

                            Text {
                                anchors.centerIn: parent
                                text: "注 册"
                                font.pixelSize: themeManager.fontSizeSection
                                font.weight: Font.Medium
                                color: themeManager.textInverse
                            }

                            MouseArea {
                                id: regBtnMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: registerView.doRegister()
                            }
                        }

                        // 切换到登录
                        Row {
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 4

                            Text {
                                text: "已有账号？"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textMuted
                            }

                            Text {
                                text: "立即登录"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.accent
                                font.underline: true

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        profilePanel.currentView = "login"
                                        regErrorText.visible = false
                                        regSuccessText.visible = false
                                    }
                                }
                            }
                        }

                        Item { Layout.fillHeight: true }
                    }

                    function doRegister() {
                        var auth = qmlBridge ? qmlBridge.authService : null
                        if (!auth) {
                            regErrorText.text = "系统未就绪"
                            regErrorText.visible = true
                            return
                        }
                        var user = regUsernameField.text.trim()
                        var nick = regNicknameField.text.trim()
                        var pass = regPasswordField.text
                        var confirm = regConfirmField.text

                        regErrorText.visible = false
                        regSuccessText.visible = false

                        if (!user || !pass) {
                            regErrorText.text = "用户名和密码不能为空"
                            regErrorText.visible = true
                            return
                        }
                        if (pass !== confirm) {
                            regErrorText.text = "两次密码输入不一致"
                            regErrorText.visible = true
                            return
                        }

                        var ok = auth.registerUser(user, pass, nick)
                        if (ok) {
                            regSuccessText.text = "注册成功！请登录"
                            regSuccessText.visible = true
                            regUsernameField.text = ""
                            regNicknameField.text = ""
                            regPasswordField.text = ""
                            regConfirmField.text = ""
                            // 2秒后自动切换到登录
                            regSuccessTimer.start()
                        }
                    }

                    Timer {
                        id: regSuccessTimer
                        interval: 2000
                        repeat: false
                        onTriggered: {
                            profilePanel.currentView = "login"
                            regSuccessText.visible = false
                        }
                    }
                }

                // 个人中心视图
                Item {
                    id: profileView
                    anchors.fill: parent
                    visible: profilePanel.currentView === "profile"

                    Flickable {
                        anchors.fill: parent
                        contentHeight: profileColumnContent.implicitHeight
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds

                        ColumnLayout {
                            id: profileColumnContent
                            anchors.fill: parent
                            anchors.topMargin: 16
                            spacing: 16

                            // 用户头像和基本信息
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 14

                                // 大头像
                                Rectangle {
                                    Layout.preferredWidth: 56
                                    Layout.preferredHeight: 56
                                    radius: 28
                                    color: themeManager.accent
                                    opacity: 0.85
                                    clip: true

                                    // 头像图片
                                    Image {
                                        id: profileAvatarImg
                                        anchors.fill: parent
                                        source: {
                                            var auth = qmlBridge ? qmlBridge.authService : null
                                            return (auth && auth.currentAvatarPath && auth.currentAvatarPath !== "") ?
                                                   "file:///" + auth.currentAvatarPath : ""
                                        }
                                        fillMode: Image.PreserveAspectCrop
                                        asynchronous: true
                                        cache: true
                                        visible: source !== ""
                                    }

                                    // 无头像时显示首字母
                                    Text {
                                        anchors.centerIn: parent
                                        text: {
                                            var auth = qmlBridge ? qmlBridge.authService : null
                                            var nick = auth ? auth.currentNickname : ""
                                            if (!nick) return "\uD83D\uDC64"
                                            return nick.charAt(0).toUpperCase()
                                        }
                                        font.pixelSize: 24
                                        font.weight: Font.Bold
                                        color: themeManager.textInverse
                                        visible: profileAvatarImg.source === ""
                                    }

                                    // 更换头像按钮（悬浮显示）
                                    Rectangle {
                                        anchors.fill: parent
                                        radius: 28
                                        color: Qt.rgba(0, 0, 0, 0.45)
                                        visible: avatarChangeMouse.containsMouse

                                        Text {
                                            anchors.centerIn: parent
                                            text: "\uD83D\uDDBC"
                                            font.pixelSize: 18
                                            color: "#ffffff"
                                        }
                                    }

                                    MouseArea {
                                        id: avatarChangeMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            avatarFileDialog.open()
                                        }
                                    }
                                }

                                // 隐藏的文件选择对话框
                                Rectangle {
                                    visible: false
                                }

                                Column {
                                    Layout.fillWidth: true
                                    spacing: 3

                                    Text {
                                        text: {
                                            var auth = qmlBridge ? qmlBridge.authService : null
                                            return auth ? auth.currentNickname : "用户"
                                        }
                                        font.pixelSize: themeManager.fontSizeLarge
                                        font.weight: Font.Bold
                                        color: themeManager.textPrimary
                                    }

                                    Text {
                                        text: {
                                            var auth = qmlBridge ? qmlBridge.authService : null
                                            return auth ? ("@" + auth.currentUsername) : ""
                                        }
                                        font.pixelSize: themeManager.fontSizeTiny
                                        color: themeManager.textMuted
                                    }
                                }
                            }

                            // 统计卡片 (毛玻璃效果)
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 72
                                radius: themeManager.radiusLarge
                                color: themeManager.isDarkMode
                                       ? Qt.rgba(1, 1, 1, 0.05)
                                       : Qt.rgba(0, 0, 0, 0.03)
                                border.width: 1
                                border.color: Qt.rgba(1, 1, 1, 0.06)

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 12

                                    Repeater {
                                        model: ListModel {
                                            ListElement { label: "播放"; key: "play_count"; icon: "\u25B6" }
                                            ListElement { label: "收藏"; key: "favorite_count"; icon: "\u2764" }
                                            ListElement { label: "评论"; key: "comment_count"; icon: "\u270E" }
                                        }

                                        Rectangle {
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            color: "transparent"

                                            Column {
                                                anchors.centerIn: parent
                                                spacing: 2

                                                Text {
                                                    text: model.icon
                                                    font.pixelSize: 16
                                                    anchors.horizontalCenter: parent.horizontalCenter
                                                }

                                                Text {
                                                    text: {
                                                        var auth = qmlBridge ? qmlBridge.authService : null
                                                        if (!auth) return "0"
                                                        var stats = auth.getPlayStats()
                                                        return stats[model.key] || "0"
                                                    }
                                                    font.pixelSize: themeManager.fontSizeSection
                                                    font.weight: Font.Bold
                                                    color: themeManager.textPrimary
                                                    anchors.horizontalCenter: parent.horizontalCenter
                                                }

                                                Text {
                                                    text: model.label
                                                    font.pixelSize: 9
                                                    color: themeManager.textMuted
                                                    anchors.horizontalCenter: parent.horizontalCenter
                                                }
                                            }

                                            // 分隔线
                                            Rectangle {
                                                visible: index < 2
                                                anchors.right: parent.right
                                                anchors.top: parent.top
                                                anchors.bottom: parent.bottom
                                                width: 1
                                                color: themeManager.dividerColor
                                            }
                                        }
                                    }
                                }
                            }

                            // 退出登录按钮
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 42
                                radius: themeManager.radiusCard
                                color: logoutMouse.containsMouse ? themeManager.dangerColor : Qt.rgba(1, 0.27, 0.34, 0.12)
                                border.width: 1
                                border.color: Qt.rgba(1, 0.27, 0.34, 0.2)

                                Behavior on color { ColorAnimation { duration: 150 } }

                                Text {
                                    anchors.centerIn: parent
                                    text: "\uD83D\uDD12  退出登录"
                                    font.pixelSize: themeManager.fontSizeBody
                                    color: logoutMouse.containsMouse ? themeManager.textInverse : themeManager.dangerColor
                                }

                                MouseArea {
                                    id: logoutMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        var auth = qmlBridge ? qmlBridge.authService : null
                                        if (auth) auth.logout()
                                        profilePanel.currentView = "login"
                                    }
                                }
                            }

                            Item { Layout.preferredHeight: 8 }

                            // 数据库状态提示
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 36
                                radius: themeManager.radiusSmall
                                color: {
                                    var auth = qmlBridge ? qmlBridge.authService : null
                                    if (!auth) return Qt.rgba(0.6, 0.6, 0.6, 0.15)
                                    return auth.dbConnected
                                           ? Qt.rgba(0.13, 0.77, 0.37, 0.1)
                                           : Qt.rgba(1, 0.27, 0.34, 0.1)
                                }

                                Row {
                                    anchors.centerIn: parent
                                    spacing: 6

                                    Text {
                                        text: {
                                            var auth = qmlBridge ? qmlBridge.authService : null
                                            if (!auth) return "\u26A0"
                                            return auth.dbConnected ? "\u2705" : "\u26A0"
                                        }
                                        font.pixelSize: 12
                                    }

                                    Text {
                                        text: {
                                            var auth = qmlBridge ? qmlBridge.authService : null
                                            if (!auth) return "认证服务未就绪"
                                            return auth.dbConnected ? "MySQL 已连接" : "MySQL 未连接"
                                        }
                                        font.pixelSize: 11
                                        color: {
                                            var auth = qmlBridge ? qmlBridge.authService : null
                                            if (!auth) return themeManager.textMuted
                                            return auth.dbConnected ? themeManager.successColor : themeManager.dangerColor
                                        }
                                    }
                                }
                            }

                            Item { Layout.fillHeight: true }
                        }
                    }
                }
            }
        }
    }

    // ========== 头像选择对话框 ==========
    FileDialog {
        id: avatarFileDialog
        title: "选择头像图片"
        nameFilters: ["图片文件 (*.png *.jpg *.jpeg *.bmp *.gif)", "所有文件 (*)"]
        folder: shortcuts.home
        selectMultiple: false

        onAccepted: {
            var auth = qmlBridge ? qmlBridge.authService : null
            if (!auth) return
            var filePath = fileUrl.toString()
            // Qt 5.12 FileDialog 返回 file:/// 路径，去掉前缀
            if (filePath.indexOf("file:///") === 0) {
                filePath = filePath.substring(8)
            }
            var result = auth.updateAvatar(filePath)
        }
        }
        onRejected: {}
    }
    }

    // ========== 监听认证状态变化 ==========
    Connections {
        target: qmlBridge ? qmlBridge.authService : null
        ignoreUnknownSignals: true

        onLoginFailed: {
            if (profilePanel.currentView === "login") {
                loginErrorText.text = reason
                loginErrorText.visible = true
            }
        }

        onLoginSuccess: {
            profilePanel.currentView = "profile"
            profilePanel.closeThisPanel()
        }

        onRegisterFailed: {
            if (profilePanel.currentView === "register") {
                regErrorText.text = reason
                regErrorText.visible = true
            }
        }

        onAuthStateChanged: {
            if (!loggedIn) {
                profilePanel.currentView = "login"
            } else {
                // 会话恢复成功时，自动切换到用户信息视图
                if (profilePanel.currentView === "login" || profilePanel.currentView === "register") {
                    profilePanel.currentView = "profile"
                }
            }
        }
    }
}
