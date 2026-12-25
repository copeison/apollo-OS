import QtQuick

import "../../style"
import "../../components"
import "format.js" as Format

// One file or folder in the list: its icon (a picture shows itself), name, and the date and
// size, or in search results the folder it is in. In select mode a check box comes first.
Item {
    id: row
    required property string name
    required property string filePath
    required property bool isDir
    required property real size
    required property var modified
    required property string kind
    required property string location
    required property int index

    property bool selecting: false
    property bool selected: false
    property bool searching: false
    property bool cut: false          // in the clipboard to be moved: shown faded
    signal clicked()
    signal held()

    height: 60
    opacity: cut ? 0.5 : 1

    Rectangle {
        anchors.fill: parent
        color: area.pressed ? Theme.pressed : "transparent"
    }

    // check box
    Rectangle {
        id: check
        x: Theme.pageMargin
        anchors.verticalCenter: parent.verticalCenter
        width: row.selecting ? 22 : 0
        height: 22
        visible: row.selecting
        color: row.selected ? Theme.accent : "transparent"
        border.width: row.selected ? 0 : 2
        border.color: Theme.foreground
        Glyph {
            anchors.centerIn: parent
            width: 16
            height: 16
            name: "check"
            stroke: 2.2
            visible: row.selected
        }
    }

    Rectangle {
        id: icon
        anchors.left: check.right
        anchors.leftMargin: row.selecting ? 12 : Theme.pageMargin
        anchors.verticalCenter: parent.verticalCenter
        width: 44
        height: 44
        color: row.isDir ? Theme.accent : Theme.chrome
        clip: true
        Glyph {
            anchors.centerIn: parent
            width: 26
            height: 26
            name: Format.glyph(row.kind)
            visible: thumb.status !== Image.Ready
        }
        Image {
            id: thumb
            anchors.fill: parent
            visible: row.kind === "image"
            source: row.kind === "image" ? "file://" + row.filePath : ""
            sourceSize: Qt.size(88, 88)
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
        }
    }

    Column {
        anchors.left: icon.right
        anchors.leftMargin: 12
        anchors.right: parent.right
        anchors.rightMargin: Theme.pageMargin
        anchors.verticalCenter: parent.verticalCenter
        spacing: 1
        Text {
            width: parent.width
            text: row.name
            elide: Text.ElideMiddle
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody + 2
        }
        Text {
            width: parent.width
            elide: Text.ElideMiddle
            text: {
                if (row.searching)
                    return row.location === "" ? "here" : row.location
                const date = Qt.formatDateTime(row.modified, "d/M/yyyy h:mm")
                return row.isDir ? date : date + "   " + Format.size(row.size)
            }
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        onClicked: row.clicked()
        onPressAndHold: row.held()
    }
}
