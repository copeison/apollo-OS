import QtQuick
import Ginna.Shell

import "../style"
import "../components"

// The action center, pulled down from the status bar: the date, quick actions and the
// notifications grouped by app (tap to open, swipe right to dismiss, clear all). `openness` is
// 0 (closed) to 1 (open); the shell drives it while a finger drags and calls settle() on release.
Item {
    id: center
    property real openness: 0
    readonly property bool isOpen: openness > 0
    property bool wifiUp: false

    signal notificationActivated(var notification)
    signal wifiToggled()

    function open() { settle(1) }
    function close() { settle(0) }
    // finger released: open or close by where it is and which way it was moving
    function release(velocity) {
        settle(Math.abs(velocity) > 300 ? (velocity > 0 ? 1 : 0) : openness > 0.4 ? 1 : 0)
    }
    function settle(target) {
        settleAnimation.to = target
        settleAnimation.restart()
    }
    function dragTo(value) {
        settleAnimation.stop()
        openness = Math.max(0, Math.min(1, value))
    }

    visible: isOpen
    // the panel slides in from above: kept off the status bar, which fades on its own
    clip: true
    NumberAnimation {
        id: settleAnimation
        target: center
        property: "openness"
        duration: Theme.durationNormal
        easing.type: Theme.easing
    }

    // everything behind is dimmed, takes no touches while the center is out, and closes it on a
    // tap (a MouseArea: pointer handlers would let the touch through to what is behind)
    Rectangle {
        anchors.fill: parent
        color: "black"
        opacity: center.openness * 0.5
    }
    MouseArea {
        anchors.fill: parent
        onClicked: center.close()
    }

    Rectangle {
        id: panel
        width: parent.width
        height: parent.height
        y: -height * (1 - center.openness)
        color: Theme.actionCenterBackground

        // the panel's background: takes the touches its controls do not, and a swipe up anywhere on
        // it closes the center like the handle at the bottom
        MouseArea {
            id: background
            anchors.fill: parent
            preventStealing: true
            property real startY: 0
            property real lastY: 0
            property real lastTime: 0
            property real velocity: 0
            property bool dragging: false
            // the finger in the center's frame: the panel (and this area) moves with it
            function fingerY(mouse) { return mouse.y + panel.y }
            onPressed: (mouse) => {
                startY = lastY = fingerY(mouse)
                lastTime = Date.now()
                velocity = 0
                dragging = false
            }
            onPositionChanged: (mouse) => {
                const y = fingerY(mouse)
                const now = Date.now()
                if (now > lastTime)
                    velocity = (y - lastY) / (now - lastTime) * 1000
                lastY = y
                lastTime = now
                if (!dragging && startY - y > 12)
                    dragging = true
                if (dragging)
                    center.dragTo(1 + Math.min(0, y - startY) / panel.height)
            }
            onReleased: if (dragging) center.release(velocity)
            onCanceled: if (dragging) center.release(0)
        }

        Text {
            id: date
            x: Theme.pageMargin
            y: 12
            text: Qt.formatDate(new Date(), "dddd, MMMM d")
            color: Theme.foreground
            font.family: Theme.fontSemilight
            font.pixelSize: Theme.fontBody
        }

        Grid {
            id: quickActions
            x: Theme.pageMargin
            anchors.top: date.bottom
            anchors.topMargin: 12
            columns: 4
            spacing: Theme.tileGutter
            readonly property real tileWidth: (center.width - 2 * Theme.pageMargin - 3 * spacing) / 4
            QuickAction {
                width: quickActions.tileWidth
                height: 56
                glyph: center.wifiUp ? "wifi" : "wifioff"
                label: "Wi-Fi"
                on: center.wifiUp
                onToggled: center.wifiToggled()
            }
            QuickAction {
                width: quickActions.tileWidth
                height: 56
                enabled: Bluetooth.available
                glyph: "bluetooth"
                label: "Bluetooth"
                on: Bluetooth.enabled
                onToggled: Bluetooth.enabled = !Bluetooth.enabled
            }
        }

        // brightness
        Item {
            id: brightness
            x: Theme.pageMargin
            anchors.top: quickActions.bottom
            anchors.topMargin: 8
            width: center.width - 2 * Theme.pageMargin
            height: 40
            visible: Backlight.writable
            Glyph {
                id: sun
                anchors.verticalCenter: parent.verticalCenter
                width: 20
                height: 20
                name: "display"
            }
            WpSlider {
                anchors.left: sun.right
                anchors.leftMargin: 12
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                value: Backlight.brightness
                onMoved: (v) => Backlight.brightness = v
            }
        }

        // what the Music app is playing
        MediaControls {
            id: media
            x: Theme.pageMargin
            anchors.top: brightness.visible ? brightness.bottom : quickActions.bottom
            anchors.topMargin: visible ? 8 : 0
            width: center.width - 2 * Theme.pageMargin
            height: implicitHeight
        }

        Item {
            id: listHeader
            anchors.top: media.bottom
            anchors.topMargin: 16
            width: parent.width
            height: 32
            Text {
                x: Theme.pageMargin
                anchors.verticalCenter: parent.verticalCenter
                text: Notifications.count ? "notifications" : "no new notifications"
                color: Notifications.count ? Theme.foreground : Theme.subtle
                font.family: Theme.fontSemilight
                font.pixelSize: Theme.fontBody
            }
            Text {
                anchors.right: parent.right
                anchors.rightMargin: Theme.pageMargin
                anchors.verticalCenter: parent.verticalCenter
                visible: Notifications.count > 0
                text: "clear all"
                color: Theme.foreground
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontCaption + 1
                TapHandler {
                    margin: 10
                    onTapped: Notifications.clear()
                }
            }
        }

        ListView {
            id: list
            anchors.top: listHeader.bottom
            // only as tall as its notifications: the space below is the panel's (swipe up to close)
            height: Math.min(contentHeight, handle.y - y)
            width: parent.width
            clip: true
            model: Notifications
            boundsBehavior: Flickable.StopAtBounds

            section.property: "appName"
            section.delegate: Text {
                required property string section
                x: Theme.pageMargin
                height: 28
                verticalAlignment: Text.AlignBottom
                text: section
                color: Theme.accent
                font.family: Theme.fontSemibold
                font.pixelSize: Theme.fontCaption
            }

            delegate: NotificationItem {
                id: entry
                required property int notificationId
                required property string desktopEntry
                required property string icon
                required property var actions
                required property string appName
                required property string summary
                required property string body
                required property date time
                width: list.width
                iconSource: icon
                appEntry: desktopEntry
                appLabel: appName
                heading: summary || appName
                message: body
                postedAt: time
                onDismissed: Notifications.dismiss(notificationId)
                onActivated: center.notificationActivated({
                    id: notificationId, desktopEntry: desktopEntry, actions: actions
                })
            }
        }

        // the bottom edge: drag it up to close
        Item {
            id: handle
            anchors.bottom: parent.bottom
            width: parent.width
            height: 28
            Rectangle {
                anchors.centerIn: parent
                width: 36
                height: 3
                radius: 1.5
                color: Theme.subtle
            }
            DragHandler {
                target: null
                xAxis.enabled: false
                onTranslationChanged: if (active) center.dragTo(1 + translation.y / panel.height)
                onActiveChanged: if (!active) center.release(centroid.velocity.y)
            }
        }
    }
}
