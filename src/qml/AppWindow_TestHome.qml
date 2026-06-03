import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "theme"
import "components"  // 测试组件

ApplicationWindow {
    visible: true
    width: 1280
    height: 900
    title: "MelodyMind v4.0 - Test With HomePage"
    
    color: themeManager.backgroundColor
    
    // ========== Theme Manager ==========
    ThemeManager { id: themeManager }
    
    RowLayout {
        anchors.fill: parent
        
        // 左侧导航栏（简化）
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
                
                Text { text: "🏠 首页"; font.pixelSize: 14; color: themeManager.accent }
                Text { text: "📚 音乐库"; font.pixelSize: 14; color: themeManager.textSecondary }
                Text { text: "⚙️ 设置"; font.pixelSize: 14; color: themeManager.textSecondary }
                
                Item { Layout.fillHeight: true }
            }
        }
        
        // 主内容区域：加载 HomePage
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: themeManager.backgroundColor
            
            Loader {
                id: pageLoader
                anchors.fill: parent
                source: "qrc:/qml/pages/HomePage.qml"
                
                onLoaded: {
                    console.log("[TEST-HOMEPAGE] ✅ HomePage loaded successfully!")
                }
                
                onStatusChanged: {
                    if (status === Loader.Error) {
                        console.log("[TEST-HOMEPAGE] ❌ Error loading HomePage:")
                        console.log(source)
                        console.log(errorString())
                    }
                }
            }
            
            // 错误提示（如果HomePage加载失败）
            Text {
                visible: pageLoader.status === Loader.Error
                anchors.centerIn: parent
                text: "❌ HomePage 加载失败！\n\n错误信息:\n" + (pageLoader.errorString() || "未知错误")
                font.pixelSize: 16
                color: "#ff4757"
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
            }
        }
    }
    
    Component.onCompleted: {
        console.log("[TEST-HOMEPAGE] AppWindow initialized, loading HomePage...")
    }
}
