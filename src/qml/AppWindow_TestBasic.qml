import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12

ApplicationWindow {
    visible: true
    width: 1280
    height: 900
    title: "MelodyMind v4.0 - Test Version"
    color: "#1a1a2e"
    
    // ========== 测试1: 基础布局 ==========
    
    RowLayout {
        anchors.fill: parent
        
        // 左侧导航栏（简化版）
        Rectangle {
            Layout.preferredWidth: 200
            Layout.fillHeight: true
            color: "#0d0d20"
            
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12
                
                Text {
                    text: "🎵 MelodyMind"
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                    color: "#ececef"
                    Layout.bottomMargin: 24
                }
                
                Text {
                    text: "🏠 首页"
                    font.pixelSize: 14
                    color: "#9999b3"
                }
                
                Text {
                    text: "📚 音乐库"
                    font.pixelSize: 14
                    color: "#9999b3"
                }
                
                Text {
                    text: "⚙️ 设置"
                    font.pixelSize: 14
                    color: "#9999b3"
                }
                
                Item { Layout.fillHeight: true }
            }
        }
        
        // 主内容区域（简化版）
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#1a1a2e"
            
            Text {
                anchors.centerIn: parent
                text: "✅ AppWindow 基础结构加载成功！\n\n左侧导航 + 主区域正常工作。\n\n下一步：测试完整组件..."
                font.pixelSize: 18
                color: "#ececef"
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }
    
    Component.onCompleted: {
        console.log("[TEST] ✅ AppWindow basic structure loaded!")
    }
}
