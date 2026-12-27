import QtQuick
import Ginna.Shell

import "../style"

// What the Music app is playing, with previous / play-pause / next: on the lock screen and in the
// action center. Only there while a song is loaded. tapped(): the song's text was tapped.
Item {
    id: controls
    property bool showArt: true
    signal tapped()

    visible: MusicPlayer.hasSong
    implicitHeight: visible ? 64 : 0

    Rectangle {
        id: art
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        width: controls.showArt ? 52 : 0
        height: 52
        visible: controls.showArt
        color: Theme.accent
        clip: true
        Glyph {
            anchors.centerIn: parent
            width: 22
            height: 22
            name: "music"
            visible: picture.status !== Image.Ready
        }
        Image {
            id: picture
            anchors.fill: parent
            source: MusicPlayer.current.art || ""
            sourceSize: Qt.size(104, 104)
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
        }
    }

    Column {
        anchors.left: art.right
        anchors.leftMargin: controls.showArt ? 12 : 0
        anchors.right: buttons.left
        anchors.rightMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        MarqueeText {
            width: parent.width
            text: MusicPlayer.current.title || ""
            color: Theme.foreground
            font.family: Theme.fontSemilight
            font.pixelSize: Theme.fontBody + 2
        }
        Text {
            width: parent.width
            text: MusicPlayer.current.artist || ""
            visible: text !== ""
            elide: Text.ElideRight
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
        }
        TapHandler { onTapped: controls.tapped() }
    }

    Row {
        id: buttons
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        Repeater {
            model: [
                { glyph: "previous", action: () => MusicPlayer.previous() },
                { glyph: MusicPlayer.playing ? "pause" : "play", action: () => MusicPlayer.toggle() },
                { glyph: "next", action: () => MusicPlayer.next() },
            ]
            Item {
                required property var modelData
                width: 44
                height: 52
                Rectangle {
                    anchors.centerIn: parent
                    width: 40
                    height: 40
                    radius: 20
                    color: area.pressed ? Theme.pressed : "transparent"
                }
                Glyph {
                    anchors.centerIn: parent
                    width: 22
                    height: 22
                    name: parent.modelData.glyph
                    filled: name !== "pause"
                    stroke: 1.8
                }
                MouseArea {
                    id: area
                    anchors.fill: parent
                    onClicked: parent.modelData.action()
                }
            }
        }
    }
}
