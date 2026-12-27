import QtQuick
import QtQuick.VirtualKeyboard.Styles
import Ginna.Shell

import "../../../../../style"

// One key of the Apollo keyboard: a flat square face, lighter for letters than for function keys,
// filled with the accent while pressed (or while lit, e.g. caps lock). The key's content (text or
// glyph) goes inside; foreground is the colour it should use.
KeyPanel {
    id: key
    property bool functionKey: control && control.highlighted
    property bool lit: false
    readonly property bool down: control && control.pressed
    readonly property color foreground: Theme.foreground
    default property alias content: face.data

    // a short pulse as the key goes down (Settings > Sound switches it off)
    onDownChanged: if (down) {
        Haptics.keyPress()
        KeySounds.keyPress()
    }

    Rectangle {
        id: face
        anchors.fill: parent
        anchors.margins: Theme.keyGap
        color: key.down || key.lit ? Theme.accent : key.functionKey ? Theme.keyFunction : Theme.keyLetter
        opacity: key.control && !key.control.enabled ? 0.4 : 1
    }
}
