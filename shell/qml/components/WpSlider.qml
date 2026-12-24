import QtQuick

import "../style"

// A Windows Phone slider: a thin track, the accent part up to the value and a small upright thumb.
// Drag or tap anywhere on it; value is 0..1. moved() is emitted while the user changes it.
Item {
    id: slider
    property real value: 0
    signal moved(real value)

    implicitHeight: 40

    function setFrom(x) {
        const v = Math.max(0, Math.min(1, x / width))
        value = v
        moved(v)
    }

    Rectangle {
        id: track
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 4
        color: Theme.keyLetter
    }
    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        width: slider.value * parent.width
        height: 4
        color: Theme.accent
    }
    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        x: slider.value * (parent.width - width)
        width: 8
        height: 24
        color: area.pressed ? Theme.foreground : Theme.accent
    }
    MouseArea {
        id: area
        anchors.fill: parent
        anchors.margins: -8
        preventStealing: true
        onPressed: (mouse) => slider.setFrom(mouse.x - 8)
        onPositionChanged: (mouse) => slider.setFrom(mouse.x - 8)
    }
}
