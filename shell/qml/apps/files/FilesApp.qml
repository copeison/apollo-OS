import QtQuick
import Qt.labs.folderlistmodel
import Ginna.Shell

import "../../style"
import "../../components"
import "../photos"
import "format.js" as Format

// The Files app (built in: exec "apollo:files"): the home folder (with Settings > For developers
// > "Show system files", the whole file system) as a list with the path above it. Tap a folder
// to go in, back to go up; tap a file to open it (photos and videos in the photo viewer, text
// in a viewer, sounds in a player, anything else in its default app). Hold an item for its
// actions; select mode works on several. Copy or cut, then paste in another folder.
Rectangle {
    id: app
    color: Theme.background

    property bool selecting: false
    property var selected: ({})               // path -> true
    readonly property int selectedCount: Object.keys(selected).length
    property var clipboard: ({ paths: [], cut: false })
    readonly property bool hasClipboard: clipboard.paths.length > 0
    property bool searchOpen: false

    function back() {
        for (const overlay of [menu, nameDialog, messageBox, audioPlayer]) {
            if (overlay.visible) {
                overlay.close()
                return true
            }
        }
        if (photoViewer.back())
            return true
        for (const overlay of [textViewer, properties]) {
            if (overlay.visible) {
                overlay.close()
                return true
            }
        }
        if (selecting) {
            endSelect()
            return true
        }
        if (searchOpen) {
            closeSearch()
            return true
        }
        if (!folder.atRoot) {
            folder.path = folder.parentPath
            return true
        }
        return false
    }
    function reset() {
        for (const overlay of [menu, nameDialog, messageBox, audioPlayer, textViewer, properties])
            overlay.close()
        photoViewer.close()
    }

    function say(text) {
        toast.text = text
        toastTimer.restart()
    }

    // ---- selection ----
    function startSelect(path) {
        selecting = true
        selected = path ? ({ [path]: true }) : ({})
    }
    function endSelect() {
        selecting = false
        selected = ({})
    }
    function toggle(path) {
        const s = Object.assign({}, selected)
        if (s[path])
            delete s[path]
        else
            s[path] = true
        selected = s
    }
    function selectAll() {
        const s = {}
        for (let i = 0; i < folder.count; i++)
            s[folder.pathAt(i)] = true
        selected = s
    }
    function selectedPaths() { return Object.keys(selected) }

    // ---- actions ----
    function baseName(path) { return path.slice(path.lastIndexOf("/") + 1) }
    function toClipboard(paths, cut) {
        clipboard = { paths: paths, cut: cut }
        endSelect()
        say(paths.length === 1 ? (cut ? "Cut " : "Copied ") + baseName(paths[0])
                               : (cut ? "Cut " : "Copied ") + paths.length + " items")
    }
    function paste() {
        if (clipboard.cut)
            Files.move(clipboard.paths, folder.path)
        else
            Files.copy(clipboard.paths, folder.path)
    }
    function askDelete(paths) {
        const what = paths.length === 1 ? "\u201c" + baseName(paths[0]) + "\u201d" : paths.length + " items"
        messageBox.open("Delete " + what + "? This can't be undone.", "delete", () => {
            Files.remove(paths)
            endSelect()
        })
    }
    function askRename(path) {
        nameDialog.open("Rename", baseName(path), (name) => {
            const problem = Files.rename(path, name)
            if (!problem)
                endSelect()
            return problem
        })
    }
    function askNewFolder() {
        nameDialog.open("New folder", "New folder", (name) => {
            return Files.makeFolder(folder.path, name) ? "" : "Couldn't make that folder"
        })
    }
    function closeSearch() {
        searchOpen = false
        searchBox.text = ""
        folder.searchText = ""
        Qt.inputMethod.hide()
    }

    function open(path, kind, name) {
        if (kind === "folder") {
            if (searchOpen)
                closeSearch()
            folder.path = path
        } else if (kind === "image" || kind === "video") {
            photoViewer.openFile(path)
        } else if (kind === "text") {
            textViewer.open(path, name)
        } else if (kind === "audio") {
            audioPlayer.open(path, name)
        } else {
            openExternally(path)
        }
    }
    function openExternally(path) {
        if (Files.defaultApp(path) === "") {
            say("No app can open this file")
            return
        }
        Launcher.launch("xdg-open " + Files.shellQuote(path))
    }

    function itemMenu(path, kind, name) {
        menu.open(name, [
            { label: "open", action: () => app.open(path, kind, name) },
            { label: "select", action: () => app.startSelect(path) },
            { label: "copy", action: () => app.toClipboard([path], false) },
            { label: "cut", action: () => app.toClipboard([path], true) },
            { label: "rename", action: () => app.askRename(path) },
            { label: "delete", action: () => app.askDelete([path]) },
            { label: "properties", action: () => properties.open(path) }
        ])
    }
    function sortMenu() {
        const pick = (field, descending) => {
            folder.sortField = field
            folder.sortDescending = descending
        }
        menu.open("Sort by", [
            { label: (folder.sortField === "name" ? "\u2713 " : "") + "name", action: () => pick("name", false) },
            { label: (folder.sortField === "date" ? "\u2713 " : "") + "date (newest first)", action: () => pick("date", true) },
            { label: (folder.sortField === "size" ? "\u2713 " : "") + "size (largest first)", action: () => pick("size", true) },
            { label: (folder.sortField === "type" ? "\u2713 " : "") + "type", action: () => pick("type", false) },
            { label: "reverse the order", action: () => folder.sortDescending = !folder.sortDescending }
        ])
    }
    function moreMenu() {
        if (selecting) {
            const paths = selectedPaths()
            menu.open(paths.length + " selected", [
                { label: "rename", enabled: paths.length === 1, action: () => app.askRename(paths[0]) },
                { label: "properties", enabled: paths.length === 1, action: () => properties.open(paths[0]) },
                { label: "select all", action: () => app.selectAll() },
                { label: "select none", action: () => app.selected = ({}) }
            ])
            return
        }
        menu.open("", [
            { label: folder.showHidden ? "hide hidden items" : "show hidden items",
              action: () => folder.showHidden = !folder.showHidden },
            { label: "properties of this folder", action: () => properties.open(folder.path) },
            { label: "refresh", action: () => folder.reload() }
        ])
    }

    FolderModel {
        id: folder
        path: Files.homePath
        onRefused: (path) => app.say("Files can't open that location")
        onPathChanged: list.positionViewAtBeginning()
    }

    Connections {
        target: Files
        function onFinished(message) {
            if (message)
                app.say(message)
            else if (app.clipboard.cut)
                app.clipboard = ({ paths: [], cut: false })
            folder.reload()
        }
    }

    // ---- header: app name, the folder, the path ----
    Column {
        id: header
        x: Theme.pageMargin
        y: Theme.statusBarHeight + 10
        width: parent.width - 2 * Theme.pageMargin
        spacing: 2

        Text {
            text: "FILES"
            color: Theme.foreground
            font.family: Theme.fontSemibold
            font.pixelSize: Theme.fontCaption
        }
        Text {
            width: parent.width
            text: crumbs.segments.length ? crumbs.segments[crumbs.segments.length - 1].label.toLowerCase() : ""
            elide: Text.ElideRight
            color: Theme.foreground
            font.family: Theme.fontLight
            font.pixelSize: 34
        }
        // the path: each part goes there
        Flickable {
            id: crumbs
            width: parent.width
            height: 26
            contentWidth: crumbRow.width
            clip: true
            flickableDirection: Flickable.HorizontalFlick
            onContentWidthChanged: contentX = Math.max(0, contentWidth - width)

            readonly property var segments: {
                const root = Files.rootPath
                const path = folder.path
                const out = [{ label: root === "/" ? "Phone" : "This device", path: root }]
                if (path === root || path === "")
                    return out
                const rest = root === "/" ? path.slice(1) : path.slice(root.length + 1)
                let at = root === "/" ? "" : root
                for (const part of rest.split("/")) {
                    at += "/" + part
                    out.push({ label: part, path: at })
                }
                return out
            }
            Row {
                id: crumbRow
                height: parent.height
                spacing: 4
                Repeater {
                    model: crumbs.segments
                    Row {
                        required property var modelData
                        required property int index
                        height: crumbRow.height
                        spacing: 4
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: index > 0
                            text: "\u203a"
                            color: Theme.subtle
                            font.family: Theme.fontRegular
                            font.pixelSize: Theme.fontBody
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.label
                            color: index === crumbs.segments.length - 1 ? Theme.accent : Theme.subtle
                            font.family: Theme.fontRegular
                            font.pixelSize: Theme.fontBody
                            MouseArea {
                                anchors.fill: parent
                                anchors.margins: -6
                                onClicked: {
                                    if (app.searchOpen)
                                        app.closeSearch()
                                    folder.path = parent.parent.modelData.path
                                }
                            }
                        }
                    }
                }
            }
        }
        WpTextBox {
            id: searchBox
            width: parent.width
            visible: app.searchOpen
            placeholder: "Search in " + (crumbs.segments.length ? crumbs.segments[crumbs.segments.length - 1].label : "")
            inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
            onTextChanged: searchDelay.restart()
            onAccepted: Qt.inputMethod.hide()
            Timer {
                id: searchDelay
                interval: 300
                onTriggered: folder.searchText = searchBox.text
            }
        }
        // the free space, at the top
        Text {
            visible: folder.atRoot && !app.searchOpen
            text: {
                folder.count   // again when things change
                const s = Files.storage()
                return Format.size(s.free) + " free of " + Format.size(s.total)
            }
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
        }
        // a copy, move or delete running
        Column {
            width: parent.width
            visible: Files.busy
            spacing: 4
            topPadding: 4
            Item {
                width: parent.width
                height: busyLabel.height
                Text {
                    id: busyLabel
                    text: Files.busyText
                    color: Theme.foreground
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption + 1
                }
                Text {
                    anchors.right: parent.right
                    text: "cancel"
                    color: Theme.accent
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption + 1
                    MouseArea {
                        anchors.fill: parent
                        anchors.margins: -8
                        onClicked: Files.cancel()
                    }
                }
            }
            Rectangle {
                width: parent.width
                height: 3
                color: Theme.keyLetter
                Rectangle {
                    width: parent.width * Files.progress
                    height: parent.height
                    color: Theme.accent
                }
            }
        }
    }

    // ---- the folder ----
    ListView {
        id: list
        anchors.top: header.bottom
        anchors.topMargin: 8
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: appBar.top
        clip: true
        model: folder
        boundsBehavior: Flickable.DragOverBounds
        delegate: FileRow {
            width: list.width
            selecting: app.selecting
            selected: !!app.selected[filePath]
            searching: folder.searchText !== ""
            cut: app.clipboard.cut && app.clipboard.paths.indexOf(filePath) >= 0
            onClicked: app.selecting ? app.toggle(filePath) : app.open(filePath, kind, name)
            onHeld: app.selecting ? app.toggle(filePath) : app.itemMenu(filePath, kind, name)
        }
    }
    Text {
        anchors.top: list.top
        anchors.topMargin: 12
        x: Theme.pageMargin
        width: parent.width - 2 * Theme.pageMargin
        visible: folder.count === 0
        wrapMode: Text.WordWrap
        text: folder.searching ? "Searching\u2026"
            : folder.searchText !== "" ? "Nothing here matches \u201c" + folder.searchText + "\u201d."
            : "This folder is empty."
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }

    // ---- app bar ----
    Rectangle {
        id: appBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 58
        color: Theme.chrome

        Row {
            anchors.centerIn: parent
            spacing: 4

            // selecting
            AppBarButton {
                visible: app.selecting
                glyph: "copy"; label: "copy"
                enabled: app.selectedCount > 0
                onClicked: app.toClipboard(app.selectedPaths(), false)
            }
            AppBarButton {
                visible: app.selecting
                glyph: "cut"; label: "cut"
                enabled: app.selectedCount > 0
                onClicked: app.toClipboard(app.selectedPaths(), true)
            }
            AppBarButton {
                visible: app.selecting
                glyph: "delete"; label: "delete"
                enabled: app.selectedCount > 0 && !Files.busy
                onClicked: app.askDelete(app.selectedPaths())
            }
            AppBarButton {
                visible: app.selecting
                glyph: "close"; label: "cancel"
                onClicked: app.endSelect()
            }

            // something to paste
            AppBarButton {
                visible: !app.selecting && app.hasClipboard
                glyph: "paste"; label: "paste"
                enabled: !Files.busy && folder.searchText === ""
                onClicked: app.paste()
            }
            AppBarButton {
                visible: !app.selecting && app.hasClipboard
                glyph: "close"; label: "cancel"
                onClicked: app.clipboard = ({ paths: [], cut: false })
            }

            // browsing
            AppBarButton {
                visible: !app.selecting
                glyph: "newfolder"; label: "new folder"
                onClicked: app.askNewFolder()
            }
            AppBarButton {
                visible: !app.selecting && !app.hasClipboard
                glyph: "select"; label: "select"
                enabled: folder.count > 0
                onClicked: app.startSelect("")
            }
            AppBarButton {
                visible: !app.selecting && !app.hasClipboard
                glyph: "sort"; label: "sort"
                onClicked: app.sortMenu()
            }
            AppBarButton {
                visible: !app.selecting
                glyph: app.searchOpen ? "close" : "search"
                label: app.searchOpen ? "close" : "search"
                onClicked: {
                    if (app.searchOpen) {
                        app.closeSearch()
                    } else {
                        app.searchOpen = true
                        searchBox.focusInput()
                    }
                }
            }
            AppBarButton {
                glyph: "more"; label: "more"
                onClicked: app.moreMenu()
            }
        }
    }

    // ---- toast ----
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: appBar.top
        anchors.bottomMargin: 12
        width: Math.min(parent.width - 2 * Theme.pageMargin, toast.implicitWidth + 28)
        height: toast.height + 16
        radius: 4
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
            interval: 3000
            onTriggered: toast.text = ""
        }
    }

    // ---- full screen views and dialogs ----
    // photos and videos: the viewer over the photos and videos of the file's folder
    FolderListModel {
        id: mediaFolder
        nameFilters: Media.nameFilters
        showDirs: false
        sortField: FolderListModel.Name
        property string pending: ""
        function tryOpen() {
            if (pending === "" || status !== FolderListModel.Ready)
                return
            const index = indexOf("file://" + pending)
            const path = pending
            pending = ""
            if (index >= 0) {
                photoViewer.model = mediaFolder
                photoViewer.open(index)
            } else {
                app.openExternally(path)
            }
        }
        onStatusChanged: tryOpen()
        onCountChanged: tryOpen()
    }
    PhotoViewer {
        id: photoViewer
        anchors.fill: parent
        function openFile(path) {
            mediaFolder.pending = path
            const dir = "file://" + path.slice(0, path.lastIndexOf("/"))
            if (mediaFolder.folder.toString() === dir)
                mediaFolder.tryOpen()
            else
                mediaFolder.folder = dir
        }
    }
    TextViewer { id: textViewer; anchors.fill: parent }
    PropertiesView { id: properties; anchors.fill: parent }
    AudioPlayer { id: audioPlayer; anchors.fill: parent }
    PopupMenu { id: menu; anchors.fill: parent }
    MessageBox { id: messageBox; anchors.fill: parent }
    NameDialog { id: nameDialog; anchors.fill: parent }
}
