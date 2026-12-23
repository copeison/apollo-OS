import QtQuick
import Ginna.Shell

import "../style"
import "../components"

// All apps: alphabetical list with letter group headers and a search box on top.
// Tap launches, press-and-hold offers pin/unpin.
Item {
    id: list
    property var pinnedIds: []
    signal launch(var app)
    signal togglePin(string appId)

    property string filter: ""

    // ---- motion ----
    // reveal(): visible rows feather in from the right, top to bottom.
    // launching: rows swing away around the left screen edge (turnstile), the tapped row last.
    property int revealSerial: 0
    property bool leaving: false
    property int tappedIndex: -1
    property var pendingApp: null
    readonly property int stagger: 30

    function reveal() { revealSerial++ }
    function reset() { leaving = false; tappedIndex = -1 }
    function focusSearch() { input.forceActiveFocus(); Qt.inputMethod.show() }
    function launchWithTurnstile(app, index) {
        if (leaving)
            return
        tappedIndex = index
        pendingApp = app
        leaving = true
        launchTimer.restart()
    }
    Timer {
        id: launchTimer
        interval: 220 + list.stagger * 8
        onTriggered: list.launch(list.pendingApp)
    }

    // search box
    Rectangle {
        id: searchBox
        x: Theme.pageMargin
        y: Theme.pageMargin
        width: list.width - 2 * Theme.pageMargin
        height: 36
        color: input.activeFocus ? Theme.foreground : "#33ffffff"
        border.color: Theme.subtle
        border.width: input.activeFocus ? 0 : 1

        TextInput {
            id: input
            objectName: "searchInput"
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 36
            verticalAlignment: TextInput.AlignVCenter
            color: activeFocus ? Theme.background : Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
            onTextChanged: list.filter = text.toLowerCase()
            inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: !input.text.length
                text: "Search"
                color: input.activeFocus ? "#99000000" : Theme.subtle
                font: input.font
            }
        }
        Glyph {
            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            width: 18; height: 18
            name: "search"
            color: input.activeFocus ? Theme.background : Theme.foreground
        }
    }

    ListView {
        id: view
        anchors.top: searchBox.bottom
        anchors.topMargin: 8
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        clip: true
        model: AppModel
        boundsBehavior: Flickable.DragOverBounds

        section.property: "name"
        section.criteria: ViewSection.FirstCharacter
        section.delegate: Item {
            required property string section
            width: view.width
            height: list.filter.length ? 0 : 56
            // ListView sets visible on its section items itself: hide the letter one level down,
            // or the collapsed headers of a search all draw their letters at the same spot
            Rectangle {
                visible: parent.height > 0
                x: Theme.pageMargin
                anchors.verticalCenter: parent.verticalCenter
                width: 40; height: 40
                color: "transparent"
                border.color: Theme.accent
                border.width: 2
                Text {
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    anchors.leftMargin: 4
                    anchors.bottomMargin: 1
                    text: section.toLowerCase()
                    color: Theme.foreground
                    font.family: Theme.fontSemilight
                    font.pixelSize: 24
                }
            }
        }

        delegate: Item {
            id: row
            required property string appId
            required property string name
            required property string exec
            required property string icon
            required property bool terminal
            readonly property bool match: !list.filter.length || name.toLowerCase().indexOf(list.filter) >= 0
            readonly property bool pinned: list.pinnedIds.indexOf(appId) >= 0
            property bool menuOpen: false

            required property int index
            // rows from the top of the viewport, for staggering
            readonly property int slot: Math.max(0, Math.min(12, Math.floor((y - view.contentY) / 56)))

            width: view.width
            height: match ? (menuOpen ? 104 : 56) : 0
            visible: match
            clip: true
            Behavior on height { NumberAnimation { duration: Theme.durationFast } }

            transform: [
                Translate { id: feather },
                Rotation {
                    id: swing
                    origin.x: 0
                    origin.y: row.height / 2
                    axis { x: 0; y: 1; z: 0 }
                }
            ]
            Connections {
                target: list
                function onRevealSerialChanged() {
                    if (row.y + row.height < view.contentY || row.y > view.contentY + view.height)
                        return
                    featherIn.restart()
                }
            }
            SequentialAnimation {
                id: featherIn
                PropertyAction { target: feather; property: "x"; value: 60 }
                PropertyAction { target: row; property: "opacity"; value: 0 }
                PauseAnimation { duration: row.slot * list.stagger }
                ParallelAnimation {
                    NumberAnimation { target: feather; property: "x"; to: 0; duration: 250; easing.type: Easing.OutCubic }
                    NumberAnimation { target: row; property: "opacity"; to: 1; duration: 200; easing.type: Easing.OutCubic }
                }
            }
            states: State {
                name: "away"
                when: list.leaving
                PropertyChanges { swing.angle: -80; row.opacity: 0 }
            }
            transitions: [
                Transition {
                    from: ""; to: "away"
                    SequentialAnimation {
                        PauseAnimation { duration: (row.index === list.tappedIndex ? 8 : Math.min(7, row.slot)) * list.stagger }
                        ParallelAnimation {
                            NumberAnimation { target: swing; property: "angle"; duration: 220; easing.type: Easing.InCubic }
                            NumberAnimation { target: row; property: "opacity"; duration: 220; easing.type: Easing.InCubic }
                        }
                    }
                },
                Transition {
                    from: "away"; to: ""
                    NumberAnimation { properties: "angle,opacity"; duration: 0 }
                }
            ]

            Rectangle {
                anchors.fill: parent
                color: Theme.pressed
                opacity: area.pressed ? 1 : 0
            }
            Rectangle {
                id: iconBox
                x: Theme.pageMargin
                y: 8
                width: 40; height: 40
                color: Theme.accent
                Image {
                    id: img
                    anchors.centerIn: parent
                    width: 28; height: 28
                    source: row.icon
                    sourceSize: Qt.size(56, 56)
                    fillMode: Image.PreserveAspectFit
                    visible: status === Image.Ready
                }
                Text {
                    anchors.centerIn: parent
                    visible: !img.visible
                    text: row.name[0].toUpperCase()
                    color: Theme.foreground
                    font.family: Theme.fontLight
                    font.pixelSize: 24
                }
            }
            Text {
                anchors.left: iconBox.right
                anchors.leftMargin: 12
                anchors.right: parent.right
                anchors.rightMargin: Theme.pageMargin
                anchors.verticalCenter: iconBox.verticalCenter
                text: row.name
                elide: Text.ElideRight
                color: Theme.foreground
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
            MouseArea {
                id: area
                x: 0; y: 0
                width: parent.width; height: 56
                onClicked: {
                    if (row.menuOpen) { row.menuOpen = false; return }
                    list.launchWithTurnstile({ appId: row.appId, name: row.name, exec: row.exec, icon: row.icon, terminal: row.terminal }, row.index)
                }
                onPressAndHold: row.menuOpen = true
            }

            // context menu
            Rectangle {
                y: 56
                width: parent.width
                height: 48
                color: Theme.chrome
                Text {
                    x: Theme.pageMargin + 52
                    anchors.verticalCenter: parent.verticalCenter
                    text: row.pinned ? "unpin from Start" : "pin to Start"
                    color: Theme.foreground
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontBody
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: { list.togglePin(row.appId); row.menuOpen = false }
                }
            }
        }
    }

    function clearSearch() { input.text = ""; input.focus = false }
}
