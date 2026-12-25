import QtQuick
import Ginna.Shell

import "../style"

// Bottom navigation bar: back, start, search.
Rectangle {
    id: nav
    color: Theme.background
    height: Theme.navBarHeight

    signal back()
    signal backHeld()
    signal start()
    signal search()

    component NavButton: Item {
        id: btn
        property string glyph
        signal clicked()
        signal held()
        width: nav.width / 3
        height: nav.height
        Rectangle {
            anchors.centerIn: parent
            width: 56; height: 40; radius: 20
            color: Theme.pressed
            opacity: area.pressed ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: Theme.durationFast } }
        }
        Glyph { anchors.centerIn: parent; width: 22; height: 22; name: btn.glyph }
        MouseArea {
            id: area
            anchors.fill: parent
            onPressed: {
                Haptics.navPress()
                KeySounds.navPress()
            }
            onClicked: btn.clicked()
            onPressAndHold: btn.held()
        }
    }

    Row {
        anchors.fill: parent
        NavButton { glyph: "back"; onClicked: nav.back(); onHeld: nav.backHeld() }
        NavButton { glyph: "start"; onClicked: nav.start() }
        NavButton { glyph: "search"; onClicked: nav.search() }
    }
}
