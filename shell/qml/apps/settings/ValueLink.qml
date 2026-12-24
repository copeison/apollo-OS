import QtQuick

import "../../style"

// A setting shown as its label and current value; tapping opens the page that changes it.
Item {
    id: link
    property string label: ""
    property string value: ""
    signal clicked()

    width: parent ? parent.width : 0
    height: 52
    opacity: enabled ? 1 : 0.4

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: -Theme.pageMargin
        anchors.rightMargin: -Theme.pageMargin
        color: Theme.pressed
        visible: area.pressed
    }
    Column {
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        Text {
            text: link.label
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
        Text {
            width: parent.width
            elide: Text.ElideRight
            text: link.value
            color: Theme.accent
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
    }
    MouseArea {
        id: area
        anchors.fill: parent
        onClicked: link.clicked()
    }
}
