import QtQuick
import Ginna.Shell

import "../style"

// Windows 10 Mobile "slide down to power off": a black curtain hangs from the top with the hint
// at its bottom edge; pulled more than halfway down it falls, says goodbye and powers off. Let go
// earlier and it springs back; a tap below it, a short press of the power key or 10 s untouched
// put it away.
Item {
    id: overlay
    readonly property bool shown: visible
    // the curtain's bottom edge rests this far down
    readonly property real rest: 150
    property bool leaving: false
    property string error: ""

    visible: false

    function show() {
        if (visible)
            return
        leaving = false
        error = ""
        curtain.y = -height
        visible = true
        settle.to = rest - height
        settle.restart()
        idle.restart()
    }
    function hide() {
        if (!visible || leaving)
            return
        idle.stop()
        away.restart()
    }

    Connections {
        target: Power
        function onFailed(message) {
            if (!overlay.leaving)
                return
            overlay.error = "Couldn't power off: " + message
            failedHide.restart()
        }
    }

    // the screen behind, dimmed; a tap there puts the curtain away
    Rectangle {
        anchors.fill: parent
        color: "black"
        opacity: overlay.leaving ? 1 : 0.6 * Math.min(1, (curtain.y + overlay.height) / overlay.rest)
        MouseArea {
            anchors.fill: parent
            enabled: !overlay.leaving
            onClicked: overlay.hide()
        }
    }

    Rectangle {
        id: curtain
        width: parent.width
        height: parent.height
        color: "black"

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 26
            spacing: 10
            visible: !overlay.leaving
            Glyph {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 28
                height: 28
                name: "arrow"
                rotation: 90
                stroke: 2
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "slide down to power off"
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: Theme.fontTitle
            }
        }

        MouseArea {
            anchors.fill: parent
            enabled: !overlay.leaving
            property real grabY: 0
            property real startY: 0
            onPressed: (mouse) => {
                settle.stop()
                idle.stop()
                grabY = mapToItem(overlay, 0, mouse.y).y
                startY = curtain.y
            }
            onPositionChanged: (mouse) => {
                const y = mapToItem(overlay, 0, mouse.y).y
                curtain.y = Math.max(overlay.rest - overlay.height,
                                     Math.min(0, startY + y - grabY))
            }
            onReleased: {
                if (curtain.y > -overlay.height / 2) {
                    overlay.leaving = true
                    fall.restart()
                } else {
                    settle.to = overlay.rest - overlay.height
                    settle.restart()
                    idle.restart()
                }
            }
        }
    }

    Text {
        anchors.centerIn: parent
        visible: overlay.leaving
        width: parent.width - 2 * Theme.pageMargin
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: overlay.error.length ? overlay.error : "goodbye"
        color: Theme.foreground
        font.family: Theme.fontLight
        font.pixelSize: overlay.error.length ? Theme.fontBody : Theme.fontHeader
    }

    NumberAnimation {
        id: settle
        target: curtain
        property: "y"
        duration: Theme.durationNormal
        easing.type: Easing.OutCubic
    }
    SequentialAnimation {
        id: fall
        NumberAnimation { target: curtain; property: "y"; to: 0; duration: 180; easing.type: Easing.InQuad }
        PauseAnimation { duration: 900 }
        ScriptAction { script: Power.powerOff() }
    }
    SequentialAnimation {
        id: away
        NumberAnimation { target: curtain; property: "y"; to: -overlay.height; duration: Theme.durationNormal; easing.type: Easing.InCubic }
        ScriptAction { script: overlay.visible = false }
    }
    Timer {
        id: idle
        interval: 10000
        onTriggered: overlay.hide()
    }
    Timer {
        id: failedHide
        interval: 4000
        onTriggered: {
            overlay.leaving = false
            overlay.hide()
        }
    }
}
