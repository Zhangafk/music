import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

Item {
    id: collapsiblePanel
    
    property string panelTitle: "Panel"
    property bool expanded: true
    default property alias content: contentContainer.data
    
    implicitWidth: parent ? parent.width : 400
    implicitHeight: panelColumn.implicitHeight
    
    Layout.fillWidth: true
    
    ColumnLayout {
        id: panelColumn
        anchors.fill: parent
        spacing: 0
        
        // Panel Header (Clickable)
        Rectangle {
            id: headerRect
            Layout.fillWidth: true
            Layout.preferredHeight: 48
            radius: themeManager.radiusSmall
            color: themeManager.surfaceColor
            
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: themeManager.spacingMedium
                anchors.rightMargin: themeManager.spacingMedium
                spacing: themeManager.spacingSmall
                
                Text {
                    text: panelTitle
                    font.pixelSize: themeManager.fontSizeBody
                    font.weight: Font.DemiBold
                    color: themeManager.textPrimary
                    Layout.fillWidth: true
                }
                
                Text {
                    text: expanded ? "▼" : "▶"
                    font.pixelSize: themeManager.fontSizeSmall
                    color: themeManager.textSecondary
                    Layout.alignment: Qt.AlignVCenter
                }
            }
            
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                
                onClicked: {
                    expanded = !expanded
                }
            }
            
            // Hover effect
            ColorAnimation on color {
                running: headerArea.containsMouse
                to: themeManager.cardBg
                duration: 150
            }
            
            ColorAnimation on color {
                running: !headerArea.containsMouse
                to: themeManager.surfaceColor
                duration: 150
            }
            
            id: headerArea
            hoverEnabled: true
        }
        
        // Panel Content (Collapsible)
        Item {
            id: contentWrapper
            Layout.fillWidth: true
            Layout.preferredHeight: expanded ? contentContainer.implicitHeight + themeManager.spacingMedium * 2 : 0
            clip: true
            
            Behavior on Layout.preferredHeight {
                NumberAnimation {
                    duration: 250
                    easing.type: Easing.InOutQuad
                }
            }
            
            Rectangle {
                id: contentContainer
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: themeManager.spacingMedium
                implicitWidth: parent.width - themeManager.spacingMedium * 2
                color: "transparent"
                radius: themeManager.radiusSmall
            }
        }
        
        // Separator line
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: themeManager.borderColor
            visible: !expanded
        }
    }
}
