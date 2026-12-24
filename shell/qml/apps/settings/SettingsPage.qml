import QtQuick

import "../../style"

// A Settings page, Windows 10 Mobile style: "SETTINGS" small and the page title large, then the
// page's content in a scrolling column (put children straight inside).
Item {
    id: page
    property string title: ""
    default property alias content: column.data

    Flickable {
        anchors.fill: parent
        contentHeight: header.height + column.height + 24
        boundsBehavior: Flickable.DragOverBounds
        clip: true

        Column {
            id: header
            x: Theme.pageMargin
            y: 10
            width: parent.width - 2 * Theme.pageMargin
            bottomPadding: 14
            Text {
                text: "SETTINGS"
                color: Theme.foreground
                font.family: Theme.fontSemibold
                font.pixelSize: Theme.fontCaption
            }
            Text {
                text: page.title.toLowerCase()
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: Theme.fontHeader - 8
            }
        }
        Column {
            id: column
            anchors.top: header.bottom
            x: Theme.pageMargin
            width: parent.width - 2 * Theme.pageMargin
            spacing: 6
        }
    }
}
