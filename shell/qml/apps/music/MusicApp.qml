import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"
import "../files"
import "music.js" as Music

// The Music app (built in: exec "apollo:music"): the music on the phone (~/Music) or on a Jellyfin
// server, as a pivot of artists, albums, songs and playlists. The title switches between the two.
// Server songs stream when played; "save" keeps a song, album, playlist or artist on the phone.
// Hold a song for its actions. Playing goes on with the app closed (MusicPlayer).
Rectangle {
    id: app
    color: Theme.background

    property string source: "local"          // "local" | "jellyfin"
    // set by the shell: the app can be seen (shown, unlocked, the screen on)
    property bool foreground: false
    // where the song is, only while the app can be seen: every change would draw a frame, and
    // with the screen off each one fails (and costs battery)
    readonly property real playPosition: foreground ? MusicPlayer.position : 0
    readonly property bool remote: source === "jellyfin"
    property var pages: []                   // DetailPages, the top one last

    // ---- the lists ----
    readonly property var localArtists: MusicLibrary.revision >= 0 ? MusicLibrary.artists() : []
    readonly property var localAlbums: MusicLibrary.revision >= 0 ? MusicLibrary.albums("") : []
    readonly property var localSongs: MusicLibrary.revision >= 0 ? MusicLibrary.songs() : []
    readonly property var localPlaylists: MusicLibrary.revision + MusicLibrary.playlistRevision >= 0 ? MusicLibrary.playlists() : []
    property var remoteArtists: []
    property var remoteAlbums: []
    property var remoteSongs: []
    property var remotePlaylists: []
    property var remoteLoaded: ({})          // pivot index -> true once fetched
    property string remoteError: ""
    property int remoteLoading: 0

    readonly property var artists: remote ? remoteArtists : localArtists
    readonly property var albums: remote ? remoteAlbums : localAlbums
    readonly property var songs: remote ? remoteSongs : localSongs
    readonly property var playlists: remote ? remotePlaylists : localPlaylists

    function back() {
        for (const overlay of [menu, nameDialog, messageBox]) {
            if (overlay.visible) {
                overlay.close()
                return true
            }
        }
        if (selection) {
            endSelect()
            return true
        }
        if (search.back() || nowPlaying.back() || jellyfinPage.back())
            return true
        if (pages.length) {
            popPage()
            return true
        }
        return false
    }
    function reset() {
        for (const overlay of [menu, nameDialog, messageBox])
            overlay.close()
        search.close()
        jellyfinPage.close()
        endSelect()
        while (pages.length)
            popPage()
        MusicLibrary.rescan()
    }
    Component.onCompleted: MusicLibrary.rescan()

    function say(text) {
        toast.text = text
        toastTimer.restart()
    }

    // ---- the source ----
    function setSource(s) {
        if (s === "jellyfin" && !Jellyfin.signedIn) {
            jellyfinPage.open()
            return
        }
        while (pages.length)
            popPage()
        source = s
        if (remote)
            loadRemote(pivot.currentIndex)
    }
    Connections {
        target: Jellyfin
        function onSignedInNow() {
            app.remoteLoaded = ({})
            jellyfinPage.close()
            app.setSource("jellyfin")
        }
        function onAccountChanged() {
            if (!Jellyfin.signedIn && app.remote)
                app.source = "local"
        }
    }
    function refreshRemote() {
        remoteLoaded = ({})
        loadRemote(pivot.currentIndex)
    }
    function loadRemote(index) {
        if (!remote || remoteLoaded[index])
            return
        const loaded = Object.assign({}, remoteLoaded)
        loaded[index] = true
        remoteLoaded = loaded
        remoteLoading++
        const done = (setter) => (list, error) => {
            remoteLoading--
            remoteError = error
            if (!error) setter(list)
            else {
                const l = Object.assign({}, remoteLoaded)
                delete l[index]
                remoteLoaded = l
            }
        }
        if (index === 0) Jellyfin.artists(done(l => remoteArtists = l))
        else if (index === 1) Jellyfin.albums("", done(l => remoteAlbums = l))
        else if (index === 2) Jellyfin.songs(done(l => remoteSongs = l))
        else Jellyfin.playlists(done(l => remotePlaylists = l))
    }

    // ---- pages ----
    function pushPage(props) {
        const page = detailComponent.createObject(pageLayer, Object.assign({ source: app.source }, props))
        pages = pages.concat([page])
        return page
    }
    function popPage() {
        const page = pages[pages.length - 1]
        pages = pages.slice(0, -1)
        page.destroy()
    }
    function alive(page) { return pages.indexOf(page) >= 0 }

    function openAlbum(album, src) {
        const page = pushPage({ kind: "album", item: album, source: src || app.source })
        if (page.source === "local") {
            page.songs = MusicLibrary.albumSongs(album.key)
        } else {
            page.loading = true
            Jellyfin.albumSongs(album.id, (list, error) => {
                if (!alive(page)) return
                page.loading = false
                page.error = error
                page.songs = list
            })
        }
    }
    function openArtist(artist, src) {
        const page = pushPage({ kind: "artist", item: artist, source: src || app.source })
        if (page.source === "local") {
            page.albums = MusicLibrary.albums(artist.name)
            page.songs = MusicLibrary.artistSongs(artist.name)
        } else {
            page.loading = true
            Jellyfin.albums(artist.id, (list, error) => {
                if (!alive(page)) return
                page.albums = list
                if (error) page.error = error
            })
            Jellyfin.artistSongs(artist.id, (list, error) => {
                if (!alive(page)) return
                page.loading = false
                page.songs = list
                if (error) page.error = error
            })
        }
    }
    function openPlaylist(playlist) {
        const page = pushPage({ kind: "playlist", item: playlist })
        if (page.source === "local") {
            page.songs = MusicLibrary.playlistSongs(playlist.id)
        } else {
            page.loading = true
            Jellyfin.playlistSongs(playlist.id, (list, error) => {
                if (!alive(page)) return
                page.loading = false
                page.error = error
                page.songs = list
            })
        }
    }
    // a local playlist changed: its open page shows the change
    Connections {
        target: MusicLibrary
        function onPlaylistsChanged() {
            for (const p of app.pages) {
                if (p.kind === "playlist" && p.source === "local") {
                    p.songs = MusicLibrary.playlistSongs(p.item.id)
                    const fresh = MusicLibrary.playlists().find(x => x.id === p.item.id)
                    if (fresh) p.item = fresh
                }
            }
        }
    }

    // ---- select mode: songs picked from one list (a page's, or the songs pivot's) ----
    property var selection: null             // { list, page } while selecting
    property var picked: ({})                // index -> true
    readonly property var pickedSongs: {
        if (!selection) return []
        return Object.keys(picked).map(i => +i).sort((a, b) => a - b).map(i => selection.list[i])
    }
    function startSelect(list, page, index) {
        selection = { list: list, page: page || null }
        picked = index !== undefined ? ({ [index]: true }) : ({})
    }
    function endSelect() {
        selection = null
        picked = ({})
    }
    function togglePick(index) {
        const p = Object.assign({}, picked)
        if (p[index]) delete p[index]
        else p[index] = true
        picked = p
    }
    function pickAll() {
        const p = {}
        for (let i = 0; i < selection.list.length; i++) p[i] = true
        picked = p
    }
    // the selection's page is a phone playlist: its songs can be taken out
    readonly property bool selectionInPlaylist: selection !== null && selection.page !== null
        && selection.page.kind === "playlist" && selection.page.source === "local"

    // ---- actions ----
    function play(songs, index) {
        MusicPlayer.playSongs(songs, index)
    }
    function paths(songs) {
        return songs.filter(s => s.path).map(s => s.path)
    }
    function isSavedSong(song) {
        if (song.source === "jellyfin")
            return JellyfinDownloads.isSaved(song.itemId)
        return song.path && song.path.startsWith(MusicLibrary.musicFolder + "/Jellyfin/")
    }
    function albumOf(song) {
        if (song.source === "jellyfin")
            return { id: song.albumId, key: song.albumId, title: song.album, artist: song.albumArtist || song.artist, art: song.art }
        return { key: song.albumKey, title: song.album || "Unknown album", artist: song.albumArtist || song.artist, art: song.art }
    }
    function artistOf(song) {
        if (song.source === "jellyfin")
            return { id: song.artistId, name: song.albumArtist || song.artist }
        return { name: song.albumArtist || song.artist || "Unknown artist" }
    }

    function addToPlaylist(paths) {
        if (!paths.length) {
            say("Save these songs on the phone first.")
            return
        }
        const items = [{ label: "new playlist", action: () => newPlaylist(paths) }]
        for (const p of MusicLibrary.playlists())
            items.push({ label: p.name, action: () => {
                MusicLibrary.addToPlaylist(p.id, paths)
                say("Added to " + p.name)
            } })
        menu.open("Add to playlist", items)
    }
    function newPlaylist(paths) {
        nameDialog.open("New playlist", "", (name) => {
            if (!name.trim()) return "Type a name."
            MusicLibrary.createPlaylist(name, paths || [])
            return ""
        })
    }

    // hold on a song; context: { playlistId, index } in a phone playlist, { queue: index } in Now Playing
    function songMenu(song, context) {
        context = context || {}
        const items = []
        if (context.queue !== undefined) {
            items.push({ label: "remove from queue", action: () => MusicPlayer.removeAt(context.queue) })
        } else {
            items.push({ label: "play next", action: () => { MusicPlayer.playNext([song]); say("Plays next") } })
            items.push({ label: "add to queue", action: () => { MusicPlayer.addToQueue([song]); say("Added to the queue") } })
        }
        items.push({ label: "add to playlist", enabled: !!song.path, action: () => addToPlaylist([song.path]) })
        if (song.source === "jellyfin" && !isSavedSong(song))
            items.push({ label: "save on phone", action: () => { JellyfinDownloads.saveSongs([song]); say("Saving " + song.title) } })
        if (isSavedSong(song))
            items.push({ label: "remove from phone", action: () => JellyfinDownloads.removeSongs([song]) })
        if (context.playlistId) {
            items.push({ label: "remove from playlist", action: () => MusicLibrary.removeFromPlaylist(context.playlistId, context.index) })
            if (context.index > 0)
                items.push({ label: "move up", action: () => MusicLibrary.movePlaylistItem(context.playlistId, context.index, context.index - 1) })
            if (context.list && context.index < context.list.length - 1)
                items.push({ label: "move down", action: () => MusicLibrary.movePlaylistItem(context.playlistId, context.index, context.index + 1) })
        }
        if (context.list)
            items.push({ label: "select", action: () => startSelect(context.list, context.page, context.index) })
        if (song.album)
            items.push({ label: "go to album", action: () => { nowPlaying.close(); openAlbum(albumOf(song), song.source) } })
        if (song.artist || song.albumArtist)
            items.push({ label: "go to artist", action: () => { nowPlaying.close(); openArtist(artistOf(song), song.source) } })
        menu.open(song.title, items)
    }

    function saveFrom(page) {
        if (page.kind === "album") JellyfinDownloads.saveAlbum(page.item.id)
        else if (page.kind === "artist") JellyfinDownloads.saveArtist(page.item.id)
        else JellyfinDownloads.savePlaylist(page.item.id, page.item.name)
        say("Saving " + page.heading + " on the phone")
    }
    function pageMenu(page) {
        const items = [
            { label: "select", enabled: page.songs.length > 0, action: () => startSelect(page.songs, page) },
            { label: "play next", enabled: page.songs.length > 0, action: () => MusicPlayer.playNext(page.songs) },
            { label: "add to queue", enabled: page.songs.length > 0, action: () => MusicPlayer.addToQueue(page.songs) },
        ]
        if (page.kind !== "playlist" || page.source === "jellyfin")
            items.push({ label: "add to playlist", enabled: paths(page.songs).length > 0, action: () => addToPlaylist(paths(page.songs)) })
        if (page.source === "jellyfin")
            items.push({ label: "save on phone", action: () => saveFrom(page) })
        const saved = page.songs.filter(s => isSavedSong(s))
        if (saved.length && page.kind !== "playlist")
            items.push({ label: "remove from phone", action: () =>
                messageBox.open("Delete the " + Music.count(saved.length, "saved song", "saved songs") + " of " + page.heading + " from the phone?",
                                "delete", () => JellyfinDownloads.removeSongs(saved)) })
        if (page.kind === "album" && page.item.artist)
            items.push({ label: "go to artist", action: () => openArtist(
                page.source === "jellyfin" ? { id: page.item.artistId, name: page.item.artist } : { name: page.item.artist }, page.source) })
        if (page.kind === "playlist" && page.source === "local") {
            items.push({ label: "rename", action: () => nameDialog.open("Rename playlist", page.item.name, (name) => {
                if (!name.trim()) return "Type a name."
                MusicLibrary.renamePlaylist(page.item.id, name)
                return ""
            }) })
            items.push({ label: "delete", action: () => messageBox.open("Delete the playlist " + page.item.name + "? The songs stay on the phone.",
                "delete", () => { MusicLibrary.deletePlaylist(page.item.id); popPage() }) })
        }
        menu.open(page.heading, items)
    }
    function appMenu() {
        const items = [
            { label: "shuffle all", enabled: app.songs.length > 0, action: () => { MusicPlayer.shuffle = true; play(app.songs, 0) } },
            { label: "select songs", enabled: app.songs.length > 0, action: () => { pivot.currentIndex = 2; startSelect(app.songs, null) } },
        ]
        if (!remote) {
            items.push({ label: "new playlist", action: () => newPlaylist([]) })
            items.push({ label: "look for new music", action: () => MusicLibrary.rescan() })
        } else {
            items.push({ label: "refresh", action: () => refreshRemote() })
        }
        items.push({ label: Jellyfin.signedIn ? "jellyfin account" : "sign in to jellyfin", action: () => jellyfinPage.open() })
        menu.open("", items)
    }

    // ---- header: app name and source, search, menu ----
    Item {
        id: titleRow
        y: Theme.statusBarHeight + 4
        width: parent.width
        height: 32
        Row {
            x: Theme.pageMargin
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            Text {
                text: "MUSIC"
                color: Theme.foreground
                font.family: Theme.fontSemibold
                font.pixelSize: Theme.fontCaption
            }
            // the source: a tap switches
            Text {
                text: app.remote ? "JELLYFIN \u25be" : "ON THIS PHONE \u25be"
                color: Theme.accent
                font.family: Theme.fontSemibold
                font.pixelSize: Theme.fontCaption
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -10
                    onClicked: menu.open("Music from", [
                        { label: "this phone", action: () => app.setSource("local") },
                        { label: Jellyfin.signedIn ? "jellyfin (" + (Jellyfin.serverName || "server") + ")" : "jellyfin (sign in)",
                          action: () => app.setSource("jellyfin") },
                    ])
                }
            }
        }
        Row {
            anchors.right: parent.right
            height: parent.height
            Repeater {
                model: [
                    { glyph: "search", action: () => search.open() },
                    { glyph: "more", action: () => app.appMenu() },
                ]
                Item {
                    required property var modelData
                    width: 44
                    height: titleRow.height
                    Glyph {
                        anchors.centerIn: parent
                        width: 18
                        height: 18
                        name: parent.modelData.glyph
                        stroke: parent.modelData.glyph === "more" ? 2.6 : 1.8
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: parent.modelData.action()
                    }
                }
            }
        }
    }

    // ---- pivot ----
    readonly property var pivotTitles: ["artists", "albums", "songs", "playlists"]
    Item {
        id: headerStrip
        anchors.top: titleRow.bottom
        width: parent.width
        height: 46
        clip: true
        Row {
            id: headers
            x: Theme.pageMargin - (headerRepeater.itemAt(pivot.currentIndex) ? headerRepeater.itemAt(pivot.currentIndex).x : 0)
            Behavior on x { NumberAnimation { duration: 250; easing.type: Easing.OutCubic } }
            spacing: 18
            Repeater {
                id: headerRepeater
                model: app.pivotTitles
                Text {
                    required property var modelData
                    required property int index
                    text: modelData
                    color: index === pivot.currentIndex ? Theme.foreground : Theme.subtle
                    font.family: Theme.fontLight
                    font.pixelSize: 34
                    MouseArea {
                        anchors.fill: parent
                        onClicked: pivot.currentIndex = parent.index
                    }
                }
            }
        }
    }

    ListView {
        id: pivot
        anchors.top: headerStrip.bottom
        anchors.topMargin: 4
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: miniPlayer.top
        anchors.bottomMargin: Math.max(0, selectBar.height - miniPlayer.height)
        orientation: ListView.Horizontal
        snapMode: ListView.SnapOneItem
        highlightRangeMode: ListView.StrictlyEnforceRange
        highlightMoveDuration: 250
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        model: 4
        onCurrentIndexChanged: app.loadRemote(currentIndex)

        delegate: Loader {
            required property int index
            width: pivot.width
            height: pivot.height
            sourceComponent: [artistsPage, albumsPage, songsPage, playlistsPage][index]
        }
    }

    // what an empty list says
    function emptyText(index) {
        if (remote)
            return remoteLoading > 0 ? "loading..." : remoteError ? remoteError : "Nothing here on the server."
        if (MusicLibrary.scanning && MusicLibrary.songCount === 0)
            return "Looking for music..."
        return index === 3 ? "Make a playlist with \u2026 > new playlist, or hold a song."
                           : "Put music in the Music folder, or sign in to Jellyfin with \u2026."
    }

    Component {
        id: artistsPage
        ListView {
            id: view
            clip: true
            model: app.artists
            delegate: Item {
                required property var modelData
                width: view.width
                height: 64
                Rectangle { anchors.fill: parent; color: area.pressed ? Theme.pressed : "transparent" }
                AlbumArt {
                    id: art
                    x: Theme.pageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    width: 52
                    height: 52
                    source: parent.modelData.art || ""
                }
                Column {
                    anchors.left: art.right
                    anchors.leftMargin: 12
                    anchors.right: parent.right
                    anchors.rightMargin: Theme.pageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    Text {
                        width: parent.width
                        text: parent.parent.modelData.name || "Unknown artist"
                        elide: Text.ElideRight
                        color: Theme.foreground
                        font.family: Theme.fontSemilight
                        font.pixelSize: Theme.fontTitle * 0.85
                    }
                    Text {
                        visible: !app.remote
                        text: Music.count(parent.parent.modelData.albums || 0, "album", "albums") + ", "
                              + Music.count(parent.parent.modelData.songs || 0, "song", "songs")
                        color: Theme.subtle
                        font.family: Theme.fontRegular
                        font.pixelSize: Theme.fontCaption
                    }
                }
                MouseArea {
                    id: area
                    anchors.fill: parent
                    onClicked: app.openArtist(parent.modelData)
                }
            }
            Text {
                anchors.fill: parent
                anchors.margins: Theme.pageMargin
                visible: view.count === 0
                wrapMode: Text.Wrap
                text: app.emptyText(0)
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
        }
    }

    Component {
        id: albumsPage
        GridView {
            id: grid
            clip: true
            leftMargin: Theme.pageMargin - 4
            rightMargin: Theme.pageMargin - 4
            cellWidth: Math.floor((width - leftMargin - rightMargin) / 2)
            cellHeight: cellWidth + 44
            model: app.albums
            delegate: Item {
                required property var modelData
                width: grid.cellWidth
                height: grid.cellHeight
                AlbumArt {
                    id: art
                    x: 4
                    y: 4
                    width: parent.width - 8
                    height: width
                    source: parent.modelData.art || ""
                    Rectangle { anchors.fill: parent; color: Theme.pressed; visible: area.pressed }
                }
                Column {
                    anchors.top: art.bottom
                    anchors.topMargin: 4
                    x: 4
                    width: parent.width - 8
                    Text {
                        width: parent.width
                        text: parent.parent.modelData.title || ""
                        elide: Text.ElideRight
                        color: Theme.foreground
                        font.family: Theme.fontRegular
                        font.pixelSize: Theme.fontBody
                    }
                    Text {
                        width: parent.width
                        text: parent.parent.modelData.artist || ""
                        elide: Text.ElideRight
                        color: Theme.subtle
                        font.family: Theme.fontRegular
                        font.pixelSize: Theme.fontCaption
                    }
                }
                MouseArea {
                    id: area
                    anchors.fill: parent
                    onClicked: app.openAlbum(parent.modelData)
                }
            }
            Text {
                anchors.fill: parent
                anchors.margins: Theme.pageMargin
                visible: grid.count === 0
                wrapMode: Text.Wrap
                text: app.emptyText(1)
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
        }
    }

    Component {
        id: songsPage
        ListView {
            id: view
            clip: true
            model: app.songs
            header: Item {
                width: view.width
                height: view.count > 0 ? 48 : 0
                visible: height > 0
                Rectangle { anchors.fill: parent; color: shuffleArea.pressed ? Theme.pressed : "transparent" }
                Glyph {
                    id: shuffleGlyph
                    x: Theme.pageMargin + 10
                    anchors.verticalCenter: parent.verticalCenter
                    width: 22
                    height: 22
                    name: "shuffle"
                    color: Theme.accent
                }
                Text {
                    anchors.left: shuffleGlyph.right
                    anchors.leftMargin: 20
                    anchors.verticalCenter: parent.verticalCenter
                    text: "shuffle all (" + view.count + ")"
                    color: Theme.accent
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontBody + 2
                }
                MouseArea {
                    id: shuffleArea
                    anchors.fill: parent
                    onClicked: { MusicPlayer.shuffle = true; app.play(app.songs, 0) }
                }
            }
            delegate: SongRow {
                required property var modelData
                required property int index
                width: view.width
                song: modelData
                selecting: app.selection !== null && app.selection.page === null
                selected: app.picked[index] === true
                onClicked: selecting ? app.togglePick(index) : app.play(app.songs, index)
                onHeld: if (!selecting) app.songMenu(modelData, { list: app.songs, index: index })
            }
            Text {
                anchors.fill: parent
                anchors.margins: Theme.pageMargin
                visible: view.count === 0
                wrapMode: Text.Wrap
                text: app.emptyText(2)
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
        }
    }

    Component {
        id: playlistsPage
        ListView {
            id: view
            clip: true
            model: app.playlists
            delegate: Item {
                required property var modelData
                width: view.width
                height: 64
                Rectangle { anchors.fill: parent; color: area.pressed ? Theme.pressed : "transparent" }
                AlbumArt {
                    id: art
                    x: Theme.pageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    width: 52
                    height: 52
                    source: parent.modelData.art || ""
                }
                Column {
                    anchors.left: art.right
                    anchors.leftMargin: 12
                    anchors.right: parent.right
                    anchors.rightMargin: Theme.pageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    Text {
                        width: parent.width
                        text: parent.parent.modelData.name
                        elide: Text.ElideRight
                        color: Theme.foreground
                        font.family: Theme.fontSemilight
                        font.pixelSize: Theme.fontTitle * 0.85
                    }
                    Text {
                        text: Music.count(parent.parent.modelData.songs || 0, "song", "songs")
                              + (parent.parent.modelData.source === "jellyfin" && !app.remote ? " \u00b7 from jellyfin" : "")
                        color: Theme.subtle
                        font.family: Theme.fontRegular
                        font.pixelSize: Theme.fontCaption
                    }
                }
                MouseArea {
                    id: area
                    anchors.fill: parent
                    onClicked: app.openPlaylist(parent.modelData)
                }
            }
            Text {
                anchors.fill: parent
                anchors.margins: Theme.pageMargin
                visible: view.count === 0
                wrapMode: Text.Wrap
                text: app.emptyText(3)
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
        }
    }

    MiniPlayer {
        id: miniPlayer
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        z: 2
        position: app.playPosition
        onOpen: nowPlaying.open()
    }

    // detail pages, over the pivot, above the mini player
    Item {
        id: pageLayer
        anchors.fill: parent
        anchors.bottomMargin: Math.max(miniPlayer.height, selectBar.height)
        z: 1
    }
    Component {
        id: detailComponent
        DetailPage {
            id: detail
            anchors.fill: parent
            onPlaySongs: (songs, index) => app.play(songs, index)
            selecting: app.selection !== null && app.selection.page === detail
            picked: app.picked
            onToggle: (index) => app.togglePick(index)
            onSongHeld: (song, index) => {
                if (detail.selecting) return
                const context = { list: detail.songs, page: detail, index: index }
                if (detail.kind === "playlist" && detail.source === "local")
                    context.playlistId = detail.item.id
                app.songMenu(song, context)
            }
            onOpenAlbum: (album) => app.openAlbum(album, detail.source)
            onSave: app.saveFrom(detail)
            onMore: app.pageMenu(detail)
        }
    }

    SearchPage {
        id: search
        anchors.fill: parent
        z: 3
        remote: app.remote
        onPlaySongs: (songs, index) => app.play(songs, index)
        onSongHeld: (song) => app.songMenu(song)
        onOpenAlbum: (album) => { search.close(); app.openAlbum(album) }
        onOpenArtist: (artist) => { search.close(); app.openArtist(artist) }
    }

    NowPlaying {
        id: nowPlaying
        width: parent.width
        height: parent.height
        z: 4
        position: app.playPosition
        onSongMenu: (song, index) => app.songMenu(song, { queue: index })
    }

    JellyfinPage {
        id: jellyfinPage
        anchors.fill: parent
        z: 5
    }

    // saving in the background: a line over the mini player
    Rectangle {
        anchors.bottom: miniPlayer.top
        width: parent.width
        height: JellyfinDownloads.active ? 22 : 0
        visible: height > 0 && !nowPlaying.shown && !jellyfinPage.visible
        z: 2
        color: Theme.chrome
        Rectangle {
            width: parent.width * JellyfinDownloads.progress
            height: parent.height
            color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.4)
        }
        Text {
            anchors.centerIn: parent
            width: parent.width - 2 * Theme.pageMargin
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: "saving " + JellyfinDownloads.currentTitle + " \u00b7 " + JellyfinDownloads.pending + " to go"
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: 11
        }
        MouseArea { anchors.fill: parent; onClicked: jellyfinPage.open() }
    }

    // ---- the select mode's app bar, over the mini player ----
    Rectangle {
        id: selectBar
        anchors.bottom: parent.bottom
        width: parent.width
        height: app.selection ? 86 : 0
        visible: height > 0
        z: 6
        color: Theme.chrome
        MouseArea { anchors.fill: parent }
        readonly property var songs: app.pickedSongs
        readonly property bool anyToSave: songs.some(s => s.source === "jellyfin" && !app.isSavedSong(s))
        readonly property var savedOnes: songs.filter(s => app.isSavedSong(s))
        Text {
            x: Theme.pageMargin
            y: 6
            text: selectBar.songs.length + " selected"
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 4
            AppBarButton {
                glyph: "play"; label: "play"
                enabled: selectBar.songs.length > 0
                onClicked: { const s = selectBar.songs; app.endSelect(); app.play(s, 0) }
            }
            AppBarButton {
                glyph: "queue"; label: "queue"
                enabled: selectBar.songs.length > 0
                onClicked: { MusicPlayer.addToQueue(selectBar.songs); app.say("Added to the queue"); app.endSelect() }
            }
            AppBarButton {
                glyph: "plus"; label: "playlist"
                enabled: app.paths(selectBar.songs).length > 0
                onClicked: { const p = app.paths(selectBar.songs); app.endSelect(); app.addToPlaylist(p) }
            }
            AppBarButton {
                glyph: "download"; label: "save"
                visible: selectBar.anyToSave
                onClicked: {
                    JellyfinDownloads.saveSongs(selectBar.songs)
                    app.say("Saving " + Music.count(selectBar.songs.length, "song", "songs"))
                    app.endSelect()
                }
            }
            AppBarButton {
                glyph: "delete"; label: "remove"
                visible: app.selectionInPlaylist || selectBar.savedOnes.length > 0
                onClicked: {
                    if (app.selectionInPlaylist) {
                        const id = app.selection.page.item.id
                        MusicLibrary.removeManyFromPlaylist(id, Object.keys(app.picked).map(i => +i))
                        app.endSelect()
                        return
                    }
                    const saved = selectBar.savedOnes
                    messageBox.open("Delete " + Music.count(saved.length, "saved song", "saved songs") + " from the phone?",
                                    "delete", () => { JellyfinDownloads.removeSongs(saved); app.endSelect() })
                }
            }
            AppBarButton {
                glyph: "select"; label: "all"
                onClicked: app.pickAll()
            }
        }
    }

    PopupMenu { id: menu; anchors.fill: parent; z: 10 }
    NameDialog { id: nameDialog; anchors.fill: parent; z: 10 }
    MessageBox { id: messageBox; anchors.fill: parent; z: 10 }

    // a short message over the mini player
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: miniPlayer.top
        anchors.bottomMargin: 30
        width: Math.min(parent.width - 2 * Theme.pageMargin, toast.implicitWidth + 28)
        height: toast.height + 16
        radius: 4
        z: 11
        color: Theme.toastBackground
        visible: toast.text !== ""
        Text {
            id: toast
            anchors.centerIn: parent
            width: parent.width - 28
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: ""
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption + 1
        }
        Timer {
            id: toastTimer
            interval: 2500
            onTriggered: toast.text = ""
        }
    }
}
