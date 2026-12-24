import QtQuick
import QtQuick.Layouts
import QtQuick.VirtualKeyboard
import QtQuick.VirtualKeyboard.Components

// Letters, the Windows Phone arrangement: no language or hide key (back hides the keyboard).
// Weights: a letter key is 100, a row 1000.
KeyboardLayout {
    inputMode: InputEngine.InputMode.Latin
    keyWeight: 100

    KeyboardRow {
        Repeater {
            model: ["q", "w", "e", "r", "t", "y", "u", "i", "o", "p"]
            CharKey { text: modelData }
        }
    }
    KeyboardRow {
        FillerKey { weight: 50 }
        Repeater {
            model: ["a", "s", "d", "f", "g", "h", "j", "k", "l"]
            CharKey { text: modelData }
        }
        FillerKey { weight: 50 }
    }
    KeyboardRow {
        ShiftKey { weight: 150 }
        Repeater {
            model: ["z", "x", "c", "v", "b", "n", "m"]
            CharKey { text: modelData }
        }
        BackspaceKey { weight: 150 }
    }
    KeyboardRow {
        SymbolModeKey { weight: 150 }
        CharKey { text: ","; highlighted: true }
        SpaceKey { weight: 500 }
        CharKey { text: "."; highlighted: true; alternativeKeys: ".?!" }
        EnterKey { weight: 150 }
    }
}
