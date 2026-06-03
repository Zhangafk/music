import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.12

Rectangle {
    id: equalizerPanel
    color: themeManager.cardBg
    radius: themeManager.radiusCard
    border.color: themeManager.borderColor
    border.width: 1
    
    property bool isEnabled: qmlBridge.equalizerEnabled
    
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 16
        
        RowLayout {
            Layout.fillWidth: true
            
            Text {
                text: "🎚️ 音频均衡器"
                font.pixelSize: 18
                font.weight: Font.Bold
                color: themeManager.textPrimary
            }
            
            Item { Layout.fillWidth: true }
            
            Switch {
                id: eqSwitch
                checked: equalizerPanel.isEnabled
                onCheckedChanged: qmlBridge.setEqualizerEnabled(checked)
            }
        }
        
        RowLayout {
            Layout.fillWidth: true
            
            Text {
                text: "预设:"
                font.pixelSize: 14
                color: themeManager.textSecondary
                Layout.preferredWidth: 50
            }
            
            ComboBox {
                id: presetCombo
                model: ["Flat", "Classical", "Pop", "Rock", "Jazz", 
                        "Electronic", "Vocal", "BassBoost", "TrebleBoost", "Live"]
                Layout.preferredWidth: 150
                Layout.preferredHeight: 36
                
                onActivated: {
                    qmlBridge.applyEqualizerPreset(currentText)
                }
            }
            
            Button {
                text: "重置"
                Layout.preferredHeight: 36
                onClicked: qmlBridge.resetEqualizer()
                
                background: Rectangle {
                    radius: 6
                    color: parent.hovered ? themeManager.surfaceColor : "transparent"
                    border.color: themeManager.borderColor
                }
                
                contentItem: Text {
                    text: parent.text
                    font.pixelSize: 13
                    color: themeManager.textPrimary
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
        
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 220
            radius: 8
            color: themeManager.surfaceColor
            
            GridLayout {
                anchors.fill: parent
                anchors.margins: 16
                columns: 10
                columnSpacing: 8
                rowSpacing: 12
                
                Repeater {
                    model: qmlBridge.equalizerBands
                    
                    ColumnLayout {
                        spacing: 6
                        
                        Text {
                            text: Math.round(modelData.gain) + " dB"
                            font.pixelSize: 11
                            font.family: "Consolas"
                            color: modelData.gain > 0 ? "#4caf50" : 
                                  modelData.gain < 0 ? "#f44336" : themeManager.textMuted
                            Layout.alignment: Qt.AlignHCenter
                            horizontalAlignment: Text.AlignHCenter
                        }
                        
                        Slider {
                            id: bandSlider
                            from: -12
                            to: 12
                            value: modelData.gain
                            orientation: Qt.Vertical
                            Layout.preferredHeight: 130
                            Layout.preferredWidth: 30
                            
                            background: Rectangle {
                                x: bandSlider.leftPadding
                                y: bandSlider.topPadding + bandSlider.availableHeight / 2 - height / 2
                                implicitWidth: 6
                                implicitHeight: bandSlider.availableHeight
                                radius: 3
                                color: themeManager.borderColor
                                
                                Rectangle {
                                    width: parent.width
                                    height: bandSlider.visualPosition * parent.height
                                    radius: 3
                                    color: themeManager.accent
                                }
                            }
                            
                            handle: Rectangle {
                                x: -6
                                y: bandSlider.topPadding + bandSlider.visualPosition * (bandSlider.availableHeight - 16)
                                width: 18
                                height: 18
                                radius: 9
                                color: bandSlider.pressed ? themeManager.accent : 
                                              bandSlider.hovered ? themeManager.surfaceColor : "white"
                                border.color: themeManager.accent
                                border.width: 2
                                
                                Behavior on y {
                                    NumberAnimation { duration: 100 }
                                }
                            }
                            
                            onValueChanged: {
                                if (pressed) {
                                    qmlBridge.setEqualizerBandGain(modelData.index, value)
                                }
                            }
                        }
                        
                        Text {
                            text: modelData.frequency >= 1000 ? 
                                  (modelData.frequency / 1000) + "k" : 
                                  String(modelData.frequency)
                            font.pixelSize: 11
                            color: themeManager.textMuted
                            Layout.alignment: Qt.AlignHCenter
                        }
                    }
                }
            }
        }
        
        Text {
            Layout.fillWidth: true
            text: "💡 提示：拖动调节各频段增益 (-12 ~ +12 dB) | 使用预设快速切换"
            font.pixelSize: 12
            color: themeManager.textMuted
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
    }
}
