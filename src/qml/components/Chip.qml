import QtQuick 2.12
import QtQuick.Controls 2.12
import "../theme"

Rectangle {
    id: chip
    
    property string text: ""
    property bool checked: false
    property bool checkable: false
    property bool selected: false
    
    width: chipText.implicitWidth + 24
    height: 28
    radius: 14
    
    color: {
        if (selected || (checkable && checked)) return themeManager.accent
        if (chipMouse.containsMouse) return themeManager.backgroundTertiary
        return themeManager.backgroundSecondary
    }
    
    border.color: selected || (checkable && checked) ? themeManager.accent : themeManager.dividerColor
    border.width: 1
    
    Behavior on color { ColorAnimation { duration: 150 } }
    
    Text {
        id: chipText
        anchors.centerIn: parent
        text: chip.text
        font.pixelSize: 12
        color: selected || (checkable && checked) ? themeManager.textInverse : themeManager.textPrimary
    }
    
    MouseArea {
        id: chipMouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        
        onClicked: {
            if (chip.checkable) {
                chip.checked = !chip.checked
            }
            chip.selected = !chip.selected
            }
    }
}
