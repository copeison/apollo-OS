import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// The song playing, at the bottom of the app: its picture, title and artist, play/pause and
// next; a tap opens Now Playing. A thin bar along the top shows how far in it is.
Rectangle {
    id: bar
    signal open()
    // where the song is (ms): the app's, which holds still while it cannot be seen
    property real position: 0

    height: MusicPlayer.hasSong ? 56 : 0
    visible: height > 0
    color: Theme.chrome

    Rectangle {
        anchors.top: parent.top
        height: 2
        width: MusicPlayer.duration > 0 ? parent.width * bar.position / MusicPlayer.duration : 0
        color: Theme.accent
    }

    MouseArea {
        anchors.fill: parent
        onClicked: bar.open()
    }

    AlbumArt {
        id: art
        x: 6
        anchors.verticalCenter: parent.verticalCenter
        width: 44
        height: 44
        source: MusicPlayer.current.art || ""
    }
    Column {
        anchors.left: art.right
        anchors.leftMargin: 10
        anchors.right: buttons.left
        anchors.verticalCenter: parent.verticalCenter
        MarqueeText {
            width: parent.width
            text: MusicPlayer.current.title || ""
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
        Text {
            width: parent.width
            text: MusicPlayer.buffering ? "loading..." : (MusicPlayer.error || MusicPlayer.current.artist || "")
            elide: Text.ElideRight
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
        }
    }
    Row {
        id: buttons
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        Repeater {
            model: [
                { glyph: MusicPlayer.playing ? "pause" : "play", action: () => MusicPlayer.toggle() },
                { glyph: "next", action: () => MusicPlayer.next() },
            ]
            Item {
                required property var modelData
                width: 48
                height: 56
                Glyph {
                    anchors.centerIn: parent
                    width: 22
                    height: 22
                    name: parent.modelData.glyph
                    filled: parent.modelData.glyph === "play" || parent.modelData.glyph === "next"
                    stroke: 1.8
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: parent.modelData.action()
                }
            }
        }
    }
}
