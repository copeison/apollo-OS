import QtQuick

import "../style"
import "live"

// A Start tile: accent square with the app icon (or its initial) and, from medium size up,
// the name in the bottom-left corner. Tilts towards the touch point while pressed.
//
// Live tiles: from medium size up a tile slides its faces up one after another, every few
// seconds while Start is on screen (`live`): the icon face, then the faces of its liveContent
// (an Item of LiveFaces, like live/PhotosLive) and its app's newest notification. The count of
// the app's notifications shows in the bottom-right corner at every size.
Item {
    id: tile
    property string label
    property url icon
    property string size: "medium"          // small (1x1), medium (2x2), wide (4x2)
    property color tileColor: Theme.accent
    // tile picture: the part of `picture` (pictureSize big) under the tile, which is at
    // pictureOffset on it
    property url picture: ""
    property size pictureSize
    property point pictureOffset
    // live tile
    property Component liveContent: null
    property var notification: null         // { count, summary, body }: the app's newest
    property bool live: false               // Start is on screen: the faces may turn
    property bool liveEnabled: true         // the live tile is on (Start's edit mode)
    // Start's edit mode: it can be dragged to another place; dropped(point) with its centre,
    // in its parent's coordinates
    property bool draggable: false
    readonly property bool dragging: area.dragging
    signal dropped(point center)
    // how far its parent has scrolled since the drag began: it stays under the finger
    property real dragShift: 0
    // where its centre is while being dragged, in its parent's coordinates
    readonly property point dragCenter: Qt.point(area.startX + area.dx + width / 2,
                                                 area.startY + area.dy + dragShift + height / 2)
    // the finger while dragging, in scene coordinates
    readonly property point fingerScene: area.fingerScene
    readonly property int badge: notification ? notification.count : 0
    signal clicked()
    signal held()

    // ---- turning the faces ----
    property Item current: front

    function availableFaces() {
        const faces = []
        if (content.item) {
            for (const child of content.item.children) {
                if (child.isLiveFace && child.ready)
                    faces.push(child)
            }
        }
        if (notificationFace.ready)
            faces.push(notificationFace)
        const showFront = !content.item || content.item.showFront !== false || !faces.length
        return showFront ? [front].concat(faces) : faces
    }
    function turn() {
        const faces = availableFaces()
        const next = faces[(faces.indexOf(current) + 1) % faces.length]
        if (next !== current)
            showFace(next, true)
    }
    function showFace(next, animate) {
        if (slide.running) {
            slide.complete()
            park(slideOut.target)
        }
        const old = current
        current = next
        if (animate) {
            slideOut.target = old
            slideIn.target = next
            slide.restart()
        } else {
            next.y = 0
            park(old)
        }
    }
    // below the tile, waiting for its turn
    function park(face) {
        if (!face || face === current || face.y === face.height)
            return
        face.y = face.height
        face.retired()
    }
    // straight back to the icon face (it went small, its live content went away)
    function reset() {
        if (current !== front)
            showFace(front, false)
    }

    onSizeChanged: if (size === "small") reset()
    onLiveEnabledChanged: if (!liveEnabled) reset()
    onHeightChanged: {
        if (slide.running) {
            slide.complete()
            park(slideOut.target)
        }
        for (const f of [front, notificationFace].concat(content.item ? Array.from(content.item.children) : []))
            if (f.isLiveFace)
                f.y = f === current ? 0 : f.height
    }
    onLiveChanged: if (live && availableFaces().indexOf(current) < 0) reset()

    Timer {
        // a little different for every tile, so they don't all turn at once
        interval: 5000 + Math.random() * 5000
        repeat: true
        running: tile.live && tile.liveEnabled && tile.size !== "small"
        onTriggered: {
            interval = 5000 + Math.random() * 5000
            tile.turn()
        }
    }
    ParallelAnimation {
        id: slide
        NumberAnimation {
            id: slideOut
            property: "y"
            to: -tile.height
            duration: 700
            easing.type: Easing.OutQuint
        }
        NumberAnimation {
            id: slideIn
            property: "y"
            from: tile.height
            to: 0
            duration: 700
            easing.type: Easing.OutQuint
        }
        onFinished: tile.park(slideOut.target)
    }

    Rectangle {
        id: face
        anchors.fill: parent
        color: tile.picture != "" ? "transparent" : tile.tileColor
        antialiasing: true
        clip: true

        Image {
            x: -tile.pictureOffset.x
            y: -tile.pictureOffset.y
            width: tile.pictureSize.width
            height: tile.pictureSize.height
            visible: tile.picture != ""
            source: tile.picture
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
        }

        LiveFace {
            id: front
            y: 0
            Image {
                id: img
                anchors.centerIn: parent
                anchors.verticalCenterOffset: tile.size === "small" ? 0 : -6
                width: tile.size === "small" ? parent.width * 0.5 : Math.min(parent.width, parent.height) * 0.42
                height: width
                source: tile.icon
                sourceSize: Qt.size(width * 2, height * 2)
                fillMode: Image.PreserveAspectFit
                smooth: true
                visible: status === Image.Ready
            }
            Text {
                anchors.centerIn: img
                visible: !img.visible
                text: tile.label.length ? tile.label[0].toUpperCase() : ""
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: img.height * 0.9
            }
        }

        Loader {
            id: content
            anchors.fill: parent
            active: tile.liveContent !== null && tile.size !== "small" && tile.liveEnabled
            sourceComponent: tile.liveContent
            onItemChanged: if (!item) tile.reset()
        }

        // the app's newest notification
        LiveFace {
            id: notificationFace
            ready: tile.size !== "small" && tile.liveEnabled && tile.notification !== null
                   && ((tile.notification.summary || "") !== "" || (tile.notification.body || "") !== "")
            onReadyChanged: if (!ready && tile.current === notificationFace) tile.reset()
            Column {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 8
                spacing: 2
                Text {
                    width: parent.width
                    text: tile.notification ? tile.notification.summary || "" : ""
                    visible: text !== ""
                    color: Theme.foreground
                    font.family: Theme.fontSemibold
                    font.pixelSize: Theme.fontBody
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: tile.notification ? tile.notification.body || "" : ""
                    visible: text !== ""
                    color: Theme.foreground
                    opacity: 0.8
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontTile
                    wrapMode: Text.Wrap
                    // leave the bottom line for the name
                    maximumLineCount: Math.max(1, Math.floor((notificationFace.height - 52) / 15))
                    elide: Text.ElideRight
                }
            }
        }

        Text {
            visible: tile.size !== "small" && !tile.current.hideLabel
            anchors.left: parent.left
            anchors.right: badgeText.visible ? badgeText.left : parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 6
            text: tile.label
            elide: Text.ElideRight
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontTile
        }
        Text {
            id: badgeText
            visible: tile.badge > 0
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: tile.size === "small" ? 3 : 6
            text: tile.badge > 99 ? "99+" : tile.badge
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: tile.size === "small" ? Theme.fontCaption - 1 : Theme.fontTile
        }

        transform: [
            // dragged: it follows the finger from where it was picked up, wherever its own
            // place moves to as the others make room
            Translate {
                x: area.dragging ? area.startX + area.dx - tile.x : 0
                y: area.dragging ? area.startY + area.dy + tile.dragShift - tile.y : 0
            },
            // tilt: rotate away from the press point
            Rotation {
                id: tilt
                origin.x: face.width / 2
                origin.y: face.height / 2
                axis { x: 0; y: 0; z: 0 }
                angle: 0
                Behavior on angle { NumberAnimation { duration: Theme.durationFast } }
            }
        ]
        scale: area.pressed ? 0.97 : 1
        Behavior on scale { NumberAnimation { duration: Theme.durationFast } }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        preventStealing: tile.draggable
        // dragging (in scene coordinates, which don't move with the tile)
        property bool dragging: false
        property bool moved: false              // dragged since the press: no click, no hold
        property point pressScene
        property point fingerScene
        property real startX
        property real startY
        property real dx
        property real dy
        onPressed: (m) => {
            pressScene = mapToItem(null, m.x, m.y)
            moved = false
            const dx = (m.x - width / 2) / (width / 2), dy = (m.y - height / 2) / (height / 2)
            tilt.axis.x = -dy; tilt.axis.y = dx
            tilt.angle = tile.draggable ? 0 : 10 * Math.min(1, Math.sqrt(dx * dx + dy * dy))
        }
        onPositionChanged: (m) => {
            if (!tile.draggable)
                return
            const p = mapToItem(null, m.x, m.y)
            if (!dragging) {
                if (Math.abs(p.x - pressScene.x) < 8 && Math.abs(p.y - pressScene.y) < 8)
                    return
                startX = tile.x
                startY = tile.y
                tilt.angle = 0
                dragging = true
                moved = true
            }
            dx = p.x - pressScene.x
            dy = p.y - pressScene.y
            fingerScene = p
        }
        onReleased: {
            tilt.angle = 0
            if (dragging) {
                const c = tile.dragCenter
                dragging = false
                tile.dropped(c)
            }
        }
        onCanceled: {
            tilt.angle = 0
            if (dragging) {
                const c = tile.dragCenter
                dragging = false
                tile.dropped(c)
            }
        }
        onClicked: if (!moved) tile.clicked()
        onPressAndHold: if (!moved) tile.held()
    }
}
