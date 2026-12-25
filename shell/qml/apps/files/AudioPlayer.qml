import QtQuick
import QtMultimedia

import "../../style"
import "../../components"

// Plays a sound file: its name, play/pause and where it is, in a box at the bottom.
Item {
    id: player
    visible: false
    property string name: ""

    function open(path, name) {
        player.name = name
        media.source = "file://" + path
        visible = true
        media.play()
    }
    function close() {
        media.stop()
        media.source = ""
        visible = false
    }

    MediaPlayer {
        id: media
        audioOutput: AudioOutput {}
    }

    MouseArea {
        anchors.fill: parent
        onClicked: player.close()
        Rectangle {
            anchors.fill: parent
            color: "#99000000"
        }
    }
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 150
        color: Theme.chrome
        MouseArea { anchors.fill: parent }
        Text {
            x: Theme.pageMargin
            y: 14
            width: parent.width - 2 * Theme.pageMargin
            text: player.name
            elide: Text.ElideMiddle
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody + 2
        }
        Rectangle {
            id: track
            x: Theme.pageMargin
            y: 52
            width: parent.width - 2 * Theme.pageMargin
            height: 4
            color: Theme.keyLetter
            Rectangle {
                height: parent.height
                width: media.duration > 0 ? parent.width * media.position / media.duration : 0
                color: Theme.accent
            }
            MouseArea {
                anchors.fill: parent
                anchors.margins: -12
                onClicked: (mouse) => {
                    if (media.seekable && media.duration > 0)
                        media.position = media.duration * Math.max(0, Math.min(1, (mouse.x - 12) / track.width))
                }
            }
        }
        Text {
            anchors.right: track.right
            anchors.top: track.bottom
            anchors.topMargin: 4
            function time(ms) {
                const s = Math.floor(ms / 1000)
                return Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0")
            }
            text: time(media.position) + " / " + time(media.duration)
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 14
            width: 48
            height: 48
            radius: 24
            color: playArea.pressed ? Theme.accent : "transparent"
            border.width: 2
            border.color: Theme.foreground
            Glyph {
                anchors.centerIn: parent
                anchors.horizontalCenterOffset: media.playbackState === MediaPlayer.PlayingState ? 0 : 2
                width: 22
                height: 22
                name: media.playbackState === MediaPlayer.PlayingState ? "pause" : "play"
                filled: name === "play"
                stroke: 2.2
            }
            MouseArea {
                id: playArea
                anchors.fill: parent
                onClicked: media.playbackState === MediaPlayer.PlayingState ? media.pause() : media.play()
            }
        }
    }
}
