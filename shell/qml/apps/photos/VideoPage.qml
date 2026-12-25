import QtQuick
import QtMultimedia
import Ginna.Shell

import "../../style"
import "../../components"

// A video in the viewer: its first frame with a play button; a tap on that plays it, a tap while
// it plays pauses it. Showing another page stops it.
Item {
    id: page
    property string path: ""
    property bool current: false
    signal tapped()

    property bool started: false
    onCurrentChanged: if (!current) started = false

    Image {
        anchors.fill: parent
        source: Media.thumbnail(page.path)
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        cache: false
        visible: !page.started || player.playbackState === MediaPlayer.StoppedState
    }

    MediaPlayer {
        id: player
        source: page.started ? "file://" + page.path : ""
        videoOutput: output
        audioOutput: AudioOutput {}
        onSourceChanged: if (page.started) play()
        onPlaybackStateChanged: if (playbackState === MediaPlayer.StoppedState) page.started = false
    }
    VideoOutput {
        id: output
        anchors.fill: parent
        visible: page.started
        fillMode: VideoOutput.PreserveAspectFit
    }

    MouseArea {
        anchors.fill: parent
        onClicked: {
            if (!page.started) {
                page.tapped()
                return
            }
            if (player.playbackState === MediaPlayer.PlayingState)
                player.pause()
            else
                player.play()
        }
    }

    // play
    Rectangle {
        anchors.centerIn: parent
        width: 64
        height: 64
        radius: 32
        color: playArea.pressed ? Theme.accent : "#66000000"
        border.width: 2
        border.color: Theme.foreground
        visible: !page.started || player.playbackState === MediaPlayer.PausedState
        Glyph {
            anchors.centerIn: parent
            anchors.horizontalCenterOffset: 2
            width: 28
            height: 28
            name: "play"
            filled: true
        }
        MouseArea {
            id: playArea
            anchors.fill: parent
            onClicked: {
                if (page.started)
                    player.play()
                else
                    page.started = true
            }
        }
    }

    // where it is: a thin bar along the bottom while it plays
    Rectangle {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 56
        height: 3
        width: player.duration > 0 ? parent.width * player.position / player.duration : 0
        color: Theme.accent
        visible: page.started
    }
}
