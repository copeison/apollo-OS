import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// One device on the Bluetooth page. Tapping it opens it in place: connect (pairing first if
// needed), or disconnect / forget for a connected or paired one.
Column {
    id: row
    property string path: ""
    property string name: ""
    property string kind: ""
    property bool paired: false
    property bool connected: false
    property string busy: ""
    property bool expanded: false
    property string error: ""
    signal toggled()

    width: parent ? parent.width : 0
    spacing: 8
    bottomPadding: expanded ? 12 : 0

    onExpandedChanged: if (!expanded) error = ""
    Connections {
        target: Bluetooth
        function onFailed(name, message) {
            if (name === row.name)
                row.error = message
        }
    }

    Item {
        width: parent.width
        height: 56

        Rectangle {
            anchors.fill: parent
            anchors.leftMargin: -Theme.pageMargin
            anchors.rightMargin: -Theme.pageMargin
            color: Theme.pressed
            visible: area.pressed
        }
        Glyph {
            id: icon
            anchors.verticalCenter: parent.verticalCenter
            width: 24
            height: 24
            name: row.kind.indexOf("audio") === 0 ? "headphones" : "bluetooth"
            color: row.connected ? Theme.accent : Theme.foreground
        }
        Column {
            anchors.left: icon.right
            anchors.leftMargin: 16
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            Text {
                width: parent.width
                elide: Text.ElideRight
                text: row.name
                color: Theme.foreground
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody + 2
            }
            Text {
                width: parent.width
                elide: Text.ElideRight
                text: row.busy === "pairing" ? "Pairing…"
                    : row.busy === "connecting" ? "Connecting…"
                    : row.busy === "disconnecting" ? "Disconnecting…"
                    : row.connected ? "Connected"
                    : row.paired ? "Paired" : "Not paired"
                color: row.connected ? Theme.accent : Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontCaption
            }
        }
        MouseArea {
            id: area
            anchors.fill: parent
            onClicked: row.toggled()
        }
    }

    Note {
        visible: row.expanded && row.error.length > 0
        text: "That didn't work: " + row.error
    }
    Row {
        visible: row.expanded
        spacing: 12
        WpButton {
            visible: !row.connected
            enabled: row.busy === ""
            text: row.paired ? "connect" : "pair"
            onClicked: {
                row.error = ""
                Bluetooth.connectDevice(row.path)
            }
        }
        WpButton {
            visible: row.connected
            enabled: row.busy === ""
            text: "disconnect"
            onClicked: Bluetooth.disconnectDevice(row.path)
        }
        WpButton {
            visible: row.paired
            enabled: row.busy === ""
            text: "forget"
            onClicked: Bluetooth.forget(row.path)
        }
    }
}
