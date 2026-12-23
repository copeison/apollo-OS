import QtQuick

import "../style"

// Horizontal pages (the Start | all apps panorama). One animated value, `position`, places every
// page, so dragging, flicking and goTo() cannot fight each other (ListView snapping did).
// Children are the pages; each gets the pager's size.
Item {
    id: pager
    default property alias pages: track.data
    property int currentIndex: 0
    readonly property int count: track.children.length
    // 0 = first page, 1 = second page, ... (fractional while moving)
    property real position: currentIndex
    readonly property bool moving: drag.active || settle.running
    property bool interactive: true

    signal pageShown(int index)

    function goTo(index) {
        index = Math.max(0, Math.min(count - 1, index))
        settle.stop()
        settle.from = position
        settle.to = index
        currentIndex = index
        settle.start()
    }

    // no animation (e.g. while an app covers the pages)
    function jumpTo(index) {
        settle.stop()
        currentIndex = Math.max(0, Math.min(count - 1, index))
        position = currentIndex
    }

    clip: true

    Item {
        id: track
        height: pager.height
        width: pager.width * pager.count
        x: -pager.position * pager.width
        onChildrenChanged: {
            for (let i = 0; i < children.length; i++) {
                children[i].x = Qt.binding(() => i * pager.width)
                children[i].width = Qt.binding(() => pager.width)
                children[i].height = Qt.binding(() => pager.height)
            }
        }
    }

    NumberAnimation {
        id: settle
        target: pager
        property: "position"
        duration: Theme.durationNormal
        easing.type: Easing.OutCubic
        onFinished: pager.pageShown(pager.currentIndex)
    }

    // horizontal drag; vertical drags stay with the pages' own Flickables
    DragHandler {
        id: drag
        target: null
        enabled: pager.interactive
        yAxis.enabled: false
        property real startPosition: 0
        onActiveChanged: {
            if (active) {
                settle.stop()
                startPosition = pager.position
                return
            }
            // release: follow a flick, otherwise the nearer page
            const v = -centroid.velocity.x / pager.width
            let target = Math.round(pager.position)
            if (Math.abs(v) > 0.6)
                target = v > 0 ? Math.ceil(startPosition + 0.01) : Math.floor(startPosition - 0.01)
            pager.goTo(target)
        }
        onTranslationChanged: {
            if (!active)
                return
            let p = startPosition - translation.x / pager.width
            // resist past the first and last page
            if (p < 0) p = p / 3
            if (p > pager.count - 1) p = pager.count - 1 + (p - pager.count + 1) / 3
            pager.position = p
        }
    }
}
