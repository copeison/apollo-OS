import QtQuick
import Ginna.Shell

import "../style"

// Top status bar: radio state on the left, clock on the right, both kept clear of the
// panel's rounded corners (the middle stays free for the notch).
Rectangle {
    id: bar
    color: overlay ? "transparent" : Theme.background
    height: Theme.statusBarHeight

    // over a full-screen background (the lock screen): no bar of its own
    property bool overlay: false

    readonly property bool wifiUp: Wifi.status === "connected"

    Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            clock.text = Qt.formatTime(new Date(), Theme.timeFormat)
        }
    }

    Row {
        anchors.left: parent.left
        anchors.leftMargin: Theme.statusBarInset
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        Glyph {
            width: 16; height: 16
            name: bar.wifiUp ? "wifi" : "wifioff"
            color: bar.wifiUp ? Theme.foreground : Theme.subtle
            stroke: 2
        }
        Glyph {
            width: 16; height: 16
            visible: Bluetooth.enabled
            name: "bluetooth"
            color: Bluetooth.connectedName.length ? Theme.foreground : Theme.subtle
            stroke: 2
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: Theme.statusBarInset
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8
        BatteryIcon {
            anchors.verticalCenter: parent.verticalCenter
            visible: Battery.available
            level: Battery.level
            charging: Battery.charging || Battery.state === "full"
        }
        Text {
            id: clock
            anchors.verticalCenter: parent.verticalCenter
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
        }
    }
}
