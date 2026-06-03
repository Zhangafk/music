import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../theme"

RowLayout {
    id: searchBar
    
    property alias text: textField.text
    property string placeholderText: "搜索..."
    property int debounceDelay: 300
    
    signal searchTriggered(string query)
    signal searchCleared()
    
    spacing: themeManager.spacingSmall
    
    TextField {
        id: textField
        Layout.fillWidth: true
        implicitHeight: themeManager.inputHeight
        placeholderText: searchBar.placeholderText
        font.pixelSize: themeManager.fontSizeBody
        
        background: Rectangle {
            radius: themeManager.radiusButton
            color: textField.activeFocus ? themeManager.backgroundPrimary : themeManager.surfaceColor
            
            border.color: textField.activeFocus 
                             ? themeManager.accent 
                             : "transparent"
            border.width: 1
            
            Behavior on color {
                ColorAnimation { duration: 150 }
            }
            
            Behavior on border.color {
                ColorAnimation { duration: 150 }
            }
        }
        
        color: themeManager.textPrimary
        selectByMouse: true
        
        leftPadding: themeManager.paddingNormal
        rightPadding: clearButton.width + themeManager.paddingSmall + 8
        
        Timer {
            id: debounceTimer
            interval: searchBar.debounceDelay
            onTriggered: {
                if (textField.text.trim().length > 0) {
                    searchBar.searchTriggered(textField.text.trim())
                }
            }
        }
        
        onTextChanged: {
            debounceTimer.restart()
        }
        
        onAccepted: {
            if (text.trim().length > 0) {
                searchBar.searchTriggered(text.trim())
            }
        }
    }
    
    Button {
        id: clearButton
        implicitWidth: themeManager.buttonSizeIcon
        implicitHeight: themeManager.buttonSizeIcon
        text: "✕"
        flat: true
        visible: textField.text.length > 0
        font.pixelSize: themeManager.fontSizeSmall
        
        contentItem: Text {
            text: parent.text
            font.pixelSize: parent.font.pixelSize
            color: themeManager.textSecondary
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        
        onClicked: {
            textField.clear()
            searchBar.searchCleared()
            textField.forceActiveFocus()
        }
    }
    
    Text {
        text: "🔍"
        font.pixelSize: themeManager.fontSizeBody
        color: themeManager.textMuted
        
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                if (textField.text.trim().length > 0) {
                    searchBar.searchTriggered(textField.text.trim())
                }
                textField.forceActiveFocus()
            }
        }
    }
}
