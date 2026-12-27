import QtQuick

import "../style"

// A Windows Phone text box: outlined while idle, white with black text while typing.
Rectangle {
    id: box
    property alias text: input.text
    property string placeholder: ""
    property alias inputMethodHints: input.inputMethodHints
    property alias echoMode: input.echoMode
    readonly property bool typing: input.activeFocus
    signal accepted()

    function focusInput() {
        input.forceActiveFocus()
        Qt.inputMethod.show()
    }
    function selectAll() { input.selectAll() }
    function select(start, end) { input.select(start, end) }

    implicitHeight: 36
    color: input.activeFocus ? Theme.foreground : "#33ffffff"
    border.color: Theme.subtle
    border.width: input.activeFocus ? 0 : 1

    TextInput {
        id: input
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        verticalAlignment: TextInput.AlignVCenter
        clip: true
        color: activeFocus ? Theme.background : Theme.foreground
        selectionColor: Theme.accent
        selectedTextColor: Theme.foreground
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
        onAccepted: box.accepted()
        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: !input.text.length
            text: box.placeholder
            color: input.activeFocus ? "#99000000" : Theme.subtle
            font: input.font
        }
    }
}
