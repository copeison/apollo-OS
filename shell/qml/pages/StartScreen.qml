import QtQuick
import Ginna.Shell

import "../style"
import "../components"
import "../components/live"

// Start: pinned tiles packed into a grid of small units (Theme.tileColumns wide), scrolling
// vertically; live tiles turn their faces while Start is on screen. Launching plays the turnstile: tiles swing away around the left screen edge, the
// tapped one last.
Flickable {
    id: start
    property var pins: []                 // [{ appId, size }]
    // Start is on screen: live tiles turn (nothing moves while it is covered or the screen is off)
    property bool live: false
    signal launch(var app)
    signal pinMenu(var pin, int index)
    signal allApps()

    clip: true
    contentWidth: width
    contentHeight: Math.max(height + 1, grid.height + 96)
    boundsBehavior: Flickable.DragOverBounds

    readonly property real unit: (width - 2 * Theme.pageMargin - (Theme.tileColumns - 1) * Theme.tileGutter) / Theme.tileColumns
    readonly property var spans: ({ small: [1, 1], medium: [2, 2], wide: [4, 2] })

    // first-fit packing, row-major; returns [{ col, row, w, h }] per pin
    function pack(pins) {
        const cols = Theme.tileColumns, used = [], out = []
        const free = (r, c) => !(used[r] && used[r][c])
        for (const p of pins) {
            const [w, h] = spans[p.size] || spans.medium
            let placed = false
            for (let r = 0; !placed; r++) {
                for (let c = 0; c + w <= cols && !placed; c++) {
                    let ok = true
                    for (let y = r; y < r + h && ok; y++)
                        for (let x = c; x < c + w && ok; x++)
                            ok = free(y, x)
                    if (!ok)
                        continue
                    for (let y = r; y < r + h; y++) {
                        used[y] = used[y] || []
                        for (let x = c; x < c + w; x++)
                            used[y][x] = true
                    }
                    out.push({ col: c, row: r, w: w, h: h })
                    placed = true
                }
            }
        }
        return out
    }
    readonly property var cells: pack(pins)
    readonly property real step: unit + Theme.tileGutter

    // the tile picture (Settings > Personalization): one picture over Start, seen through the
    // tiles; a little taller than Start, it moves up a little as Start scrolls
    readonly property bool tilePicture: Backgrounds.startStyle === "tile"
                                        && Backgrounds.startImage != ""
    readonly property size pictureSize: Qt.size(width, height * Backgrounds.startOverscan)
    readonly property real pictureY: -Math.max(0, Math.min(pictureSize.height - height,
                                                           contentY * 0.15))
    // the full-screen picture shows through the tiles
    readonly property color tileColor: Backgrounds.startStyle === "fullscreen"
        && Backgrounds.startImage != ""
        ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 1 - Backgrounds.tileTransparency)
        : Theme.accent

    // ---- live tiles ----
    // the built-in apps' live faces, by app id
    Component { id: photosLive; PhotosLive {} }
    Component { id: musicLive; MusicLive {} }
    function liveContentFor(appId) {
        switch (appId) {
        case "apollo-photos.desktop": return photosLive
        case "apollo-music.desktop": return musicLive
        }
        return null
    }
    // the app's entry in Notifications.apps, by its desktop file or else its name
    function notificationFor(app, apps) {
        for (const a of apps) {
            if (a.desktopEntry ? a.desktopEntry === app.appId : (a.appName && a.appName === app.name))
                return a
        }
        return null
    }

    // turnstile
    property bool leaving: false
    property int tappedIndex: -1
    property var pendingApp: null
    readonly property int turnstileStagger: 35
    readonly property int turnstileDuration: 220

    function launchWithTurnstile(app, index) {
        if (leaving)
            return
        tappedIndex = index
        pendingApp = app
        leaving = true
        launchTimer.restart()
    }
    function reset() { leaving = false; tappedIndex = -1 }

    // unlocking: the tiles wait edge-on while locked, then swing in row by row from the top
    property bool hiddenForLock: false
    signal enterRequested()
    function hideForLock() { hiddenForLock = true }
    function enterFromLock() {
        if (!hiddenForLock)
            return
        hiddenForLock = false
        enterRequested()
    }
    function scrollToTop() { scrollAnim.to = 0; scrollAnim.restart() }
    NumberAnimation {
        id: scrollAnim
        target: start
        property: "contentY"
        duration: Theme.durationNormal
        easing.type: Easing.OutCubic
    }

    Timer {
        id: launchTimer
        interval: start.turnstileDuration + start.turnstileStagger * 6
        onTriggered: start.launch(start.pendingApp)
    }

    Item {
        id: grid
        x: Theme.pageMargin
        y: Theme.pageMargin + 20
        width: start.width - 2 * Theme.pageMargin
        height: {
            let rows = 0
            for (const c of start.cells) rows = Math.max(rows, c.row + c.h)
            return rows * start.step
        }

        Repeater {
            model: start.pins
            delegate: Tile {
                id: t
                required property var modelData
                required property int index
                readonly property var cell: start.cells[index] || { col: 0, row: 0, w: 2, h: 2 }
                readonly property var app: AppModel.get(modelData.appId)

                x: cell.col * start.step
                y: cell.row * start.step
                width: cell.w * start.unit + (cell.w - 1) * Theme.tileGutter
                height: cell.h * start.unit + (cell.h - 1) * Theme.tileGutter
                size: modelData.size
                tileColor: start.tileColor
                picture: start.tilePicture ? Backgrounds.startImage : ""
                pictureSize: start.pictureSize
                // where the tile is on the picture
                pictureOffset: Qt.point(grid.x + x, grid.y + y - start.contentY - start.pictureY)
                label: app.name || modelData.appId
                icon: app.icon || ""
                liveContent: start.liveContentFor(modelData.appId)
                notification: start.notificationFor(app, Notifications.apps)
                live: start.live && !start.leaving && !start.hiddenForLock

                onClicked: if (app.exec) start.launchWithTurnstile(app, index)
                onHeld: start.pinMenu(modelData, index)

                // turnstile: swing around the screen's left edge, rows further from the tapped
                // tile first, the tapped tile last
                readonly property int order: {
                    if (start.tappedIndex < 0) return 0
                    const tc = start.cells[start.tappedIndex]
                    return index === start.tappedIndex ? 6 : Math.min(5, Math.abs(cell.row - tc.row))
                }
                transform: [
                    Rotation {
                        id: swing
                        origin.x: -t.x - grid.x
                        origin.y: t.height / 2
                        axis { x: 0; y: 1; z: 0 }
                        angle: 0
                    },
                    // the unlock entrance, around the same edge: edge-on (unseen) while locked
                    Rotation {
                        id: entrance
                        origin.x: -t.x - grid.x
                        origin.y: t.height / 2
                        axis { x: 0; y: 1; z: 0 }
                        angle: start.hiddenForLock ? 90 : 0
                    }
                ]
                SequentialAnimation {
                    id: enterAnim
                    PropertyAction { target: entrance; property: "angle"; value: 90 }
                    PauseAnimation { duration: Math.min(t.cell.row, 8) * 50 }
                    NumberAnimation {
                        target: entrance; property: "angle"; to: 0
                        duration: 400
                        easing.type: Easing.OutCubic
                    }
                }
                Connections {
                    target: start
                    function onEnterRequested() { enterAnim.restart() }
                }
                states: State {
                    name: "away"
                    when: start.leaving
                    PropertyChanges { swing.angle: -80; t.opacity: 0 }
                }
                transitions: [
                    Transition {
                        from: ""; to: "away"
                        SequentialAnimation {
                            PauseAnimation { duration: (6 - t.order) * start.turnstileStagger }
                            ParallelAnimation {
                                NumberAnimation { target: swing; property: "angle"; duration: start.turnstileDuration; easing.type: Easing.InCubic }
                                NumberAnimation { target: t; property: "opacity"; duration: start.turnstileDuration; easing.type: Easing.InCubic }
                            }
                        }
                    },
                    Transition {
                        from: "away"; to: ""
                        SequentialAnimation {
                            PauseAnimation { duration: t.order * start.turnstileStagger }
                            ParallelAnimation {
                                NumberAnimation { target: swing; property: "angle"; duration: start.turnstileDuration; easing.type: Easing.OutCubic }
                                NumberAnimation { target: t; property: "opacity"; duration: start.turnstileDuration; easing.type: Easing.OutCubic }
                            }
                        }
                    }
                ]
            }
        }
    }

    // "all apps" arrow below the tiles
    Item {
        x: start.width - Theme.pageMargin - width
        y: grid.y + grid.height + 16
        width: allLabel.width + 40
        height: 40
        opacity: start.leaving || start.hiddenForLock ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: Theme.durationNormal } }
        Text {
            id: allLabel
            anchors.right: arrow.left
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            text: "All apps"
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
        Rectangle {
            id: arrow
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: 30; height: 30; radius: 15
            color: "transparent"
            border.color: Theme.foreground
            border.width: 1.5
            Glyph { anchors.centerIn: parent; width: 16; height: 16; name: "arrow"; stroke: 2 }
        }
        MouseArea { anchors.fill: parent; onClicked: start.allApps() }
    }
}
