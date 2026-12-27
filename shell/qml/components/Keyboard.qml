import QtQuick
import QtQuick.VirtualKeyboard
import QtQuick.VirtualKeyboard.Settings

import "../style"

// The on-screen keyboard: Qt Virtual Keyboard with the Apollo style (import/QtQuick/VirtualKeyboard/
// Styles/apollo) and our layouts (keyboard/layouts). It slides up from its bottom edge while a text field wants input, the shell's own
// or an app's (through text-input). Place it on top of the navigation bar, which hides it when it
// is down (it is not clipped: the key preview of the top row reaches above it); shown is the
// target state, for layout that should not follow the slide; visibleHeight follows it.
Item {
    id: keyboard
    readonly property bool shown: panel.active
    readonly property real visibleHeight: Math.max(0, height - panel.y)
    implicitHeight: panel.height
    visible: panel.y < height

    InputPanel {
        id: panel
        width: keyboard.width
        y: active ? 0 : keyboard.height
        Behavior on y {
            NumberAnimation { duration: Theme.durationNormal; easing.type: Theme.easing }
        }
    }

    Component.onCompleted: {
        VirtualKeyboardSettings.styleName = "apollo"
        VirtualKeyboardSettings.layoutPath = Qt.resolvedUrl("../keyboard/layouts")
        VirtualKeyboardSettings.activeLocales = ["en_US"]
    }
}
