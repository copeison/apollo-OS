import QtQuick
import Ginna.Shell

import "../style"
import "../components"
import "../components/live"

// Start: pinned tiles packed into a grid of small units (Theme.tileColumns wide), scrolling
// vertically; live tiles turn their faces while Start is on screen. Holding a tile starts edit
// mode (unpin, resize, drag, live tile off). Launching plays the turnstile: tiles swing away around the left screen edge, the
// tapped one last.
Flickable {
    id: start
    property var pins: []                 // [{ appId, size }]
    // Start is on screen: live tiles turn (nothing moves while it is covered or the screen is off)
    property bool live: false
    signal launch(var app)
    signal allApps()
    // edit mode's changes, for PhoneShell to make to the pins
    signal unpin(int index)
    signal resize(int index)
    signal reorder(var order)             // the pins' new order, as their old indexes
    signal setLive(int index, bool on)

    clip: true
    contentWidth: width
    contentHeight: Math.max(height + 1, grid.height + 96)
    boundsBehavior: Flickable.DragOverBounds

    readonly property real unit: (width - 2 * Theme.pageMargin - (Theme.tileColumns - 1) * Theme.tileGutter) / Theme.tileColumns
    readonly property var spans: ({ small: [1, 1], medium: [2, 2], wide: [4, 2] })

    // packing, as Windows Phone does it: Start is made of 2x2 blocks; medium and wide tiles
    // take whole blocks, small tiles fill a block four at a time (top left, top right, bottom
    // left, bottom right). Each tile goes in the first place it fits, row by row. Returns
    // [{ col, row, w, h }] per pin
    function pack(pins) {
        const cols = Theme.tileColumns, used = [], out = []
        const free = (r, c) => !(used[r] && used[r][c])
        const fits = (r, c, w, h) => {
            for (let y = r; y < r + h; y++)
                for (let x = c; x < c + w; x++)
                    if (!free(y, x))
                        return false
            return true
        }
        const take = (r, c, w, h) => {
            for (let y = r; y < r + h; y++) {
                used[y] = used[y] || []
                for (let x = c; x < c + w; x++)
                    used[y][x] = true
            }
            out.push({ col: c, row: r, w: w, h: h })
        }
        const quarters = [[0, 0], [1, 0], [0, 1], [1, 1]]
        for (const p of pins) {
            const [w, h] = spans[p.size] || spans.medium
            let placed = false
            for (let r = 0; !placed; r += 2) {
                for (let c = 0; c + w <= cols && !placed; c += 2) {
                    if (w === 1) {
                        for (const [dx, dy] of quarters) {
                            if (free(r + dy, c + dx)) {
                                take(r + dy, c + dx, 1, 1)
                                placed = true
                                break
                            }
                        }
                    } else if (fits(r, c, w, h)) {
                        take(r, c, w, h)
                        placed = true
                    }
                }
            }
        }
        return out
    }
    // the order the tiles show in: the pins' indexes (changes while a tile is dragged)
    property var order: []
    onPinsChanged: order = pins.map((_, i) => i)
    Component.onCompleted: order = pins.map((_, i) => i)
    // [{ col, row, w, h }] per pin (by its index in pins), in the order shown
    readonly property var cells: {
        const ord = order.length === pins.length ? order : pins.map((_, i) => i)
        const packed = pack(ord.map(i => pins[i]))
        const out = []
        ord.forEach((pin, k) => out[pin] = packed[k])
        return out
    }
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

    // ---- edit mode (hold a tile) ----
    // the tile picked: it can be unpinned, resized, dragged, its live tile turned off; the
    // others shrink back a little. A tap on another tile picks it, a tap beside them or back
    // ends it.
    property int editIndex: -1
    readonly property bool editing: editIndex >= 0
    property bool liveMenuOpen: false
    onEditIndexChanged: liveMenuOpen = false
    function endEditing() { editIndex = -1 }
    onLiveChanged: if (!live) endEditing()
    property bool tileDragging: false
    // while dragging near Start's top or bottom edge it scrolls, faster nearer the edge
    property real dragStartContentY: 0
    property real dragFingerY: 0                  // in Start's (the viewport's) coordinates
    Timer {
        interval: 16
        repeat: true
        running: start.tileDragging
        onTriggered: {
            const zone = 64, fastest = 14
            const y = start.dragFingerY
            let speed = 0
            if (y < zone)
                speed = -fastest * Math.min(1, (zone - y) / zone)
            else if (y > start.height - zone)
                speed = fastest * Math.min(1, (y - start.height + zone) / zone)
            if (speed === 0)
                return
            const bottom = Math.max(0, start.contentHeight - start.height)
            start.contentY = Math.max(0, Math.min(bottom, start.contentY + speed))
        }
    }

    // dragging: the tiles make room as the dragged one goes over them
    property int lastHover: -1
    function dragOver(index, p) {
        let hover = -1
        for (let j = 0; j < pins.length; j++) {
            const c = cells[j]
            if (j === index || !c)
                continue
            const x = c.col * step, y = c.row * step
            const w = c.w * unit + (c.w - 1) * Theme.tileGutter
            const h = c.h * unit + (c.h - 1) * Theme.tileGutter
            if (p.x >= x && p.x < x + w && p.y >= y && p.y < y + h) {
                hover = j
                break
            }
        }
        if (hover === lastHover)
            return
        lastHover = hover
        if (hover < 0)
            return
        const o = order.slice()
        const to = o.indexOf(hover)
        o.splice(o.indexOf(index), 1)
        o.splice(to, 0, index)
        order = o
    }
    function drop(index) {
        lastHover = -1
        if (order.every((pin, k) => pin === k))
            return
        const o = order
        // after the drop's own handlers are done: the tiles are made again from the new pins
        Qt.callLater(() => {
            start.reorder(o)
            start.editIndex = o.indexOf(index)
        })
    }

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

    // a tap beside the tiles ends edit mode
    MouseArea {
        width: start.width
        height: start.contentHeight
        enabled: start.editing
        onClicked: start.endEditing()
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
            id: tiles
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
                live: start.live && !start.leaving && !start.hiddenForLock && !start.editing
                liveEnabled: modelData.live !== false

                // edit mode
                readonly property bool picked: start.editIndex === index
                draggable: picked
                z: dragging ? 2 : picked ? 1 : 0
                scale: start.editing && !picked ? 0.9 : 1
                opacity: start.editing && !picked ? 0.75 : 1
                Behavior on scale { NumberAnimation { duration: Theme.durationNormal; easing.type: Theme.easing } }
                Behavior on x { enabled: start.editing; NumberAnimation { duration: 200; easing.type: Theme.easing } }
                Behavior on y { enabled: start.editing; NumberAnimation { duration: 200; easing.type: Theme.easing } }
                onDragCenterChanged: if (dragging) start.dragOver(index, dragCenter)
                onDropped: start.drop(index)
                dragShift: dragging ? start.contentY - start.dragStartContentY : 0
                onDraggingChanged: {
                    if (dragging)
                        start.dragStartContentY = start.contentY
                    start.tileDragging = dragging
                }
                onFingerSceneChanged: if (dragging) start.dragFingerY = start.mapFromItem(null, fingerScene.x, fingerScene.y).y

                onClicked: {
                    if (start.editing)
                        start.editIndex = picked ? -1 : index
                    else if (app.exec)
                        start.launchWithTurnstile(app, index)
                }
                onHeld: {
                    if (start.editing)
                        return
                    Haptics.vibrate(15)
                    start.editIndex = index
                }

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

    // the picked tile's buttons, on its corners: unpin, resize, and its live tile's menu
    Item {
        id: editControls
        readonly property var cell: start.editing ? start.cells[start.editIndex] || null : null
        visible: cell !== null && !start.tileDragging
        x: grid.x + (cell ? cell.col * start.step : 0)
        y: grid.y + (cell ? cell.row * start.step : 0)
        width: cell ? cell.w * start.unit + (cell.w - 1) * Theme.tileGutter : 0
        height: cell ? cell.h * start.unit + (cell.h - 1) * Theme.tileGutter : 0
        z: 3
        readonly property var pin: start.editing ? start.pins[start.editIndex] : null
        readonly property string nextSize: pin ? ({ medium: "wide", wide: "small", small: "medium" })[pin.size] || "medium" : ""
        readonly property bool canBeLive: pin !== null && (start.liveContentFor(pin.appId) !== null
                                                           || !pin.appId.startsWith("apollo-"))

        component CornerButton: Rectangle {
            id: button
            property string glyph
            property real glyphRotation: 0
            signal clicked()
            width: 32; height: 32; radius: 16
            color: Theme.foreground
            Glyph {
                anchors.centerIn: parent
                width: 18; height: 18
                name: button.glyph
                color: Theme.background
                stroke: 2
                rotation: button.glyphRotation
            }
            MouseArea {
                anchors.fill: parent
                anchors.margins: -6
                onClicked: button.clicked()
            }
        }
        CornerButton {
            // kept on screen at the right edge
            x: Math.min(parent.width - width / 2, start.width - parent.x - width - 2)
            y: -height / 2
            glyph: "unpin"
            onClicked: {
                const i = start.editIndex
                start.endEditing()
                start.unpin(i)
            }
        }
        CornerButton {
            x: Math.min(parent.width - width / 2, start.width - parent.x - width - 2)
            y: parent.height - height / 2
            glyph: "arrow"
            // which way the tile grows or shrinks next
            glyphRotation: ({ wide: 0, small: 225, medium: 45 })[editControls.nextSize] || 0
            onClicked: start.resize(start.editIndex)
        }
        CornerButton {
            visible: editControls.canBeLive
            x: Math.max(-width / 2, -parent.x + 2)
            y: parent.height - height / 2
            glyph: "more"
            onClicked: start.liveMenuOpen = !start.liveMenuOpen
        }
        // the live tile menu, under the tile (over it near the bottom of Start)
        Rectangle {
            visible: start.liveMenuOpen && editControls.canBeLive
            x: Math.max(0, -parent.x + Theme.pageMargin)
            y: parent.y + parent.height + 24 + height > start.contentY + start.height
               ? -height - 24 : parent.height + 24
            width: liveText.implicitWidth + 40
            height: 48
            color: Theme.foreground
            Text {
                id: liveText
                anchors.verticalCenter: parent.verticalCenter
                x: 20
                text: editControls.pin && editControls.pin.live === false
                      ? "turn live tile on" : "turn live tile off"
                color: Theme.background
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    start.liveMenuOpen = false
                    start.setLive(start.editIndex, editControls.pin.live === false)
                }
            }
        }
    }

    // "all apps" arrow below the tiles
    Item {
        x: start.width - Theme.pageMargin - width
        y: grid.y + grid.height + 16
        width: allLabel.width + 40
        height: 40
        opacity: start.leaving || start.hiddenForLock || start.editing ? 0 : 1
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
