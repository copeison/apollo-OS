import QtQuick

import "../../style"

// Network & wireless: Wi-Fi (networks, connecting) comes next; for now the state.
SettingsPage {
    title: "Wi-Fi"

    Text {
        width: parent.width
        wrapMode: Text.Wrap
        text: "Choosing and joining networks is coming next. Wi-Fi itself can be switched in the action center."
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
}
