import QtQuick
import Ginna.Shell

import "../style"

// A Windows 10 Mobile PIN pad: 1-9 in three rows, then backspace, 0 and (with `showEnter`) enter.
// digit(d), backspace(), enter().
Grid {
    id: pad
    property bool showEnter: true
    signal digit(string d)
    signal backspace()
    signal enter()

    columns: 3
    readonly property real keyWidth: width / 3
    readonly property real keyHeight: 64

    component PadKey: Item {
        id: key
        property string label: ""
        property string glyph: ""
        signal clicked()
        width: pad.keyWidth
        height: pad.keyHeight
        Rectangle {
            anchors.fill: parent
            anchors.margins: 2
            color: area.pressed ? Theme.accent : "transparent"
        }
        Text {
            anchors.centerIn: parent
            visible: key.label.length > 0
            text: key.label
            color: Theme.foreground
            font.family: Theme.fontLight
            font.pixelSize: 34
        }
        Glyph {
            anchors.centerIn: parent
            visible: key.glyph.length > 0
            width: 24
            height: 24
            name: key.glyph
        }
        MouseArea {
            id: area
            anchors.fill: parent
            enabled: key.label.length > 0 || key.glyph.length > 0
            onPressed: {
                Haptics.keyPress()
                KeySounds.keyPress()
            }
            onClicked: key.clicked()
        }
    }

    Repeater {
        model: 9
        PadKey {
            required property int index
            label: String(index + 1)
            onClicked: pad.digit(label)
        }
    }
    PadKey { glyph: "backspace"; onClicked: pad.backspace() }
    PadKey { label: "0"; onClicked: pad.digit("0") }
    PadKey { glyph: pad.showEnter ? "enter" : ""; onClicked: pad.enter() }
}
