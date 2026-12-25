import QtQuick

import "../../style"
import "../../components"

// A Windows Phone message box at the top: a question and two buttons.
// open(text, yesLabel, onYes)
Item {
    id: box
    visible: false
    property string text: ""
    property string yesLabel: "ok"
    property var onYes: null

    function open(text, yesLabel, onYes) {
        box.text = text
        box.yesLabel = yesLabel
        box.onYes = onYes
        visible = true
    }
    function close() { visible = false }

    MouseArea {
        anchors.fill: parent
        onClicked: box.close()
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
            spacing: 14
            Text {
                width: parent.width
                text: box.text
                wrapMode: Text.WordWrap
                color: Theme.foreground
                font.family: Theme.fontSemibold
                font.pixelSize: Theme.fontTitle * 0.8
            }
            Row {
                width: parent.width
                spacing: Theme.pageMargin
                WpButton {
                    width: (parent.width - parent.spacing) / 2
                    text: box.yesLabel
                    onClicked: {
                        box.close()
                        if (box.onYes)
                            box.onYes()
                    }
                }
                WpButton {
                    width: (parent.width - parent.spacing) / 2
                    text: "cancel"
                    onClicked: box.close()
                }
            }
        }
    }
}
