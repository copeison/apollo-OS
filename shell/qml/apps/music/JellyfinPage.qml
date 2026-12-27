import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// The Jellyfin server: signing in (address, user name, password; only the server's access token
// is kept), or the account and the songs being saved for offline play.
Rectangle {
    id: page
    color: Theme.background
    visible: false

    function open() {
        visible = true
        if (!Jellyfin.signedIn) {
            server.text = Jellyfin.server.replace(/^http:\/\//, "")
            user.text = Jellyfin.userName
            password.text = ""
        }
    }
    function close() {
        password.text = ""
        Qt.inputMethod.hide()
        visible = false
    }
    function back() {
        if (!visible)
            return false
        close()
        return true
    }

    Connections {
        target: Jellyfin
        function onSignedInNow() {
            password.text = ""
            Qt.inputMethod.hide()
        }
    }

    MouseArea { anchors.fill: parent }

    Flickable {
        anchors.fill: parent
        contentHeight: content.height + Theme.statusBarHeight + 40
        clip: true

        Column {
            id: content
            x: Theme.pageMargin
            y: Theme.statusBarHeight + 10
            width: parent.width - 2 * Theme.pageMargin
            spacing: 8

            Text {
                text: "MUSIC"
                color: Theme.foreground
                font.family: Theme.fontSemibold
                font.pixelSize: Theme.fontCaption
            }
            Text {
                text: "jellyfin"
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: Theme.fontHeader - 8
            }
            Item { width: 1; height: 4 }

            // ---- signed out: the form ----
            Column {
                width: parent.width
                spacing: 8
                visible: !Jellyfin.signedIn
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: "Sign in to your Jellyfin server to play its music. Songs stream as you play them; save the ones you want on the phone."
                    color: Theme.subtle
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontBody
                }
                Item { width: 1; height: 4 }
                Text { text: "Server address"; color: Theme.subtle; font.family: Theme.fontRegular; font.pixelSize: Theme.fontCaption }
                WpTextBox {
                    id: server
                    width: parent.width
                    placeholder: "192.168.1.10:8096"
                    inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                    onAccepted: user.focusInput()
                }
                Text { text: "User name"; color: Theme.subtle; font.family: Theme.fontRegular; font.pixelSize: Theme.fontCaption }
                WpTextBox {
                    id: user
                    width: parent.width
                    inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                    onAccepted: password.focusInput()
                }
                Text { text: "Password"; color: Theme.subtle; font.family: Theme.fontRegular; font.pixelSize: Theme.fontCaption }
                WpTextBox {
                    id: password
                    width: parent.width
                    echoMode: TextInput.Password
                    inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText | Qt.ImhSensitiveData | Qt.ImhHiddenText
                    onAccepted: Jellyfin.signIn(server.text, user.text, password.text)
                }
                Text {
                    width: parent.width
                    visible: text !== ""
                    wrapMode: Text.Wrap
                    text: Jellyfin.busy ? "Signing in..." : Jellyfin.error
                    color: Jellyfin.busy ? Theme.subtle : Theme.accent
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontBody
                }
                Item { width: 1; height: 4 }
                WpButton {
                    text: "sign in"
                    enabled: !Jellyfin.busy
                    onClicked: Jellyfin.signIn(server.text, user.text, password.text)
                }
            }

            // ---- signed in: the account, the downloads ----
            Column {
                width: parent.width
                spacing: 8
                visible: Jellyfin.signedIn
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: Jellyfin.userName + " on " + (Jellyfin.serverName || Jellyfin.server)
                    color: Theme.foreground
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontBody + 2
                }
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: Jellyfin.server
                    color: Theme.subtle
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption
                }
                Item { width: 1; height: 8 }
                Text {
                    text: "Streaming quality"
                    color: Theme.foreground
                    font.family: Theme.fontSemilight
                    font.pixelSize: Theme.fontBody + 2
                }
                RadioList {
                    width: parent.width
                    value: Jellyfin.streamQuality
                    options: [
                        { label: "Original file", value: 0 },
                        { label: "High (320 kbps)", value: 320 },
                        { label: "Normal (192 kbps)", value: 192 },
                        { label: "Low (128 kbps)", value: 128 },
                        { label: "Data saver (64 kbps)", value: 64 },
                    ]
                    onChosen: (v) => Jellyfin.streamQuality = v
                }
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: "Lower qualities are converted to MP3 by the server, for slow connections. Saved songs are always the original file. Applies from the next song."
                    color: Theme.subtle
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption
                }
                Item { width: 1; height: 8 }
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: JellyfinDownloads.active
                        ? "Saving " + JellyfinDownloads.currentTitle + " (" + Math.round(JellyfinDownloads.progress * 100) + "%), "
                          + JellyfinDownloads.pending + " to go"
                        : "Saved songs are in Music/Jellyfin and play without the server."
                    color: Theme.subtle
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontBody
                }
                Text {
                    width: parent.width
                    visible: JellyfinDownloads.lastError !== ""
                    wrapMode: Text.Wrap
                    text: JellyfinDownloads.lastError
                    color: Theme.accent
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption
                }
                Row {
                    spacing: 10
                    WpButton {
                        text: "stop saving"
                        visible: JellyfinDownloads.active
                        onClicked: JellyfinDownloads.cancelAll()
                    }
                    WpButton {
                        text: "sign out"
                        onClicked: Jellyfin.signOut()
                    }
                }
            }
        }
    }
}
