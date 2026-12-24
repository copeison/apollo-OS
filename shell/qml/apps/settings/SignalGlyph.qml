import QtQuick

import "../../style"
import "../../components"

// Wi-Fi signal strength (0..100) as the wifi glyph with its lit arcs, and a lock when secured.
Item {
    id: signal
    property int strength: 0
    property bool secured: false
    implicitWidth: 26
    implicitHeight: 26

    Glyph {
        anchors.fill: parent
        name: "wifi"
        color: Theme.foreground
        opacity: 0.25
    }
    Glyph {
        anchors.fill: parent
        name: signal.strength >= 70 ? "wifi" : signal.strength >= 45 ? "wifi2"
            : signal.strength >= 20 ? "wifi1" : "wifi0"
        color: Theme.foreground
    }
    Glyph {
        visible: signal.secured
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: -4
        width: 12
        height: 12
        name: "lock"
        stroke: 2
        filled: true
        color: Theme.foreground
    }
}
