import QtQuick

import "../style"

// A Windows 10 Mobile button: a white outline with the label; filled with the accent while pressed.
Rectangle {
    id: button
    property string text: ""
    signal clicked()

    implicitWidth: Math.max(96, label.implicitWidth + 28)
    implicitHeight: 34
    color: area.pressed ? Theme.accent : "transparent"
    border.width: area.pressed ? 0 : 2
    border.color: Theme.foreground
    opacity: enabled ? 1 : 0.4

    Text {
        id: label
        anchors.centerIn: parent
        text: button.text
        color: Theme.foreground
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    MouseArea {
        id: area
        anchors.fill: parent
        onClicked: button.clicked()
    }
}
