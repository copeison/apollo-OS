import QtQuick
import QtQuick.Layouts
import QtQuick.VirtualKeyboard
import QtQuick.VirtualKeyboard.Components

// Symbols in two pages (the 1/2 key flips them); "abc" goes back to the letters.
KeyboardLayout {
    id: layout
    property bool secondPage: false
    onVisibleChanged: if (!visible) secondPage = false
    keyWeight: 100

    readonly property var pages: [
        [["1", "2", "3", "4", "5", "6", "7", "8", "9", "0"],
         ["@", "#", "$", "%", "&", "*", "-", "+", "(", ")"],
         ["!", "\"", "'", ":", ";", "/", "?"]],
        [["~", "`", "|", "•", "√", "π", "÷", "×", "{", "}"],
         ["€", "£", "¥", "^", "°", "=", "_", "\\", "[", "]"],
         ["<", ">", "©", "®", "™", "¶", "§"]]
    ]
    readonly property var page: pages[secondPage ? 1 : 0]

    KeyboardRow {
        Repeater { model: layout.page[0]; CharKey { text: modelData } }
    }
    KeyboardRow {
        Repeater { model: layout.page[1]; CharKey { text: modelData } }
    }
    KeyboardRow {
        Key {
            weight: 150
            displayText: layout.secondPage ? "2/2" : "1/2"
            functionKey: true
            highlighted: true
            showPreview: false
            onClicked: layout.secondPage = !layout.secondPage
        }
        Repeater { model: layout.page[2]; CharKey { text: modelData } }
        BackspaceKey { weight: 150 }
    }
    KeyboardRow {
        SymbolModeKey { weight: 150; displayText: "abc" }
        CharKey { text: ","; highlighted: true }
        SpaceKey { weight: 500 }
        CharKey { text: "."; highlighted: true }
        EnterKey { weight: 150 }
    }
}
