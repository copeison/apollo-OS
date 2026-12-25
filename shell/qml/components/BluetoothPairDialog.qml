import QtQuick
import Ginna.Shell

import "../style"

// What Bluetooth pairing asks of the user (Bluetooth.pairingRequest), as a Windows Phone
// message box at the top: compare a code, let a device pair, type in its PIN or passkey, or
// type a code on it (a keyboard).
Item {
    id: dialog
    readonly property var request: Bluetooth.pairingRequest
    readonly property string kind: request.kind || ""
    readonly property bool typing: kind === "pin" || kind === "passkey"
    readonly property bool showing: kind === "displayPin" || kind === "displayPasskey"
    readonly property bool wantsKeyboard: visible && typing
    visible: kind !== ""

    onKindChanged: {
        entry.text = ""
        if (typing)
            Qt.callLater(entry.focusInput)
        else
            Qt.inputMethod.hide()
    }
    function answer(accept) {
        Qt.inputMethod.hide()
        Bluetooth.answerPairing(accept, entry.text)
    }

    MouseArea {
        anchors.fill: parent
        Rectangle {
            anchors.fill: parent
            color: "#99000000"
        }
    }
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: content.height + Theme.statusBarHeight + 24
        color: Theme.chrome
        MouseArea { anchors.fill: parent }

        Column {
            id: content
            x: Theme.pageMargin
            y: Theme.statusBarHeight + 12
            width: parent.width - 2 * Theme.pageMargin
            spacing: 10

            Text {
                width: parent.width
                text: dialog.kind === "authorize" ? dialog.request.name + " wants to pair with your phone"
                    : dialog.showing ? "Pair with " + dialog.request.name
                    : "Pair with " + dialog.request.name + "?"
                wrapMode: Text.WordWrap
                color: Theme.foreground
                font.family: Theme.fontSemibold
                font.pixelSize: Theme.fontTitle * 0.8
            }
            Text {
                width: parent.width
                visible: text !== ""
                text: dialog.kind === "confirm" ? "Make sure it shows this code:"
                    : dialog.kind === "authorize" ? "Only pair if you're expecting this."
                    : dialog.kind === "pin" ? "Type its PIN. Many devices use 0000 or 1234."
                    : dialog.kind === "passkey" ? "Type the code it shows."
                    : dialog.showing ? "Type this code on it" + (dialog.kind === "displayPasskey" ? ", then press Enter:" : ":")
                    : ""
                wrapMode: Text.WordWrap
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
            // the code: digits typed on the device so far in the accent
            Text {
                visible: dialog.kind === "confirm" || dialog.showing
                text: {
                    const code = dialog.request.code || ""
                    if (dialog.kind !== "displayPasskey")
                        return code
                    const n = Math.min(code.length, dialog.request.entered || 0)
                    return "<font color='" + Theme.accent + "'>" + code.slice(0, n) + "</font>" + code.slice(n)
                }
                textFormat: dialog.kind === "displayPasskey" ? Text.StyledText : Text.PlainText
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: 40
                font.letterSpacing: 4
            }
            WpTextBox {
                id: entry
                width: parent.width
                visible: dialog.typing
                inputMethodHints: dialog.kind === "passkey" ? Qt.ImhDigitsOnly
                                                            : Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                onAccepted: if (pairButton.enabled) dialog.answer(true)
            }
            Row {
                width: parent.width
                spacing: Theme.pageMargin
                WpButton {
                    id: pairButton
                    width: (parent.width - parent.spacing) / 2
                    visible: !dialog.showing
                    text: "pair"
                    enabled: dialog.kind === "pin" ? entry.text.length > 0
                           : dialog.kind === "passkey" ? /^[0-9]{1,6}$/.test(entry.text)
                           : true
                    onClicked: dialog.answer(true)
                }
                WpButton {
                    width: dialog.showing ? parent.width : (parent.width - parent.spacing) / 2
                    text: "cancel"
                    onClicked: dialog.answer(false)
                }
            }
        }
    }
}
