import QtQuick

import "../../style"
import "../../components"

// A row on a Settings page that opens another page: glyph, title and a short description.
Item {
    id: link
    property string glyph: ""
    property string title: ""
    property string detail: ""
    signal clicked()

    width: parent ? parent.width : 0
    height: 60

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: -Theme.pageMargin
        anchors.rightMargin: -Theme.pageMargin
        color: Theme.pressed
        visible: area.pressed
    }
    Glyph {
        id: icon
        anchors.verticalCenter: parent.verticalCenter
        width: 26
        height: 26
        name: link.glyph
        color: Theme.accent
        stroke: 1.6
    }
    Column {
        anchors.left: icon.right
        anchors.leftMargin: 16
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        Text {
            text: link.title
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody + 2
        }
        Text {
            width: parent.width
            elide: Text.ElideRight
            text: link.detail
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
        }
    }
    MouseArea {
        id: area
        anchors.fill: parent
        onClicked: link.clicked()
    }
}
