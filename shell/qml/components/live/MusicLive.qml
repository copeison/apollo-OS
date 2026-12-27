import QtQuick
import Ginna.Shell

import "../../style"

// The Music tile: the song playing (or last played): its album picture, then its title and
// artist; the plain tile when there is no song.
Item {
    id: content
    readonly property bool showFront: !MusicPlayer.hasSong
    readonly property string artUrl: MusicPlayer.hasSong ? (MusicPlayer.current.art || "") : ""

    LiveFace {
        id: artFace
        ready: picture.status === Image.Ready && content.artUrl !== ""
        Image {
            id: picture
            anchors.fill: parent
            source: content.artUrl
            sourceSize: Qt.size(Math.ceil(artFace.width * 2), Math.ceil(artFace.height * 2))
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
        }
    }
    LiveFace {
        id: textFace
        ready: MusicPlayer.hasSong
        Column {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 8
            spacing: 2
            Text {
                width: parent.width
                text: MusicPlayer.current.title || ""
                color: Theme.foreground
                font.family: Theme.fontSemibold
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
                maximumLineCount: textFace.height > 120 ? 3 : 2
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                text: MusicPlayer.current.artist || ""
                color: Theme.foreground
                opacity: 0.8
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontTile
                elide: Text.ElideRight
            }
        }
    }
}
