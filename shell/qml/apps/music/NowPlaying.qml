import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"
import "music.js" as Music

// Now Playing, over the app: the album's picture big, the song, a seek bar, the transport, and
// shuffle / repeat / the queue. The queue is a list of what comes; tap one to play it, hold to
// take it out.
Rectangle {
    id: page
    color: Theme.background
    property bool showQueue: false
    property bool shown: false
    // where the song is (ms): the app's, which holds still while it cannot be seen
    property real position: 0
    signal songMenu(var song, int index)

    // up from the mini player, settling as it fades in; down again when it closes
    y: shown ? 0 : height * 0.6
    opacity: shown ? 1 : 0
    visible: opacity > 0
    Behavior on y { NumberAnimation { duration: page.shown ? 320 : 220; easing.type: page.shown ? Easing.OutCubic : Easing.InCubic } }
    Behavior on opacity { NumberAnimation { duration: page.shown ? 200 : 220 } }

    function open() { showQueue = false; shown = true }
    function close() { shown = false }
    function back() {
        if (!shown)
            return false
        if (showQueue) {
            showQueue = false
            return true
        }
        close()
        return true
    }

    MouseArea { anchors.fill: parent }   // nothing under it takes touches

    // a dim copy of the picture behind it all
    Image {
        anchors.fill: parent
        source: MusicPlayer.current.art || ""
        sourceSize: Qt.size(64, 64)
        fillMode: Image.PreserveAspectCrop
        opacity: 0.25
        asynchronous: true
    }

    Text {
        id: title
        x: Theme.pageMargin
        y: Theme.statusBarHeight + 10
        text: "NOW PLAYING"
        color: Theme.foreground
        font.family: Theme.fontSemibold
        font.pixelSize: Theme.fontCaption
    }

    // ---- the song ----
    Column {
        id: songView
        visible: !page.showQueue
        anchors.top: title.bottom
        anchors.topMargin: 16
        x: Theme.pageMargin
        width: parent.width - 2 * Theme.pageMargin
        spacing: 6

        AlbumArt {
            width: parent.width
            height: Math.min(width, page.height * 0.42)
            source: MusicPlayer.current.art || ""
        }
        Item { width: 1; height: 6 }
        MarqueeText {
            width: parent.width
            text: MusicPlayer.current.title || ""
            color: Theme.foreground
            font.family: Theme.fontSemilight
            font.pixelSize: Theme.fontTitle
        }
        Text {
            width: parent.width
            text: MusicPlayer.error ? MusicPlayer.error : Music.songLine(MusicPlayer.current)
            elide: Text.ElideRight
            color: MusicPlayer.error ? Theme.accent : Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
    }

    // ---- what comes next ----
    ListView {
        id: queueList
        visible: page.showQueue
        anchors.top: title.bottom
        anchors.topMargin: 12
        anchors.bottom: controls.top
        width: parent.width
        clip: true
        model: MusicPlayer.queue
        delegate: SongRow {
            required property var modelData
            required property int index
            width: queueList.width
            song: modelData
            onClicked: MusicPlayer.playAt(index)
            onHeld: page.songMenu(modelData, index)
        }
        onVisibleChanged: if (visible) positionViewAtIndex(MusicPlayer.currentIndex, ListView.Beginning)
    }

    // ---- seek bar, transport, modes ----
    Column {
        id: controls
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 18
        x: Theme.pageMargin
        width: parent.width - 2 * Theme.pageMargin
        spacing: 8

        Item {
            id: seek
            width: parent.width
            height: 28
            property bool dragging: false
            property real dragValue: 0
            // after a seek, where it was let go, until the player gets there (it answers late:
            // without this the knob jumps back to the old place for a moment)
            property real pendingValue: -1
            readonly property real live: MusicPlayer.duration > 0
                ? Math.max(0, Math.min(1, page.position / MusicPlayer.duration)) : 0
            readonly property real value: dragging ? dragValue : pendingValue >= 0 ? pendingValue : live
            Timer {
                id: pendingTimer
                interval: 1500
                onTriggered: seek.pendingValue = -1
            }
            Connections {
                target: page
                function onPositionChanged() {
                    if (seek.pendingValue >= 0 && MusicPlayer.duration > 0
                            && Math.abs(page.position - seek.pendingValue * MusicPlayer.duration) < 1000)
                        seek.pendingValue = -1
                }
            }
            Connections {
                target: MusicPlayer
                function onCurrentChanged() { seek.pendingValue = -1 }
            }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 3
                color: "#55ffffff"
            }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width * seek.value
                height: 3
                color: Theme.accent
            }
            Rectangle {
                x: parent.width * seek.value - width / 2
                anchors.verticalCenter: parent.verticalCenter
                width: 12
                height: 22
                color: Theme.foreground
            }
            MouseArea {
                anchors.fill: parent
                anchors.topMargin: -10
                anchors.bottomMargin: -10
                preventStealing: true
                function valueAt(x) { return Math.max(0, Math.min(1, x / seek.width)) }
                onPressed: (m) => {
                    seek.dragValue = valueAt(m.x)
                    seek.dragging = true
                }
                onPositionChanged: (m) => seek.dragValue = valueAt(m.x)
                onReleased: {
                    seek.pendingValue = seek.dragValue
                    pendingTimer.restart()
                    seek.dragging = false
                    MusicPlayer.seek(seek.pendingValue * MusicPlayer.duration)
                }
                onCanceled: seek.dragging = false
            }
        }
        Item {
            width: parent.width
            height: times.height
            Text {
                id: times
                text: Music.time(seek.value * MusicPlayer.duration)
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontCaption
            }
            Text {
                anchors.right: parent.right
                text: Music.time(MusicPlayer.duration)
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontCaption
            }
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 28
            Repeater {
                model: [
                    { glyph: "previous", size: 26, action: () => MusicPlayer.previous() },
                    { glyph: MusicPlayer.playing ? "pause" : "play", size: 34, big: true, action: () => MusicPlayer.toggle() },
                    { glyph: "next", size: 26, action: () => MusicPlayer.next() },
                ]
                Rectangle {
                    required property var modelData
                    anchors.verticalCenter: parent.verticalCenter
                    width: modelData.big ? 68 : 52
                    height: width
                    radius: width / 2
                    color: area.pressed ? Theme.pressed : "transparent"
                    border.width: modelData.big ? 2 : 0
                    border.color: Theme.foreground
                    Glyph {
                        anchors.centerIn: parent
                        anchors.horizontalCenterOffset: parent.modelData.glyph === "play" ? 2 : 0
                        width: parent.modelData.size
                        height: width
                        name: parent.modelData.glyph
                        filled: parent.modelData.glyph !== "pause"
                        stroke: 2
                    }
                    MouseArea {
                        id: area
                        anchors.fill: parent
                        onClicked: parent.modelData.action()
                    }
                }
            }
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 36
            Repeater {
                model: [
                    { glyph: "shuffle", on: MusicPlayer.shuffle, action: () => MusicPlayer.shuffle = !MusicPlayer.shuffle },
                    { glyph: MusicPlayer.repeat === 2 ? "repeatone" : "repeat", on: MusicPlayer.repeat > 0,
                      action: () => MusicPlayer.repeat = (MusicPlayer.repeat + 1) % 3 },
                    { glyph: "queue", on: page.showQueue, action: () => page.showQueue = !page.showQueue },
                ]
                Item {
                    required property var modelData
                    width: 44
                    height: 40
                    Glyph {
                        anchors.centerIn: parent
                        width: 22
                        height: 22
                        name: parent.modelData.glyph
                        color: parent.modelData.on ? Theme.accent : Theme.foreground
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: parent.modelData.action()
                    }
                }
            }
        }
    }
}
