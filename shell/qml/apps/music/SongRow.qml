import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"
import "music.js" as Music

// One song in a list: (its album's picture,) title, artist and album (or its track number in an
// album), length; the song playing in the accent colour; a saved Jellyfin song gets a mark.
Item {
    id: row
    property var song: ({})
    property bool showArt: true
    property bool inAlbum: false      // the track number instead of the picture and album
    property bool selecting: false    // select mode: a check box first
    property bool selected: false
    signal clicked()
    signal held()

    readonly property bool isPlaying: MusicPlayer.hasSong && MusicPlayer.current.key === song.key
    readonly property bool saved: song.source === "jellyfin"
        && JellyfinDownloads.revision >= 0 && JellyfinDownloads.isSaved(song.itemId)

    height: 56

    Rectangle {
        anchors.fill: parent
        color: area.pressed ? Theme.pressed : "transparent"
    }

    Rectangle {
        id: check
        x: Theme.pageMargin
        anchors.verticalCenter: parent.verticalCenter
        width: row.selecting ? 22 : 0
        height: 22
        visible: row.selecting
        color: row.selected ? Theme.accent : "transparent"
        border.width: row.selected ? 0 : 2
        border.color: Theme.foreground
        Glyph {
            anchors.centerIn: parent
            width: 16
            height: 16
            name: "check"
            stroke: 2.2
            visible: row.selected
        }
    }

    AlbumArt {
        id: art
        anchors.left: check.right
        anchors.leftMargin: row.selecting ? 12 : Theme.pageMargin
        anchors.verticalCenter: parent.verticalCenter
        width: row.showArt && !row.inAlbum ? 44 : 0
        height: 44
        visible: width > 0
        source: row.song.art || ""
    }
    Text {
        id: number
        anchors.left: check.right
        anchors.leftMargin: row.selecting ? 12 : Theme.pageMargin
        anchors.verticalCenter: parent.verticalCenter
        width: row.inAlbum ? 28 : 0
        visible: row.inAlbum
        text: row.song.track > 0 ? row.song.track : ""
        color: row.isPlaying ? Theme.accent : Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }

    Column {
        anchors.left: row.inAlbum ? number.right : art.right
        anchors.leftMargin: row.inAlbum || row.showArt ? 12 : 0
        anchors.right: trailing.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        spacing: 1
        Text {
            width: parent.width
            text: row.song.title || ""
            elide: Text.ElideRight
            color: row.isPlaying ? Theme.accent : Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody + 2
        }
        Text {
            width: parent.width
            text: row.inAlbum ? (row.song.artist || "") : Music.songLine(row.song)
            visible: text !== ""
            elide: Text.ElideRight
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
        }
    }

    Row {
        id: trailing
        anchors.right: parent.right
        anchors.rightMargin: Theme.pageMargin
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8
        Glyph {
            anchors.verticalCenter: parent.verticalCenter
            width: 14
            height: 14
            name: "download"
            color: Theme.subtle
            visible: row.saved
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: Music.time(row.song.duration)
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        onClicked: row.clicked()
        onPressAndHold: row.held()
    }
}
