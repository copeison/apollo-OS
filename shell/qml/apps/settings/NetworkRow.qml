import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// One network on the Wi-Fi page. Tapping it opens it in place: connect (with a password box for a
// new secured network), or disconnect / forget for the connected or a saved one.
Column {
    id: row
    property string name: ""
    property int signalStrength: 0
    property bool locked: false
    property bool current: false   // wlan0 is on it
    property bool saved: false
    property bool expanded: false
    property bool failed: false
    signal toggled()

    readonly property bool needsPassword: locked && !saved
    readonly property bool connecting: Wifi.status === "connecting" && row.pendingConnect

    property bool pendingConnect: false

    width: parent ? parent.width : 0
    spacing: 8
    bottomPadding: expanded ? 12 : 0

    function join() {
        failed = false
        pendingConnect = true
        if (needsPassword) {
            if (password.text.length < 8) {
                failed = true
                return
            }
            Wifi.connectWithPassword(name, password.text)
        } else {
            Wifi.connectTo(name)
        }
        password.text = ""
        password.focus = false
        Qt.inputMethod.hide()
    }

    onExpandedChanged: {
        if (!expanded) {
            password.text = ""
            password.focus = false
            failed = false
        }
    }
    Connections {
        target: Wifi
        function onConnectFailed(ssid) {
            if (ssid === row.name) {
                row.failed = true
                row.pendingConnect = false
            }
        }
        function onChanged() {
            if (Wifi.connectedSsid === row.name)
                row.pendingConnect = false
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
        SignalGlyph {
            id: icon
            anchors.verticalCenter: parent.verticalCenter
            strength: row.signalStrength
            secured: row.locked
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
                text: row.current ? (row.locked ? "Connected, secured" : "Connected")
                    : row.connecting ? "Connecting…"
                    : row.saved ? "Saved" : row.locked ? "Secured" : "Open"
                color: row.current ? Theme.accent : Theme.subtle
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

    Text {
        visible: row.expanded && row.needsPassword && !row.current
        text: "Enter the network security key"
        color: Theme.foreground
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontCaption + 1
    }
    Rectangle {
        visible: row.expanded && row.needsPassword && !row.current
        width: parent.width
        height: 36
        color: password.activeFocus ? Theme.foreground : "transparent"
        border.color: Theme.subtle
        border.width: password.activeFocus ? 0 : 1
        TextInput {
            id: password
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 56
            verticalAlignment: TextInput.AlignVCenter
            clip: true
            echoMode: reveal.checked ? TextInput.Normal : TextInput.Password
            color: activeFocus ? Theme.background : Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
            inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText | Qt.ImhSensitiveData
                | (reveal.checked ? 0 : Qt.ImhHiddenText)
            onAccepted: row.join()
        }
        Text {
            id: reveal
            property bool checked: false
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: checked ? "hide" : "show"
            color: password.activeFocus ? "#99000000" : Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
            MouseArea {
                anchors.fill: parent
                anchors.margins: -10
                onClicked: reveal.checked = !reveal.checked
            }
        }
    }
    Note {
        visible: row.expanded && row.failed
        text: row.needsPassword || !row.saved
            ? "Couldn't connect. Check the security key (8 characters or more) and try again."
            : "Couldn't connect to this network."
    }
    Row {
        visible: row.expanded
        spacing: 12
        WpButton {
            visible: !row.current
            enabled: !row.connecting
            text: row.connecting ? "connecting" : "connect"
            onClicked: row.join()
        }
        WpButton {
            visible: row.current
            text: "disconnect"
            onClicked: Wifi.disconnect()
        }
        WpButton {
            visible: row.saved
            text: "forget"
            onClicked: Wifi.forget(row.name)
        }
    }
}
