import QtQuick

import "../style"

// A quick action tile in the action center: a glyph and a label, filled with the accent while
// on. Tap toggles (the owner changes `on`).
Rectangle {
    id: action
    property string glyph: ""
    property string label: ""
    property bool on: false
    signal toggled()

    color: on ? Theme.accent : Theme.toastBackground
    opacity: enabled ? 1 : 0.4

    Glyph {
        x: 8
        y: 8
        width: 20
        height: 20
        name: action.glyph
        stroke: 1.8
    }
    Text {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 8
        elide: Text.ElideRight
        text: action.label
        color: Theme.foreground
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontCaption
    }
    Rectangle {
        anchors.fill: parent
        color: Theme.pressed
        visible: tap.pressed
    }
    TapHandler {
        id: tap
        onTapped: action.toggled()
    }
}
