import QtQuick
import Ginna.Shell

import "../style"

// Asks for a PIN (a row of dots over a PIN pad) or a password (a hidden text box and the on-screen
// keyboard). With `autoLength` > 0 a PIN is submitted as soon as it has that many digits.
// submitted(secret); cancelled() from the cancel link. `message` shows under the entry (a wrong
// try, or the wait after too many).
Item {
    id: entry
    property string mode: "pin"         // "pin" or "password"
    property string title: ""
    property string message: ""
    property int autoLength: 0
    property bool cancellable: true
    property bool busy: false
    signal submitted(string secret)
    signal cancelled()

    property string pin: ""

    function clear() {
        pin = ""
        field.text = ""
    }
    // focus for the keyboard (password); the PIN pad needs none
    function begin() {
        clear()
        if (mode === "password")
            field.forceActiveFocus()
    }
    function submit(secret) {
        if (busy || secret.length === 0)
            return
        submitted(secret)
    }

    Column {
        id: top
        x: Theme.pageMargin
        y: 40
        width: parent.width - 2 * Theme.pageMargin
        spacing: 14

        Text {
            width: parent.width
            text: entry.title
            color: Theme.foreground
            font.family: Theme.fontLight
            font.pixelSize: Theme.fontTitle + 4
            wrapMode: Text.Wrap
        }

        // PIN: a square per digit typed (an empty one for each still missing, when the length is known)
        Row {
            visible: entry.mode === "pin"
            height: 22
            spacing: 10
            Repeater {
                model: Math.max(entry.pin.length, entry.autoLength)
                Rectangle {
                    required property int index
                    width: 16
                    height: 16
                    anchors.verticalCenter: parent.verticalCenter
                    color: index < entry.pin.length ? Theme.foreground : "transparent"
                    border.color: Theme.foreground
                    border.width: 2
                }
            }
        }

        // password: a hidden text box
        Rectangle {
            visible: entry.mode === "password"
            width: parent.width
            height: 40
            color: Theme.foreground
            border.color: field.activeFocus ? Theme.accent : Theme.foreground
            border.width: 2
            TextInput {
                id: field
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                verticalAlignment: TextInput.AlignVCenter
                echoMode: TextInput.Password
                passwordCharacter: "\u2022"
                color: Theme.background
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody + 2
                inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                enabled: !entry.busy
                onAccepted: entry.submit(text)
            }
        }

        Text {
            width: parent.width
            visible: text.length > 0
            text: entry.busy ? "checking…" : entry.message
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption + 1
            wrapMode: Text.Wrap
        }

        Text {
            visible: entry.cancellable
            text: "cancel"
            color: Theme.accent
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
            MouseArea {
                anchors.fill: parent
                anchors.margins: -10
                onClicked: entry.cancelled()
            }
        }
    }

    PinPad {
        visible: entry.mode === "pin"
        enabled: !entry.busy
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 12
        showEnter: entry.autoLength === 0
        onDigit: (d) => {
            if (entry.pin.length >= 16)
                return
            entry.pin += d
            if (entry.autoLength > 0 && entry.pin.length === entry.autoLength)
                entry.submit(entry.pin)
        }
        onBackspace: entry.pin = entry.pin.slice(0, -1)
        onEnter: entry.submit(entry.pin)
    }
}
