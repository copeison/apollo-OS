import QtQuick
import Ginna.Shell

import "../style"

// The Windows 10 Mobile volume band: drops down from the top when a volume key is pressed, with
// the mute button, what is playing the sound and a slider with the level. Hides itself a few
// seconds after the last key press or touch.
Item {
    id: overlay
    readonly property bool shown: state === "shown"
    height: band.height

    function show() {
        state = "shown"
        hideTimer.restart()
    }
    function hide() { state = "" }

    Connections {
        target: Display
        function onOnChanged() {
            if (!Display.on)
                overlay.hide()
        }
    }

    // keys and touches keep it up
    Timer {
        id: hideTimer
        interval: Theme.volumeOverlayTime
        onTriggered: overlay.hide()
    }

    Rectangle {
        id: band
        width: parent.width
        height: column.height + 2 * Theme.pageMargin
        y: overlay.shown ? 0 : -height - 4
        color: Theme.toastBackground
        visible: y > -height - 4
        Behavior on y { NumberAnimation { duration: Theme.durationFast; easing.type: Theme.easing } }

        // swallow touches, and keep the band up while it is touched
        MouseArea {
            anchors.fill: parent
            onPressed: hideTimer.restart()
        }

        Column {
            id: column
            x: Theme.pageMargin
            y: Theme.pageMargin
            width: parent.width - 2 * Theme.pageMargin
            spacing: 4

            Text {
                text: Volume.output === "headphones" ? "headphones volume"
                    : Volume.output === "earpiece" ? "earpiece volume"
                    : Volume.output === "bluetooth" ? "bluetooth volume"
                    : "media + apps volume"
                color: Theme.foreground
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontCaption + 1
            }
            Row {
                width: parent.width
                spacing: 12

                // mute: an outlined round button, filled while muted
                Rectangle {
                    id: muteButton
                    anchors.verticalCenter: parent.verticalCenter
                    width: 40
                    height: 40
                    radius: 20
                    color: Volume.muted ? Theme.foreground : (muteArea.pressed ? Theme.accent : "transparent")
                    border.width: Volume.muted ? 0 : 2
                    border.color: Theme.foreground
                    Glyph {
                        anchors.centerIn: parent
                        width: 22
                        height: 22
                        name: Volume.muted ? "mute"
                            : Volume.output === "headphones" || Volume.output === "bluetooth"
                                ? "headphones" : "volume"
                        color: Volume.muted ? Theme.background : Theme.foreground
                    }
                    MouseArea {
                        id: muteArea
                        anchors.fill: parent
                        anchors.margins: -6
                        onClicked: {
                            Volume.muted = !Volume.muted
                            hideTimer.restart()
                        }
                    }
                }
                WpSlider {
                    id: slider
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - muteButton.width - level.width - 2 * parent.spacing
                    value: Volume.level / 100
                    opacity: Volume.muted ? 0.5 : 1
                    onMoved: (v) => {
                        Volume.level = Math.round(v * 100)
                        hideTimer.restart()
                    }
                }
                Text {
                    id: level
                    anchors.verticalCenter: parent.verticalCenter
                    width: 34
                    horizontalAlignment: Text.AlignRight
                    text: Volume.level
                    color: Theme.foreground
                    font.family: Theme.fontSemilight
                    font.pixelSize: Theme.fontTitle - 4
                }
            }
        }
    }
}
