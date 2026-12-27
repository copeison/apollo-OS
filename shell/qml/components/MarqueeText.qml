import QtQuick
import Ginna.Shell

import "../style"

// One line of text that scrolls when it does not fit: it waits, slides left until its end shows,
// waits, and starts over (a new text starts from the beginning). Fits: it stays still.
Item {
    id: marquee
    property alias text: label.text
    property alias color: label.color
    property alias font: label.font
    property int pause: 2000         // ms still at each end
    property real speed: 40          // px per second

    implicitHeight: label.implicitHeight
    clip: true

    readonly property real overflow: Math.max(0, label.implicitWidth - width)

    Text {
        id: label
        x: 0
        color: Theme.foreground
    }

    SequentialAnimation {
        id: scroll
        loops: Animation.Infinite
        PropertyAction { target: label; property: "x"; value: 0 }
        PauseAnimation { duration: marquee.pause }
        NumberAnimation {
            target: label
            property: "x"
            to: -marquee.overflow
            duration: Math.max(1, marquee.overflow / marquee.speed * 1000)
            easing.type: Easing.InOutSine
        }
        PauseAnimation { duration: marquee.pause }
    }

    // started and stopped here only (a running: binding would break on the first restart);
    // not while the screen is off: each step would draw a frame that cannot be shown
    onTextChanged: restart()
    onOverflowChanged: restart()
    onVisibleChanged: restart()
    Connections {
        target: Display
        function onOnChanged() { marquee.restart() }
    }
    Component.onCompleted: restart()
    function restart() {
        scroll.stop()
        label.x = 0
        if (overflow > 0 && visible && Display.on)
            scroll.start()
    }
}
