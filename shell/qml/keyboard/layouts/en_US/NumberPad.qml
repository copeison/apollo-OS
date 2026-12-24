import QtQuick
import QtQuick.Layouts
import QtQuick.VirtualKeyboard
import QtQuick.VirtualKeyboard.Components
import QtQuick.VirtualKeyboard.Plugins

// The 4x4 pad of the number layouts: digits, backspace and enter, and four keys that differ per
// layout (empty: a blank). " " is shown as "space".
KeyboardLayout {
    id: pad
    property string side1: ""       // right of 4 5 6
    property string side2: ""       // right of 7 8 9
    property string bottomLeft: ""  // left of 0
    property string bottomRight: "" // right of 0

    inputMethod: PlainInputMethod {}
    inputMode: InputEngine.InputMode.Numeric

    component PadKey: CharKey {
        displayText: text === " " ? "space" : text
        highlighted: text.length > 0 && !/^[0-9]$/.test(text)
        showPreview: false
    }

    KeyboardRow {
        PadKey { text: "1" }
        PadKey { text: "2" }
        PadKey { text: "3" }
        BackspaceKey {}
    }
    KeyboardRow {
        PadKey { text: "4" }
        PadKey { text: "5" }
        PadKey { text: "6" }
        PadKey { text: pad.side1 }
    }
    KeyboardRow {
        PadKey { text: "7" }
        PadKey { text: "8" }
        PadKey { text: "9" }
        PadKey { text: pad.side2 }
    }
    KeyboardRow {
        PadKey { text: pad.bottomLeft }
        PadKey { text: "0" }
        PadKey { text: pad.bottomRight }
        EnterKey {}
    }
}
