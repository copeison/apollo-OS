import QtQuick
import QtQuick.VirtualKeyboard
import QtQuick.VirtualKeyboard.Styles

import "../../../../../style"
import "../../../../../components"

// the Apollo keyboard style (QT_VIRTUALKEYBOARD_STYLE=apollo), Windows Phone look: flat dark keys
// with thin gaps, lowercase Selawik, the accent colour for pressed keys, the key preview and the
// selected word. Sizes are given for a 360 wide keyboard and follow scaleHint.
KeyboardStyle {
    id: style

    readonly property real keyIconSize: 22 * scaleHint
    readonly property real popupGap: 6 * scaleHint

    keyboardDesignWidth: 360
    keyboardDesignHeight: Theme.keyboardHeight
    keyboardRelativeLeftMargin: 2 / keyboardDesignWidth
    keyboardRelativeRightMargin: 2 / keyboardDesignWidth
    keyboardRelativeTopMargin: 4 / keyboardDesignHeight
    keyboardRelativeBottomMargin: 2 / keyboardDesignHeight

    keyboardBackground: Rectangle {
        color: Theme.keyboardBackground
    }

    // ---- keys ----

    keyPanel: KeyFace {
        id: letterKey
        Text {
            anchors.fill: parent
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: letterKey.control.displayText
            color: letterKey.foreground
            font.family: Theme.fontSemilight
            font.pixelSize: (letterKey.control.displayText.length > 1 ? 16 : Theme.fontKey) * scaleHint
            font.capitalization: letterKey.control.uppercased ? Font.AllUppercase : Font.MixedCase
        }
        Text {
            // the small hint in the corner, e.g. "!?" on the period key
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 3 * scaleHint
            visible: letterKey.control.smallTextVisible && letterKey.control.smallText !== "\u2699"
            text: letterKey.control.smallText
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: 10 * scaleHint
        }
    }

    backspaceKeyPanel: KeyFace {
        id: backspaceKey
        functionKey: true
        Glyph {
            anchors.centerIn: parent
            width: style.keyIconSize
            height: width
            name: "backspace"
            color: backspaceKey.foreground
        }
    }

    shiftKeyPanel: KeyFace {
        id: shiftKey
        functionKey: true
        lit: InputContext.capsLockActive
        Glyph {
            anchors.centerIn: parent
            width: style.keyIconSize
            height: width
            name: InputContext.capsLockActive ? "capslock" : "shift"
            filled: InputContext.shiftActive && !InputContext.capsLockActive
            color: shiftKey.foreground
        }
    }

    enterKeyPanel: KeyFace {
        id: enterKey
        functionKey: true
        readonly property bool labelled: enterKey.control.actionId !== EnterKeyAction.None
                                         && enterKey.control.displayText.length > 0
        Glyph {
            anchors.centerIn: parent
            width: style.keyIconSize
            height: width
            visible: !enterKey.labelled
            name: {
                switch (enterKey.control.actionId) {
                case EnterKeyAction.Search: return "search"
                case EnterKeyAction.Go:
                case EnterKeyAction.Send:
                case EnterKeyAction.Next:
                case EnterKeyAction.Done: return "done"
                default: return "enter"
                }
            }
            color: enterKey.foreground
        }
        Text {
            anchors.fill: parent
            anchors.margins: 4 * scaleHint
            visible: enterKey.labelled
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            fontSizeMode: Text.HorizontalFit
            text: enterKey.control.displayText.toLowerCase()
            color: enterKey.foreground
            font.family: Theme.fontSemilight
            font.pixelSize: 15 * scaleHint
        }
    }

    spaceKeyPanel: KeyFace {
        functionKey: false
    }

    symbolKeyPanel: KeyFace {
        id: symbolKey
        functionKey: true
        Text {
            anchors.fill: parent
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            fontSizeMode: Text.HorizontalFit
            text: symbolKey.control.displayText.toLowerCase()
            color: symbolKey.foreground
            font.family: Theme.fontSemilight
            font.pixelSize: 15 * scaleHint
        }
    }

    modeKeyPanel: KeyFace {
        id: modeKey
        functionKey: true
        lit: modeKey.control.mode
        Text {
            anchors.fill: parent
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            fontSizeMode: Text.HorizontalFit
            text: modeKey.control.displayText.toLowerCase()
            color: modeKey.foreground
            font.family: Theme.fontSemilight
            font.pixelSize: 15 * scaleHint
        }
    }

    languageKeyPanel: KeyFace {
        id: languageKey
        functionKey: true
        Glyph {
            anchors.centerIn: parent
            width: style.keyIconSize
            height: width
            name: "globe"
            color: languageKey.foreground
        }
    }

    hideKeyPanel: KeyFace {
        id: hideKey
        functionKey: true
        Glyph {
            anchors.centerIn: parent
            width: style.keyIconSize
            height: width
            name: "hidekeyboard"
            color: hideKey.foreground
        }
    }

    // handwriting is not enabled; the key still needs a face if a layout asks for it
    handwritingKeyPanel: KeyFace {
        functionKey: true
    }

    // ---- key preview: the letter in an accent square above the finger ----

    characterPreviewMargin: 0
    characterPreviewDelegate: Item {
        id: preview
        property string text
        Rectangle {
            anchors.fill: parent
            color: Theme.accent
            Text {
                anchors.centerIn: parent
                text: preview.text
                color: Theme.foreground
                font.family: Theme.fontSemilight
                font.pixelSize: 30 * scaleHint
            }
        }
    }

    // ---- long press: the accented letters in a row ----

    alternateKeysListItemWidth: 34 * scaleHint
    alternateKeysListItemHeight: 50 * scaleHint
    alternateKeysListDelegate: Item {
        id: alternate
        width: alternateKeysListItemWidth
        height: alternateKeysListItemHeight
        Text {
            anchors.centerIn: parent
            text: model.text
            color: Theme.foreground
            font.family: Theme.fontSemilight
            font.pixelSize: Theme.fontKey * scaleHint
        }
    }
    alternateKeysListHighlight: Rectangle {
        color: Theme.accent
    }
    alternateKeysListBackground: Item {
        Rectangle {
            x: -style.popupGap
            y: -style.popupGap
            width: parent.width + 2 * style.popupGap
            height: parent.height + 2 * style.popupGap
            color: Theme.keyLetter
            border.width: 1
            border.color: Theme.subtle
        }
    }

    // ---- word suggestions above the keys ----

    selectionListHeight: 40 * scaleHint
    selectionListDelegate: SelectionListItem {
        id: suggestion
        width: label.implicitWidth + 2 * 14 * scaleHint
        Text {
            id: label
            anchors.centerIn: parent
            text: display
            color: suggestion.ListView.isCurrentItem ? Theme.foreground : Theme.subtle
            font.family: suggestion.ListView.isCurrentItem ? Theme.fontSemibold : Theme.fontSemilight
            font.pixelSize: 17 * scaleHint
        }
    }
    selectionListBackground: Rectangle {
        color: Theme.keyboardBackground
    }
    selectionListAdd: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFast }
    }
    selectionListRemove: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: Theme.durationFast }
    }

    navigationHighlight: Rectangle {
        color: "transparent"
        border.color: Theme.accent
        border.width: 2
    }

    // ---- popups: word list at the cursor, languages, the function menu ----

    popupListDelegate: SelectionListItem {
        id: popupItem
        property real cursorAnchor: popupLabel.x + popupLabel.width
        width: popupLabel.implicitWidth + 2 * popupLabel.x
        height: popupLabel.implicitHeight * 1.6
        Text {
            id: popupLabel
            x: 10 * scaleHint
            anchors.verticalCenter: parent.verticalCenter
            text: display
            color: popupItem.ListView.isCurrentItem ? Theme.foreground : Theme.subtle
            font.family: Theme.fontSemilight
            font.pixelSize: 17 * scaleHint
        }
    }
    popupListBackground: Rectangle {
        color: Theme.keyLetter
    }
    popupListAdd: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFast }
    }
    popupListRemove: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: Theme.durationFast }
    }

    languagePopupListEnabled: true
    languageListDelegate: SelectionListItem {
        id: languageItem
        width: 200 * scaleHint
        height: 40 * scaleHint
        Text {
            anchors.verticalCenter: parent.verticalCenter
            x: 12 * scaleHint
            width: parent.width - 2 * x
            elide: Text.ElideRight
            text: displayName
            color: Theme.foreground
            font.family: Theme.fontSemilight
            font.pixelSize: 17 * scaleHint
        }
    }
    languageListHighlight: Rectangle {
        color: Theme.accent
    }
    languageListBackground: Rectangle {
        color: Theme.keyLetter
    }
    languageListAdd: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFast }
    }
    languageListRemove: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: Theme.durationFast }
    }

    functionPopupListDelegate: Item {
        width: 48 * scaleHint
        height: 48 * scaleHint
        Glyph {
            anchors.centerIn: parent
            width: style.keyIconSize
            height: width
            name: {
                switch (keyboardFunction) {
                case QtVirtualKeyboard.KeyboardFunction.HideInputPanel: return "hidekeyboard"
                case QtVirtualKeyboard.KeyboardFunction.ChangeLanguage: return "globe"
                default: return ""
                }
            }
        }
    }
    functionPopupListBackground: Item {
        Rectangle {
            x: -style.popupGap
            y: -style.popupGap
            width: parent.width + 2 * style.popupGap
            height: parent.height + 2 * style.popupGap
            color: Theme.keyLetter
            border.width: 1
            border.color: Theme.subtle
        }
    }
    functionPopupListHighlight: Rectangle {
        color: Theme.accent
    }

    // text selection handle in shell text fields
    selectionHandle: Rectangle {
        width: 12
        height: 12
        rotation: 45
        color: Theme.accent
    }
}
