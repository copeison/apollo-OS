import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"
import "music.js" as Music

// An album, an artist or a playlist, from the phone or the Jellyfin server: its picture and
// name, play / shuffle / save buttons, then its songs (an artist: its albums, then its songs).
// The app (MusicApp) loads the lists and acts on the buttons.
Rectangle {
    id: page
    color: Theme.background

    property string kind: "album"       // "album" | "artist" | "playlist"
    property string source: "local"     // "local" | "jellyfin"
    property var item: ({})
    property var songs: []
    property var albums: []             // an artist's
    property bool loading: false
    property string error: ""
    property bool selecting: false      // select mode (the app keeps what is picked)
    property var picked: ({})           // index -> true

    signal playSongs(var songs, int index)
    signal songHeld(var song, int index)
    signal toggle(int index)
    signal openAlbum(var album)
    signal save()
    signal more()

    readonly property string heading: kind === "artist" ? (item.name || "")
        : kind === "playlist" ? (item.name || "") : (item.title || "")
    readonly property string subtitle: {
        if (kind === "album")
            return [item.artist, item.year > 0 ? item.year : ""].filter(s => s).join(" \u00b7 ")
        if (kind === "artist")
            return albums.length ? Music.count(albums.length, "album", "albums") : ""
        return songs.length ? Music.count(songs.length, "song", "songs") + " \u00b7 " + Music.totalTime(songs) : ""
    }

    MouseArea { anchors.fill: parent }

    ListView {
        id: list
        anchors.fill: parent
        anchors.topMargin: Theme.statusBarHeight
        clip: true
        model: page.songs
        boundsBehavior: Flickable.DragOverBounds

        header: Column {
            width: list.width
            spacing: 0
            Item { width: 1; height: 10 }
            Row {
                x: Theme.pageMargin
                width: parent.width - 2 * Theme.pageMargin
                spacing: 14
                AlbumArt {
                    id: headerArt
                    width: 120
                    height: 120
                    source: page.item.art || ""
                }
                Column {
                    width: parent.width - headerArt.width - parent.spacing
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4
                    Text {
                        width: parent.width
                        text: page.heading
                        wrapMode: Text.Wrap
                        maximumLineCount: 3
                        elide: Text.ElideRight
                        color: Theme.foreground
                        font.family: Theme.fontSemilight
                        font.pixelSize: Theme.fontTitle
                    }
                    Text {
                        width: parent.width
                        text: page.subtitle
                        elide: Text.ElideRight
                        color: Theme.subtle
                        font.family: Theme.fontRegular
                        font.pixelSize: Theme.fontCaption
                    }
                }
            }
            Item { width: 1; height: 12 }
            // play, shuffle, save, more
            Row {
                x: Theme.pageMargin - 6
                spacing: 4
                Repeater {
                    model: [
                        { glyph: "play", label: "play", action: () => page.playSongs(page.songs, 0) },
                        { glyph: "shuffle", label: "shuffle", action: () => {
                            MusicPlayer.shuffle = true
                            page.playSongs(page.songs, 0)
                        } },
                        { glyph: "download", label: "save", visible: page.source === "jellyfin", action: () => page.save() },
                        { glyph: "more", label: "more", action: () => page.more() },
                    ]
                    Item {
                        required property var modelData
                        visible: modelData.visible === undefined || modelData.visible
                        width: visible ? 64 : 0
                        height: 58
                        opacity: page.songs.length || modelData.glyph === "more" ? 1 : 0.4
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 4
                            width: 34
                            height: 34
                            radius: 17
                            color: buttonArea.pressed ? Theme.foreground : "transparent"
                            border.width: 1.5
                            border.color: Theme.foreground
                            Glyph {
                                anchors.centerIn: parent
                                width: 18
                                height: 18
                                name: parent.parent.modelData.glyph
                                filled: name === "play"
                                stroke: name === "more" ? 2.6 : 1.6
                                color: buttonArea.pressed ? Theme.background : Theme.foreground
                            }
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.bottom: parent.bottom
                            text: parent.modelData.label
                            color: Theme.foreground
                            font.family: Theme.fontRegular
                            font.pixelSize: 10
                        }
                        MouseArea {
                            id: buttonArea
                            anchors.fill: parent
                            onClicked: if (page.songs.length || parent.modelData.glyph === "more") parent.modelData.action()
                        }
                    }
                }
            }
            // an artist's albums
            Repeater {
                model: page.kind === "artist" ? page.albums : []
                Item {
                    required property var modelData
                    width: list.width
                    height: 68
                    Rectangle {
                        anchors.fill: parent
                        color: albumArea.pressed ? Theme.pressed : "transparent"
                    }
                    AlbumArt {
                        id: albumArt
                        x: Theme.pageMargin
                        anchors.verticalCenter: parent.verticalCenter
                        width: 56
                        height: 56
                        source: parent.modelData.art || ""
                    }
                    Column {
                        anchors.left: albumArt.right
                        anchors.leftMargin: 12
                        anchors.right: parent.right
                        anchors.rightMargin: Theme.pageMargin
                        anchors.verticalCenter: parent.verticalCenter
                        Text {
                            width: parent.width
                            text: parent.parent.modelData.title
                            elide: Text.ElideRight
                            color: Theme.foreground
                            font.family: Theme.fontRegular
                            font.pixelSize: Theme.fontBody + 2
                        }
                        Text {
                            text: parent.parent.modelData.year > 0 ? parent.parent.modelData.year : ""
                            color: Theme.subtle
                            font.family: Theme.fontRegular
                            font.pixelSize: Theme.fontCaption
                        }
                    }
                    MouseArea {
                        id: albumArea
                        anchors.fill: parent
                        onClicked: page.openAlbum(parent.modelData)
                    }
                }
            }
            Text {
                x: Theme.pageMargin
                visible: page.kind === "artist" && page.songs.length > 0
                topPadding: 12
                bottomPadding: 4
                text: "songs"
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: Theme.fontTitle
            }
            Text {
                x: Theme.pageMargin
                width: parent.width - 2 * Theme.pageMargin
                visible: text !== ""
                topPadding: 12
                wrapMode: Text.Wrap
                text: page.loading ? "loading..." : page.error
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
        }

        delegate: SongRow {
            required property var modelData
            required property int index
            width: list.width
            song: modelData
            inAlbum: page.kind === "album"
            showArt: page.kind !== "album"
            selecting: page.selecting
            selected: page.picked[index] === true
            onClicked: page.selecting ? page.toggle(index) : page.playSongs(page.songs, index)
            onHeld: page.songHeld(modelData, index)
        }
        footer: Item { width: 1; height: 24 }
    }
}
