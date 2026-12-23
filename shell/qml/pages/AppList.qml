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
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 36
            verticalAlignment: TextInput.AlignVCenter
            color: activeFocus ? Theme.background : Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
            onTextChanged: list.filter = text.toLowerCase()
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
            visible: height > 0
            Rectangle {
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

            width: view.width
            height: match ? (menuOpen ? 104 : 56) : 0
            visible: match
            clip: true
            Behavior on height { NumberAnimation { duration: Theme.durationFast } }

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
                    list.launch({ appId: row.appId, name: row.name, exec: row.exec, icon: row.icon, terminal: row.terminal })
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
