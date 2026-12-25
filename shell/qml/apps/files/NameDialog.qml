import QtQuick

import "../../style"
import "../../components"

// Asks for a name (a new folder, a rename) in a box at the top, with the keyboard up.
// open(title, name, onDone); onDone(name) returns "" when it worked, else the problem, shown
// in the box.
Item {
    id: dialog
    visible: false
    property string title: ""
    property var onDone: null
    property string problem: ""

    function open(title, name, onDone) {
        dialog.title = title
        dialog.onDone = onDone
        problem = ""
        box.text = name
        visible = true
        box.focusInput()
        // the name without its extension selected, ready to type over
        const dot = name.lastIndexOf(".")
        if (dot > 0)
            box.select(0, dot)
        else
            box.selectAll()
    }
    function close() {
        Qt.inputMethod.hide()
        visible = false
    }
    function done() {
        const problem = dialog.onDone ? dialog.onDone(box.text) : ""
        if (problem)
            dialog.problem = problem
        else
            close()
    }

    MouseArea {
        anchors.fill: parent
        onClicked: dialog.close()
        Rectangle {
            anchors.fill: parent
            color: "#99000000"
        }
    }
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: content.height + Theme.statusBarHeight + 24
        color: Theme.chrome
        MouseArea { anchors.fill: parent }
        Column {
            id: content
            x: Theme.pageMargin
            y: Theme.statusBarHeight + 12
            width: parent.width - 2 * Theme.pageMargin
            spacing: 10
            Text {
                text: dialog.title
                color: Theme.foreground
                font.family: Theme.fontSemibold
                font.pixelSize: Theme.fontTitle * 0.8
            }
            WpTextBox {
                id: box
                width: parent.width
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                onAccepted: dialog.done()
            }
            Text {
                width: parent.width
                visible: dialog.problem !== ""
                text: dialog.problem
                wrapMode: Text.WordWrap
                color: "#ff6b5b"
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontCaption + 1
            }
            Row {
                width: parent.width
                spacing: Theme.pageMargin
                WpButton {
                    width: (parent.width - parent.spacing) / 2
                    text: "done"
                    onClicked: dialog.done()
                }
                WpButton {
                    width: (parent.width - parent.spacing) / 2
                    text: "cancel"
                    onClicked: dialog.close()
                }
            }
        }
    }
}
