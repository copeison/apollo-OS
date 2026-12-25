import QtQuick
import Ginna.Shell

import "../../style"

// A text file, read-only (its first megabyte), full screen.
Rectangle {
    id: viewer
    color: Theme.background
    visible: false
    property string name: ""

    function open(path, name) {
        viewer.name = name
        text.text = Files.readText(path)
        flick.contentY = 0
        visible = true
    }
    function close() {
        visible = false
        text.text = ""
    }

    MouseArea { anchors.fill: parent }

    Text {
        id: title
        x: Theme.pageMargin
        y: Theme.statusBarHeight + 10
        width: parent.width - 2 * Theme.pageMargin
        text: viewer.name
        elide: Text.ElideMiddle
        color: Theme.foreground
        font.family: Theme.fontSemibold
        font.pixelSize: Theme.fontBody
    }
    Flickable {
        id: flick
        anchors.top: title.bottom
        anchors.topMargin: 10
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: Theme.pageMargin
        anchors.rightMargin: Theme.pageMargin
        contentWidth: width
        contentHeight: text.contentHeight + 24
        clip: true
        TextEdit {
            id: text
            width: flick.width
            readOnly: true
            selectByMouse: false
            wrapMode: TextEdit.WrapAnywhere
            textFormat: TextEdit.PlainText
            color: Theme.foreground
            font.family: "monospace"
            font.pixelSize: Theme.fontCaption + 1
        }
    }
}
