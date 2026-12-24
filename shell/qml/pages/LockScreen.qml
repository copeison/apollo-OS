import QtQuick
import Ginna.Shell

import "../style"
import "../components"

// The lock screen, Windows 10 Mobile style: the time large and the date under it at the lower
// left, and the apps with notifications (icon and count) below. Swipe up to unlock: the screen
// follows the finger and goes up if flicked or lifted far enough, else drops back; a tap nudges it
// up a little to show how. The background is the accent colour until lock screen backgrounds
// arrive.
Item {
    id: lock
    property bool locked: true
    property real lift: 0           // 0: covering the screen, 1: gone above it
    signal unlocked()

    function lockNow() {
        liftAnimation.stop()
        nudge.stop()
        lift = 0
        locked = true
    }

    visible: locked
    clip: true

    NumberAnimation {
        id: liftAnimation
        target: lock
        property: "lift"
        duration: Theme.durationNormal
        easing.type: Theme.easing
        onFinished: {
            if (lock.lift >= 1) {
                lock.locked = false
                lock.unlocked()
            }
        }
    }
    SequentialAnimation {
        id: nudge
        NumberAnimation { target: lock; property: "lift"; to: 0.06; duration: 150; easing.type: Easing.OutCubic }
        NumberAnimation { target: lock; property: "lift"; to: 0; duration: 350; easing.type: Easing.OutBounce }
    }

    Item {
        id: sheet
        width: parent.width
        height: parent.height
        y: -height * lock.lift

        Rectangle {
            anchors.fill: parent
            color: Qt.darker(Theme.accent, 1.8)
        }

        Column {
            id: clock
            x: Theme.pageMargin + 8
            anchors.bottom: status.top
            anchors.bottomMargin: 28
            Text {
                id: time
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: Theme.fontLockTime
            }
            Text {
                id: date
                x: 4
                color: Theme.foreground
                font.family: Theme.fontSemilight
                font.pixelSize: Theme.fontTitle
            }
        }

        // apps with notifications: icon and count
        Row {
            id: status
            x: Theme.pageMargin + 12
            anchors.bottom: parent.bottom
            anchors.bottomMargin: Theme.navBarHeight + 24
            spacing: 18
            Repeater {
                model: Notifications.apps
                Row {
                    required property var modelData
                    spacing: 6
                    NotificationIcon {
                        width: 24
                        height: 24
                        color: "transparent"
                        icon: modelData.icon
                        desktopEntry: modelData.desktopEntry
                        appName: modelData.appName
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.count
                        color: Theme.foreground
                        font.family: Theme.fontSemibold
                        font.pixelSize: Theme.fontBody
                    }
                }
            }
        }
    }

    Timer {
        interval: 1000
        running: lock.visible
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            const now = new Date()
            time.text = Qt.formatTime(now, Theme.timeFormat)
            date.text = Qt.formatDate(now, "dddd, MMMM d")
        }
    }

    // on the lock item, which does not move: the finger in a fixed frame
    MouseArea {
        anchors.fill: parent
        property real startY: 0
        property real lastY: 0
        property real lastTime: 0
        property real velocity: 0
        property bool dragging: false
        onPressed: (mouse) => {
            liftAnimation.stop()
            nudge.stop()
            startY = lastY = mouse.y
            lastTime = Date.now()
            velocity = 0
            dragging = false
        }
        onPositionChanged: (mouse) => {
            const now = Date.now()
            if (now > lastTime)
                velocity = (mouse.y - lastY) / (now - lastTime) * 1000
            lastY = mouse.y
            lastTime = now
            if (!dragging && startY - mouse.y > 12)
                dragging = true
            if (dragging)
                lock.lift = Math.max(0, (startY - mouse.y) / lock.height)
        }
        onReleased: {
            if (!dragging) {
                nudge.start()
                return
            }
            liftAnimation.to = velocity < -500 || lock.lift > 0.3 ? 1 : 0
            liftAnimation.restart()
        }
        onCanceled: {
            liftAnimation.to = 0
            liftAnimation.restart()
        }
    }
}
