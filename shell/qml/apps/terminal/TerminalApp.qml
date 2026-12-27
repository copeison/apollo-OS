import QtQuick
import QtCore
import Ginna.Shell

import "../../style"
import "../../components"
import "../files"

// The Terminal (built in: exec "apollo:terminal"), listed only with Settings > For developers >
// Terminal. Each session is the login shell, or an app that runs in a terminal (runCommand). Tap
// for the keyboard; drag to look back; pinch for the text size. The key row has what the
// on-screen keyboard lacks: Esc, Tab, Ctrl and Alt (for the next key), the arrows.
Rectangle {
    id: app
    color: "#000000"

    // set by the shell: the app can be seen
    property bool foreground: false
    // the app's last session ended: the shell closes it
    signal closeRequested()

    property var sessions: []        // SessionPage items
    property int currentIndex: -1
    readonly property var currentPage: currentIndex >= 0 && currentIndex < sessions.length
        ? sessions[currentIndex] : null

    Settings {
        id: settings
        category: "terminal"
        property int fontPixelSize: 12
    }

    function back() {
        if (menu.visible) {
            menu.close()
            return true
        }
        return false
    }
    function reset() {
        menu.close()
    }

    // a new session: the shell when `command` is empty
    function newSession(command, name) {
        const page = sessionComponent.createObject(stack, { label: name || "" })
        if (!page.session.start(command || "")) {
            page.destroy()
            return
        }
        sessions = sessions.concat([page])
        show(sessions.length - 1)
    }
    // an app with Terminal=true (from the app list)
    function runCommand(exec, name) {
        newSession(exec, name)
    }
    function show(index) {
        currentIndex = index
        focusTerminal()
    }
    function closeSession(page) {
        const i = sessions.indexOf(page)
        if (i < 0)
            return
        sessions = sessions.filter(p => p !== page)
        page.destroy()
        if (sessions.length === 0) {
            currentIndex = -1
            closeRequested()
            return
        }
        show(Math.min(i, sessions.length - 1))
    }
    function focusTerminal() {
        if (currentPage && foreground)
            currentPage.view.forceActiveFocus()
    }
    onForegroundChanged: focusTerminal()

    // the shell, unless the app was opened for a terminal app (runCommand comes right after)
    Component.onCompleted: Qt.callLater(() => { if (sessions.length === 0) newSession("", "") })

    // ---- header: app name, the session's title, the menu ----
    Item {
        id: header
        y: Theme.statusBarHeight
        width: parent.width
        height: 32
        Text {
            x: Theme.pageMargin
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - x - moreButton.width
            text: {
                const page = app.currentPage
                let t = page ? (page.session.title || page.label || "terminal") : "terminal"
                if (app.sessions.length > 1)
                    t = (app.currentIndex + 1) + "/" + app.sessions.length + "  " + t
                return t
            }
            elide: Text.ElideMiddle
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
        }
        Item {
            id: moreButton
            anchors.right: parent.right
            width: 48
            height: parent.height
            Glyph {
                anchors.centerIn: parent
                width: 18
                height: 18
                name: "more"
                stroke: 2.6
                color: Theme.foreground
            }
            MouseArea {
                anchors.fill: parent
                onClicked: app.openMenu()
            }
        }
    }

    function openMenu() {
        const items = [
            { label: "new session", action: () => newSession("", "") },
        ]
        if (sessions.length > 1)
            items.push({ label: "next session", action: () => show((currentIndex + 1) % sessions.length) })
        if (currentPage)
            items.push({ label: "close session", action: () => closeSession(currentPage) })
        items.push({ label: "larger text", action: () => settings.fontPixelSize = Math.min(24, settings.fontPixelSize + 1) })
        items.push({ label: "smaller text", action: () => settings.fontPixelSize = Math.max(8, settings.fontPixelSize - 1) })
        menu.open("", items)
    }

    // ---- the sessions, one shown ----
    Item {
        id: stack
        anchors.top: header.bottom
        anchors.bottom: keyRow.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 4
        anchors.rightMargin: 4
        clip: true
    }

    Component {
        id: sessionComponent
        Item {
            id: page
            property string label: ""
            property alias session: termSession
            property alias view: termView
            property bool ended: false
            property int status: 0
            anchors.fill: parent
            visible: app.currentPage === page

            TerminalSession {
                id: termSession
                onFinished: (status) => {
                    page.status = status
                    // a clean exit closes the session; otherwise the screen stays to be read
                    if (status === 0)
                        app.closeSession(page)
                    else
                        page.ended = true
                }
            }
            TerminalView {
                id: termView
                anchors.fill: parent
                session: termSession
                fontPixelSize: settings.fontPixelSize
            }

            // tap: the keyboard; drag: the scrollback; pinch: the text size
            MouseArea {
                anchors.fill: parent
                property real startY: 0
                property int startOffset: 0
                property bool dragged: false
                onPressed: (mouse) => {
                    startY = mouse.y
                    startOffset = termView.scrollOffset
                    dragged = false
                }
                onPositionChanged: (mouse) => {
                    const dy = mouse.y - startY
                    if (Math.abs(dy) > 12)
                        dragged = true
                    if (dragged)
                        termView.scrollOffset = startOffset + Math.round(dy / termView.cellHeight)
                }
                onClicked: {
                    if (dragged)
                        return
                    if (page.ended) {
                        app.closeSession(page)
                        return
                    }
                    termView.forceActiveFocus()
                    Qt.inputMethod.show()
                }
            }
            PinchHandler {
                target: null
                property int startSize: 12
                onActiveChanged: if (active) startSize = settings.fontPixelSize
                onActiveScaleChanged: settings.fontPixelSize = Math.max(8, Math.min(24, Math.round(startSize * activeScale)))
            }

            // the program ended with an error: say so, a tap closes it
            Rectangle {
                visible: page.ended
                anchors.bottom: parent.bottom
                width: parent.width
                height: 36
                color: Theme.chrome
                Text {
                    anchors.centerIn: parent
                    text: "ended (status " + page.status + ") - tap to close"
                    color: Theme.foreground
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption
                }
            }
            // looking back: a tap on the key row or typing comes back down
            Rectangle {
                visible: termView.scrollOffset > 0
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 4
                width: offsetText.width + 12
                height: offsetText.height + 6
                color: Theme.chrome
                Text {
                    id: offsetText
                    anchors.centerIn: parent
                    text: "-" + termView.scrollOffset
                    color: Theme.subtle
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption
                }
            }
        }
    }

    // ---- the keys the on-screen keyboard has not got ----
    Row {
        id: keyRow
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 40
        readonly property var keys: [
            { label: "esc", key: Qt.Key_Escape },
            { label: "tab", key: Qt.Key_Tab },
            { label: "ctrl", latch: "ctrl" },
            { label: "alt", latch: "alt" },
            { label: "\u2190", key: Qt.Key_Left },
            { label: "\u2193", key: Qt.Key_Down },
            { label: "\u2191", key: Qt.Key_Up },
            { label: "\u2192", key: Qt.Key_Right },
            { label: "|", text: "|" },
            { label: "~", text: "~" },
            { label: "-", text: "-" },
            { label: "/", text: "/" },
        ]
        Repeater {
            model: keyRow.keys
            Rectangle {
                id: keyButton
                required property var modelData
                readonly property var view: app.currentPage ? app.currentPage.view : null
                readonly property bool latched: view !== null && (modelData.latch === "ctrl" ? view.ctrlLatched
                    : modelData.latch === "alt" ? view.altLatched : false)
                width: keyRow.width / keyRow.keys.length
                height: keyRow.height
                color: latched ? Theme.accent : keyArea.pressed ? Theme.keyLetter : Theme.chrome
                Text {
                    anchors.centerIn: parent
                    text: keyButton.modelData.label
                    color: Theme.foreground
                    font.family: keyButton.modelData.label.length > 1 ? Theme.fontRegular : "Cascadia Mono"
                    font.pixelSize: keyButton.modelData.label.length > 1 ? Theme.fontCaption : 16
                }
                MouseArea {
                    id: keyArea
                    anchors.fill: parent
                    onClicked: {
                        const v = keyButton.view
                        if (!v)
                            return
                        const k = keyButton.modelData
                        if (k.latch === "ctrl")
                            v.ctrlLatched = !v.ctrlLatched
                        else if (k.latch === "alt")
                            v.altLatched = !v.altLatched
                        else if (k.key !== undefined)
                            v.pressKey(k.key)
                        else
                            v.typeText(k.text)
                        KeySounds.keyPress()
                    }
                }
            }
        }
    }

    PopupMenu { id: menu; anchors.fill: parent }
}
