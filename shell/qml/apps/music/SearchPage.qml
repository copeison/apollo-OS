import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// Search, over the app: artists, albums and songs whose names have the text in them, on the
// phone or (remote) the Jellyfin server.
Rectangle {
    id: page
    color: Theme.background
    visible: false
    property bool remote: false
    property var results: ({ artists: [], albums: [], songs: [] })
    property bool searching: false

    signal playSongs(var songs, int index)
    signal songHeld(var song)
    signal openAlbum(var album)
    signal openArtist(var artist)

    function open() {
        visible = true
        box.text = ""
        results = { artists: [], albums: [], songs: [] }
        box.focusInput()
    }
    function close() {
        Qt.inputMethod.hide()
        visible = false
    }
    function back() {
        if (!visible)
            return false
        close()
        return true
    }
    function run() {
        const text = box.text.trim()
        if (!text) {
            results = { artists: [], albums: [], songs: [] }
            return
        }
        if (!remote) {
            const r = MusicLibrary.search(text)
            results = { artists: r.artists || [], albums: r.albums || [], songs: r.songs || [] }
            return
        }
        searching = true
        Jellyfin.search(text, (r, error) => {
            searching = false
            if (text !== box.text.trim()) return    // an older search
            results = error ? { artists: [], albums: [], songs: [] } : r
        })
    }

    MouseArea { anchors.fill: parent }

    Column {
        id: searchTop
        x: Theme.pageMargin
        y: Theme.statusBarHeight + 10
        width: parent.width - 2 * Theme.pageMargin
        spacing: 8
        Text {
            text: page.remote ? "SEARCH JELLYFIN" : "SEARCH MUSIC"
            color: Theme.foreground
            font.family: Theme.fontSemibold
            font.pixelSize: Theme.fontCaption
        }
        WpTextBox {
            id: box
            width: parent.width
            placeholder: "artists, albums, songs"
            inputMethodHints: Qt.ImhNoAutoUppercase
            onTextChanged: searchTimer.restart()
            onAccepted: { searchTimer.stop(); page.run(); Qt.inputMethod.hide() }
        }
    }
    Timer {
        id: searchTimer
        interval: page.remote ? 500 : 200
        onTriggered: page.run()
    }

    ListView {
        id: list
        anchors.top: searchTop.bottom
        anchors.topMargin: 8
        anchors.bottom: parent.bottom
        width: parent.width
        clip: true
        model: page.results.songs || []
        header: Column {
            width: list.width
            Text {
                x: Theme.pageMargin
                visible: page.searching
                text: "searching..."
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
            Text {
                x: Theme.pageMargin
                visible: (page.results.artists || []).length > 0
                topPadding: 6
                text: "artists"
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: Theme.fontTitle
            }
            Repeater {
                model: page.results.artists || []
                ResultRow {
                    width: list.width
                    art: modelData.art || ""
                    title: modelData.name || ""
                    onClicked: page.openArtist(modelData)
                }
            }
            Text {
                x: Theme.pageMargin
                visible: (page.results.albums || []).length > 0
                topPadding: 6
                text: "albums"
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: Theme.fontTitle
            }
            Repeater {
                model: page.results.albums || []
                ResultRow {
                    width: list.width
                    art: modelData.art || ""
                    title: modelData.title || ""
                    subtitle: modelData.artist || ""
                    onClicked: page.openAlbum(modelData)
                }
            }
            Text {
                x: Theme.pageMargin
                visible: list.count > 0
                topPadding: 6
                text: "songs"
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: Theme.fontTitle
            }
        }
        delegate: SongRow {
            required property var modelData
            required property int index
            width: list.width
            song: modelData
            onClicked: page.playSongs(page.results.songs, index)
            onHeld: page.songHeld(modelData)
        }
    }

    component ResultRow: Item {
        id: resultRow
        required property var modelData
        property string art: ""
        property string title: ""
        property string subtitle: ""
        signal clicked()
        height: 60
        Rectangle { anchors.fill: parent; color: resultArea.pressed ? Theme.pressed : "transparent" }
        AlbumArt {
            id: resultArt
            x: Theme.pageMargin
            anchors.verticalCenter: parent.verticalCenter
            width: 48
            height: 48
            source: resultRow.art
        }
        Column {
            anchors.left: resultArt.right
            anchors.leftMargin: 12
            anchors.right: parent.right
            anchors.rightMargin: Theme.pageMargin
            anchors.verticalCenter: parent.verticalCenter
            Text {
                width: parent.width
                text: resultRow.title
                elide: Text.ElideRight
                color: Theme.foreground
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody + 2
            }
            Text {
                width: parent.width
                visible: text !== ""
                text: resultRow.subtitle
                elide: Text.ElideRight
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontCaption
            }
        }
        MouseArea {
            id: resultArea
            anchors.fill: parent
            onClicked: resultRow.clicked()
        }
    }
}
