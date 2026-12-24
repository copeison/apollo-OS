import QtQuick

import "../style"

// Notification toasts, Windows 10 Mobile style: a banner over the top of the screen with the app
// icon on an accent tile, the title and one line of text. It slides down, stays a few seconds and
// slides back up; toasts that arrive meanwhile wait their turn. Tap: activated(); swipe right:
// dismissed(); either way, or when it times out, finished() once it is off screen.
Item {
    id: toast
    height: Theme.toastHeight

    signal activated(var notification)
    signal dismissed(var notification)
    signal finished(var notification)

    property var queue: []
    property var current: null
    property bool shown: false

    function show(notification) {
        queue = queue.concat([notification])
        if (!current)
            next()
    }
    function next() {
        if (!queue.length) {
            current = null
            return
        }
        current = queue[0]
        queue = queue.slice(1)
        banner.x = 0
        shown = true
        const n = current
        hideTimer.interval = n.timeout > 0 ? n.timeout
                           : n.urgency === 2 ? Theme.toastCriticalTime : Theme.toastTime
        hideTimer.restart()
    }
    function hide() {
        hideTimer.stop()
        shown = false
    }

    Timer {
        id: hideTimer
        onTriggered: toast.hide()
    }

    Item {
        id: slider
        width: parent.width
        height: parent.height
        y: toast.shown ? 0 : -height
        visible: toast.current !== null
        Behavior on y {
            NumberAnimation {
                duration: Theme.durationNormal
                easing.type: Theme.easing
                onRunningChanged: {
                    if (!running && !toast.shown && toast.current) {
                        const done = toast.current
                        toast.current = null
                        toast.finished(done)
                        toast.next()
                    }
                }
            }
        }

        Rectangle {
            id: banner
            width: parent.width
            height: parent.height
            color: Theme.toastBackground
            Behavior on x {
                enabled: !swipe.active
                NumberAnimation { duration: Theme.durationFast; easing.type: Theme.easing }
            }

            NotificationIcon {
                id: iconTile
                x: Theme.pageMargin
                anchors.verticalCenter: parent.verticalCenter
                anchors.verticalCenterOffset: Theme.statusBarHeight / 2
                icon: toast.current ? toast.current.icon : ""
                desktopEntry: toast.current ? toast.current.desktopEntry : ""
                appName: toast.current ? toast.current.appName : ""
            }
            Column {
                anchors.left: iconTile.right
                anchors.leftMargin: 10
                anchors.right: parent.right
                anchors.rightMargin: Theme.pageMargin
                anchors.verticalCenter: iconTile.verticalCenter
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: toast.current ? (toast.current.summary || toast.current.appName) : ""
                    color: Theme.foreground
                    font.family: Theme.fontSemibold
                    font.pixelSize: Theme.fontBody
                }
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    maximumLineCount: 1
                    textFormat: Text.PlainText
                    visible: text.length > 0
                    text: toast.current ? toast.current.body.replace(/\n/g, " ") : ""
                    color: Theme.subtle
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption + 1
                }
            }

            TapHandler {
                onTapped: {
                    const n = toast.current
                    toast.hide()
                    toast.activated(n)
                }
            }
            DragHandler {
                id: swipe
                target: null
                xAxis.enabled: true
                yAxis.enabled: false
                onActiveChanged: {
                    if (active) {
                        hideTimer.stop()
                    } else if (banner.x > banner.width / 3) {
                        // swiped away: off to the right, then gone
                        banner.x = banner.width
                        const n = toast.current
                        toast.dismissed(n)
                        toast.hide()
                    } else {
                        banner.x = 0
                        hideTimer.restart()
                    }
                }
                onTranslationChanged: banner.x = Math.max(0, translation.x)
            }
        }
    }
}
