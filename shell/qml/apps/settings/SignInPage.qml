import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// Sign-in options: what unlocks the phone (nothing, a PIN or a password) and after how long away
// it is asked for. Setting one up, changing or removing it walks through steps on this page: the
// current one (if any), the new one, the new one again.
Item {
    id: page

    // "" (the options), "current", "new", "confirm"
    property string step: ""
    property string target: "none"      // the mode being set up
    property string current: ""
    property string first: ""
    property string message: ""

    function start(mode) {
        target = mode
        current = first = message = ""
        go(SignIn.mode === "none" ? "new" : "current")
    }
    function go(next) {
        step = next
        if (next === "") {
            Qt.inputMethod.hide()
            return
        }
        entry.begin()
    }
    // the Settings app's back key: out of the steps first
    function back() {
        if (step === "")
            return false
        message = ""
        go("")
        return true
    }

    readonly property string modeName: SignIn.mode === "pin" ? "PIN"
        : SignIn.mode === "password" ? "password" : "none"

    Connections {
        target: SignIn
        function onChanged(ok) {
            if (page.step !== "confirm" && page.step !== "current")
                return
            if (ok) {
                page.current = page.first = ""
                page.go("")
                return
            }
            // a wrong current one (or the wait): ask for it again
            page.message = SignIn.waitSeconds > 0
                ? "Too many wrong tries. Try again in " + SignIn.waitSeconds + " seconds."
                : "That isn't your current " + page.modeName + "."
            page.go("current")
        }
    }

    SettingsPage {
        anchors.fill: parent
        visible: page.step === ""
        title: "Sign-in options"

        Text {
            topPadding: 6
            text: "Sign-in"
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
        Text {
            text: SignIn.mode === "none" ? "Anyone can unlock this phone with a swipe."
                : "Unlocking needs your " + page.modeName + "."
            width: parent.width
            wrapMode: Text.Wrap
            color: Theme.accent
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption + 1
        }
        Item { width: 1; height: 6 }
        WpButton {
            text: SignIn.mode === "pin" ? "change PIN" : "set up a PIN"
            enabled: !SignIn.busy
            onClicked: page.start("pin")
        }
        WpButton {
            text: SignIn.mode === "password" ? "change password" : "set up a password"
            enabled: !SignIn.busy
            onClicked: page.start("password")
        }
        WpButton {
            visible: SignIn.mode !== "none"
            text: "remove " + page.modeName
            enabled: !SignIn.busy
            onClicked: page.start("none")
        }

        Text {
            topPadding: 14
            visible: SignIn.mode !== "none"
            text: "Require sign-in if you've been away for"
            width: parent.width
            wrapMode: Text.Wrap
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
        RadioList {
            visible: SignIn.mode !== "none"
            width: parent.width
            value: SignIn.graceMinutes
            options: [
                { label: "Every time", value: 0 },
                { label: "1 minute", value: 1 },
                { label: "5 minutes", value: 5 },
                { label: "15 minutes", value: 15 },
                { label: "30 minutes", value: 30 },
                { label: "1 hour", value: 60 }
            ]
            onChosen: (v) => SignIn.graceMinutes = v
        }

        Note {
            text: "A PIN is at least 4 digits, a password at least 4 characters. The phone keeps only a scrambled form of it. Fingerprint sign-in is not available yet."
        }
    }

    CredentialEntry {
        id: entry
        anchors.fill: parent
        visible: page.step !== ""
        cancellable: true
        busy: SignIn.busy
        // the current one is typed the way it was set up; the new one the way it will be
        mode: page.step === "current" ? (SignIn.mode === "password" ? "password" : "pin")
                                      : (page.target === "password" ? "password" : "pin")
        autoLength: page.step === "current" && SignIn.mode === "pin" ? SignIn.pinLength : 0
        title: page.step === "current" ? "Enter your current " + page.modeName
             : page.step === "new" ? (page.target === "pin" ? "Choose a PIN" : "Choose a password")
             : (page.target === "pin" ? "Enter the PIN again" : "Enter the password again")
        message: page.message
        onCancelled: page.back()
        onSubmitted: (secret) => {
            page.message = ""
            if (page.step === "current") {
                page.current = secret
                if (page.target === "none") {
                    page.step = "confirm"
                    SignIn.change("none", "", page.current)
                } else {
                    page.go("new")
                }
            } else if (page.step === "new") {
                if (secret.length < 4) {
                    page.message = page.target === "pin" ? "Use at least 4 digits." : "Use at least 4 characters."
                    clear()
                    return
                }
                page.first = secret
                page.go("confirm")
            } else {
                if (secret !== page.first) {
                    page.message = "They didn't match. Choose it again."
                    page.first = ""
                    page.go("new")
                    return
                }
                SignIn.change(page.target, secret, page.current)
            }
        }
    }
}
