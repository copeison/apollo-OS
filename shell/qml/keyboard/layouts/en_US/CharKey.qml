import QtQuick
import QtQuick.VirtualKeyboard.Components

// A key that types its text. Printable ASCII also sends its Qt key code (Qt::Key_A... and the
// punctuation codes equal the upper-case ASCII codes); letters offer their accented forms on a
// long press. An empty text leaves a blank space in the row.
Key {
    readonly property var accents: ({
        a: "àáâäãåæ", c: "çć", e: "èéêëē", i: "ìíîï", n: "ñń", o: "òóôöõøœ",
        s: "ßś", u: "ùúûü", y: "ýÿ", z: "žż"
    })
    key: /^[\x21-\x7e]$/.test(text) ? text.toUpperCase().charCodeAt(0) : Qt.Key_unknown
    alternativeKeys: accents[text] ? text + accents[text] : []
    enabled: text.length > 0
    opacity: enabled ? 1 : 0
}
