import QtQuick

import "../style"

// A Windows Phone check box: a square (the accent with a tick when checked) and its label.
// toggled(checked) when tapped.
Item {
    id: box
    property string label: ""
    property bool checked: false
    signal toggled(bool checked)

    width: parent ? parent.width : 0
    height: Math.max(40, text.height + 12)
    opacity: enabled ? 1 : 0.4

    Rectangle {
        id: square
        anchors.verticalCenter: parent.verticalCenter
        width: 24
        height: 24
        color: box.checked ? Theme.accent : "transparent"
        border.width: box.checked ? 0 : 2
        border.color: Theme.foreground
        Glyph {
            anchors.centerIn: parent
            width: 18
            height: 18
            name: "check"
            stroke: 2.2
            visible: box.checked
        }
    }
    Text {
        id: text
        anchors.left: square.right
        anchors.leftMargin: 12
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        text: box.label
        wrapMode: Text.WordWrap
        color: Theme.foreground
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    MouseArea {
        anchors.fill: parent
        onClicked: {
            box.checked = !box.checked
            box.toggled(box.checked)
        }
    }
}
