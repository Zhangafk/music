import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "theme"  // 测试 ThemeManager

ApplicationWindow {
    visible: true
    width: 1280
    height: 900
    title: "MelodyMind v4.0 - Test With Theme"
    
    // 使用 ThemeManager
    color: themeManager.backgroundColor
    
    RowLayout {
        anchors.fill: parent
        
        // 左侧导航栏
        Rectangle {
            Layout.preferredWidth: 200
            Layout.fillHeight: true
            color: themeManager.surfaceColor
            
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12
                
                Text {
                    text: "🎵 MelodyMind"
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                    color: themeManager.textPrimary
                    Layout.bottomMargin: 24
                }
                
                Repeater {
                    model: ["🏠 首页", "📚 音乐库", "⚙️ 设置"]
                    
                    Text {
                        text: modelData
                        font.pixelSize: 14
                        color: themeManager.textSecondary
                    }
                }
                
                Item { Layout.fillHeight: true }
            }
        }
        
        // 主内容区域
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: themeManager.backgroundColor
            
            Text {
                anchors.centerIn: parent
                text: "✅ ThemeManager 加载成功！\n\n主题颜色正常工作。\n\n下一步：测试完整组件..."
                font.pixelSize: 18
                color: themeManager.textPrimary
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }
    
    Component.onCompleted: {
        console.log("[TEST-THEME] ✅ AppWindow with ThemeManager loaded!")
        console.log("[TEST-THEME] Background:", themeManager.backgroundColor)
        console.log("[TEST-THEME] Primary:", themeManager.primaryColor)
    }
}
