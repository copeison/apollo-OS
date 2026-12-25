import QtQuick

import "../../style"
import "../../components"

// A Windows Phone app bar button: a glyph in a circle with its label under it.
Item {
    id: button
    property string glyph: ""
    property string label: ""
    signal clicked()

    width: 64
    height: 56
    opacity: enabled ? 1 : 0.4

    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 5
        width: 32
        height: 32
        radius: 16
        color: area.pressed ? Theme.foreground : "transparent"
        border.width: 1.5
        border.color: Theme.foreground
        Glyph {
            anchors.centerIn: parent
            width: 18
            height: 18
            name: button.glyph
            stroke: button.glyph === "more" ? 2.6 : 1.6
            color: area.pressed ? Theme.background : Theme.foreground
        }
    }
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 3
        text: button.label
        color: Theme.foreground
        font.family: Theme.fontRegular
        font.pixelSize: 10
    }
    MouseArea {
        id: area
        anchors.fill: parent
        onClicked: button.clicked()
    }
}
