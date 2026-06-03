import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"
import "../components"

Page {
    id: settingsPage
    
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
                text: qsTr("设置")
                font.pixelSize: themeManager.fontSizeTitle
                font.weight: Font.DemiBold
                color: themeManager.textPrimary
            }
            
            Item { Layout.fillWidth: true }
            
            SearchBar {
                id: settingsSearchBar
                implicitWidth: 240
                placeholderText: qsTr("搜索设置项...")
            }
        }
    }
    
    Flickable {
        anchors.fill: parent
        contentHeight: settingsColumn.implicitHeight + themeManager.spacingLarge * 2
        clip: true
        
        ScrollBar.vertical: ScrollBar {
            policy: settingsColumn.implicitHeight > settingsPage.height 
                   ? ScrollBar.AlwaysOn : ScrollBar.AsNeeded
            width: 8
        }
        
        ColumnLayout {
            id: settingsColumn
            width: parent.width - themeManager.spacingLarge * 2
            x: themeManager.spacingLarge
            spacing: themeManager.spacingMedium
            
            CollapsiblePanel {
                id: generalPanel
                Layout.fillWidth: true
                panelTitle: qsTr("通用设置")
                expanded: true
                
                ColumnLayout {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    spacing: themeManager.spacingMedium
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        Text {
                            text: qsTr("界面语言:")
                            font.pixelSize: themeManager.fontSizeBody
                            color: themeManager.textSecondary
                            Layout.preferredWidth: 100
                        }
                        
                        ComboBox {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 200
                            model: ["简体中文", "English", "日本語"]
                            currentIndex: 0
                        }
                    }
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        Text {
                            text: qsTr("主题模式:")
                            font.pixelSize: themeManager.fontSizeBody
                            color: themeManager.textSecondary
                            Layout.preferredWidth: 100
                        }
                        
                        ComboBox {
                            id: themeCombo
                            Layout.fillWidth: true
                            Layout.preferredWidth: 200
                            model: [qsTr("跟随系统"), qsTr("浅色模式"), qsTr("深色模式")]
                            currentIndex: 2
                            
                            onActivated: {
                                if (index === 2) {
                                    themeManager.isDarkMode = true
                                } else if (index === 1) {
                                    themeManager.isDarkMode = false
                                }
                            }
                        }
                    }
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        Text {
                            text: qsTr("启动行为:")
                            font.pixelSize: themeManager.fontSizeBody
                            color: themeManager.textSecondary
                            Layout.preferredWidth: 100
                        }
                        
                        ComboBox {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 200
                            model: [qsTr("恢复上次状态"), qsTr("显示首页"), qsTr("显示音乐库")]
                            currentIndex: 0
                        }
                    }
                    
                    CheckBox {
                        text: qsTr("启用桌面通知")
                        font.pixelSize: themeManager.fontSizeBody
                        checked: true
                    }
                    
                    CheckBox {
                        text: qsTr("最小化到系统托盘")
                        font.pixelSize: themeManager.fontSizeBody
                        checked: true
                    }
                }
            }
            
            CollapsiblePanel {
                id: playbackPanel
                Layout.fillWidth: true
                panelTitle: qsTr("播放设置")
                expanded: false
                
                ColumnLayout {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    spacing: themeManager.spacingMedium
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        Text {
                            text: qsTr("音频输出:")
                            font.pixelSize: themeManager.fontSizeBody
                            color: themeManager.textSecondary
                            Layout.preferredWidth: 100
                        }
                        
                        ComboBox {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 200
                            model: [qsTr("默认设备"), qsTr("扬声器"), qsTr("耳机")]
                            currentIndex: 0
                        }
                    }
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        Text {
                            text: qsTr("音质选择:")
                            font.pixelSize: themeManager.fontSizeBody
                            color: themeManager.textSecondary
                            Layout.preferredWidth: 100
                        }
                        
                        ComboBox {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 200
                            model: [qsTr("无损品质"), qsTr("高品质"), qsTr("标准品质"), qsTr("节省流量")]
                            currentIndex: 0
                        }
                    }
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        Text {
                            text: qsTr("淡入淡出:")
                            font.pixelSize: themeManager.fontSizeBody
                            color: themeManager.textSecondary
                            Layout.preferredWidth: 100
                        }
                        
                        Slider {
                            id: crossfadeSlider
                            Layout.fillWidth: true
                            Layout.preferredWidth: 200
                            from: 0
                            to: 12
                            stepSize: 1
                            value: 3
                        }
                        
                        Text {
                            text: crossfadeSlider.value + "s"
                            font.pixelSize: themeManager.fontSizeSmall
                            color: themeManager.textSecondary
                            Layout.preferredWidth: 30
                        }
                    }
                    
                    CheckBox {
                        text: qsTr("来电时暂停系统音效")
                        font.pixelSize: themeManager.fontSizeBody
                        checked: false
                    }
                }
            }
            
            CollapsiblePanel {
                id: eqPanel
                Layout.fillWidth: true
                panelTitle: qsTr("均衡器 (EQ)")
                expanded: false
                
                ColumnLayout {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    spacing: themeManager.spacingLarge
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        Text {
                            text: qsTr("预设:")
                            font.pixelSize: themeManager.fontSizeBody
                            color: themeManager.textSecondary
                        }
                        
                        ComboBox {
                            id: eqPresetCombo
                            Layout.fillWidth: true
                            Layout.preferredWidth: 200
                            model: [qsTr("平坦 Flat"), qsTr("古典 Classical"), qsTr("流行 Pop"),
                                   qsTr("摇滚 Rock"), qsTr("爵士 Jazz"), qsTr("电子 Electronic"),
                                   qsTr("人声 Vocal"), qsTr("低音增强 BassBoost"), 
                                   qsTr("高音增强 TrebleBoost"), qsTr("现场 Live")]
                            currentIndex: 0
                            
                            onActivated: applyEQPreset(index)
                        }
                        
                        Button {
                            text: qsTr("重置")
                            flat: true
                            implicitHeight: themeManager.buttonSizeTextH
                            onClicked: resetEQ()
                        }
                    }
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingSmall
                        
                        Repeater {
                            model: eqBandModel
                            
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: themeManager.spacingSmall
                                
                                Text {
                                    text: model.freq + "Hz"
                                    font.pixelSize: themeManager.fontSizeTiny
                                    color: themeManager.textMuted
                                    Layout.preferredWidth: 45
                                }
                                
                                Slider {
                                    id: bandSlider
                                    Layout.fillWidth: true
                                    from: -12
                                    to: 12
                                    stepSize: 0.5
                                    value: model.gain
                                    
                                    onValueChanged: {
                                        eqBandModel.setProperty(index, "gain", value)
                                        updateEQDisplay(index, value)
                                    }
                                }
                                
                                Text {
                                    text: (bandSlider.value >= 0 ? "+" : "") + bandSlider.value.toFixed(1) + " dB"
                                    font.pixelSize: themeManager.fontSizeTiny
                                    color: Math.abs(bandSlider.value) > 6 ? themeManager.accent : themeManager.textSecondary
                                    Layout.preferredWidth: 55
                                    horizontalAlignment: Text.AlignRight
                                }
                            }
                        }
                    }
                }
            }
            
            CollapsiblePanel {
                id: aiPanel
                Layout.fillWidth: true
                panelTitle: qsTr("AI 推荐设置")
                expanded: false
                
                ColumnLayout {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    spacing: themeManager.spacingMedium
                    
                    Text {
                        text: qsTr("算法权重调整")
                        font.pixelSize: themeManager.fontSizeBody
                        font.weight: Font.Medium
                        color: themeManager.textPrimary
                    }
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingSmall
                        
                        Text { text: "CF"; font.pixelSize: themeManager.fontSizeSmall; color: themeManager.textSecondary; Layout.preferredWidth: 30 }
                        Slider { id: cfWeight; from: 0; to: 100; value: 35; Layout.fillWidth: true }
                        Text { text: cfWeight.value + "%"; font.pixelSize: themeManager.fontSizeTiny; color: themeManager.textMuted; Layout.preferredWidth: 35 }
                    }
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingSmall
                        
                        Text { text: "CB"; font.pixelSize: themeManager.fontSizeSmall; color: themeManager.textSecondary; Layout.preferredWidth: 30 }
                        Slider { id: cbWeight; from: 0; to: 100; value: 35; Layout.fillWidth: true }
                        Text { text: cbWeight.value + "%"; font.pixelSize: themeManager.fontSizeTiny; color: themeManager.textMuted; Layout.preferredWidth: 35 }
                    }
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingSmall
                        
                        Text { text: "CTX"; font.pixelSize: themeManager.fontSizeSmall; color: themeManager.textSecondary; Layout.preferredWidth: 30 }
                        Slider { id: ctxWeight; from: 0; to: 100; value: 20; Layout.fillWidth: true }
                        Text { text: ctxWeight.value + "%"; font.pixelSize: themeManager.fontSizeTiny; color: themeManager.textMuted; Layout.preferredWidth: 35 }
                    }
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingSmall
                        
                        Text { text: "SR"; font.pixelSize: themeManager.fontSizeSmall; color: themeManager.textSecondary; Layout.preferredWidth: 30 }
                        Slider { id: srWeight; from: 0; to: 100; value: 10; Layout.fillWidth: true }
                        Text { text: srWeight.value + "%"; font.pixelSize: themeManager.fontSizeTiny; color: themeManager.textMuted; Layout.preferredWidth: 35 }
                    }
                    
                    Text {
                        text: qsTr("用户标签偏好")
                        font.pixelSize: themeManager.fontSizeBody
                        font.weight: Font.Medium
                        color: themeManager.textPrimary
                        Layout.topMargin: themeManager.spacingMedium
                    }
                    
                    Flow {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingSmall
                        
                        Repeater {
                            model: ["专注工作", "运动健身", "深夜放松", 
                                   "周末派对", "通勤路上", "睡前助眠"]
                            
                            Chip {
                                text: modelData
                                checked: index === 0
                                checkable: true
                            }
                        }
                    }
                }
            }
            
            CollapsiblePanel {
                id: dataPanel
                Layout.fillWidth: true
                panelTitle: qsTr("数据管理")
                expanded: false
                
                ColumnLayout {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    spacing: themeManager.spacingMedium
                    
                    Button {
                        text: qsTr("导入音乐文件夹...")
                        Layout.fillWidth: true
                        onClicked: {}
                    }
                    
                    Button {
                        text: qsTr("导出用户数据...")
                        Layout.fillWidth: true
                        onClicked: {}
                    }
                    
                    Button {
                        text: qsTr("清除缓存")
                        Layout.fillWidth: true
                        onClicked: clearCacheDialog.open()
                    }
                    
                    RowLayout {
                        Layout.fillWidth: true
                        
                        Text {
                            text: qsTr("数据库位置:")
                            font.pixelSize: themeManager.fontSizeBody
                            color: themeManager.textSecondary
                        }
                        
                        Text {
                            text: "data/melodymind.db"
                            font.pixelSize: themeManager.fontSizeSmall
                            color: themeManager.textMuted
                            elide: Text.ElideMiddle
                            Layout.fillWidth: true
                        }
                        
                        Button {
                            text: qsTr("浏览...")
                            flat: true
                            implicitHeight: themeManager.buttonSizeTextH
                        }
                    }
                }
            }
            
            CollapsiblePanel {
                id: aboutPanel
                Layout.fillWidth: true
                panelTitle: qsTr("关于")
                expanded: false
                
                ColumnLayout {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    spacing: themeManager.spacingMedium
                    
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        Text {
                            text: "🎵"
                            font.pixelSize: 48
                        }
                        
                        ColumnLayout {
                            Text {
                                text: "MelodyMind v2.0"
                                font.pixelSize: themeManager.fontSizeSection
                                font.weight: Font.DemiBold
                                color: themeManager.textPrimary
                            }
                            
                            Text {
                                text: qsTr("AI 智能音乐播放器")
                                font.pixelSize: themeManager.fontSizeBody
                                color: themeManager.textSecondary
                            }
                        }
                    }
                    
                    GridLayout {
                        columns: 2
                        Layout.fillWidth: true
                        rowSpacing: themeManager.spacingSmall
                        columnSpacing: themeManager.spacingLarge
                        
                        Text { text: qsTr("版本号:"); color: themeManager.textSecondary }
                        Text { text: "2.0.0 (Build 20260429)"; color: themeManager.textPrimary }
                        
                        Text { text: qsTr("Qt版本:"); color: themeManager.textSecondary }
                        Text { text: "6.7 LTS"; color: themeManager.textPrimary }
                        
                        Text { text: qsTr("编译器:"); color: themeManager.textSecondary }
                        Text { text: "MSVC 2022 (C++17)"; color: themeManager.textPrimary }
                        
                        Text { text: qsTr("架构:"); color: themeManager.textSecondary }
                        Text { text: "x64"; color: themeManager.textPrimary }
                    }
                    
                    Button {
                        text: qsTr("检查更新")
                        Layout.fillWidth: true
                        onClicked: {}
                    }
                    
                    Button {
                        text: qsTr("查看开源许可")
                        Layout.fillWidth: true
                        flat: true
                        onClicked: {}
                    }
                    
                    Text {
                        text: qsTr("© 2026 MelodyMind Team. All rights reserved.")
                        font.pixelSize: themeManager.fontSizeTiny
                        color: themeManager.textMuted
                        horizontalAlignment: Text.AlignHCenter
                        Layout.fillWidth: true
                        Layout.topMargin: themeManager.spacingMedium
                    }
                }
            }
            
            Item { Layout.fillHeight: true; Layout.preferredHeight: themeManager.spacingLarge }
        }
    }
    
    property var eqBandModel: ListModel {
        id: eqBandModel
        
        ListElement { freq: "32"; gain: 0 }
        ListElement { freq: "64"; gain: 0 }
        ListElement { freq: "125"; gain: 0 }
        ListElement { freq: "250"; gain: 0 }
        ListElement { freq: "500"; gain: 0 }
        ListElement { freq: "1K"; gain: 0 }
        ListElement { freq: "2K"; gain: 0 }
        ListElement { freq: "4K"; gain: 0 }
        ListElement { freq: "8K"; gain: 0 }
        ListElement { freq: "16K"; gain: 0 }
    }
    
    Dialog {
        id: clearCacheDialog
        title: qsTr("确认清除缓存?")
        modal: true
        standardButtons: Dialog.Yes | Dialog.No
        
        contentItem: Text {
            text: qsTr("确认要清除所有缓存数据吗？这将删除歌词缓存、推荐历史等，但不会影响音乐库和播放列表。")
            font.pixelSize: themeManager.fontSizeBody
            color: themeManager.textPrimary
            wrapMode: Text.Wrap
        }
        
        onAccepted: {
        }
    }
    
    function applyEQPreset(presetIndex) {
        var presets = [
            [0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
            [+1, +1, +0.5, +0.5, 0, 0, +0.5, +0.5, +1, +1],
            [+1, +2, +3, +3.5, +3, +1, -1, -1, 0, 0],
            [+4, +3, +1, 0, -1, -1, +1, +2, +3, +4],
            [+2, +1, 0, +1, +1.5, +1, +1, +2, +2.5, +2],
            [+3, +4, +3.5, +2, 0, -1, -1, 0, +2, +3],
            [0, 0, 0, 0, 0, +3, +4, +2, 0, 0],
            [+6, +5, +3, 0, -2, -2, -1, 0, +2, +4],
            [0, 0, 0, -2, -2, -1, +2, +5, +6, +7],
            [+2, +1, +1.5, +1.5, +1, +1, +1, +1.5, +2, +2]
        ]
        
        if (presetIndex < presets.length) {
            var gains = presets[presetIndex]
            for (var i = 0; i < 10; ++i) {
                eqBandModel.setProperty(i, "gain", gains[i])
            }
        }
    }
    
    function resetEQ() {
        for (var i = 0; i < 10; ++i) {
            eqBandModel.setProperty(i, "gain", 0)
        }
        eqPresetCombo.currentIndex = 0
    }
    
    function updateEQDisplay(bandIndex, gainValue) {
    }

    Component.onCompleted: {
    }
}
