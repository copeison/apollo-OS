import QtQuick

import "../../style"

// A Windows Phone context menu: a box of lowercase actions over the dimmed page, from the top.
// open(title, items) with items [{ label, action, enabled }]; picking one calls its action.
Item {
    id: menu
    visible: false
    property string title: ""
    property var items: []

    function open(title, items) {
        menu.title = title
        menu.items = items
        visible = true
    }
    function close() { visible = false }

    MouseArea {
        anchors.fill: parent
        onClicked: menu.close()
        Rectangle {
            anchors.fill: parent
            color: "#99000000"
        }
    }
    Rectangle {
        id: box
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: column.height + Theme.statusBarHeight + 16
        color: Theme.chrome
        MouseArea { anchors.fill: parent }
        Column {
            id: column
            y: Theme.statusBarHeight + 8
            width: parent.width
            Text {
                x: Theme.pageMargin
                width: parent.width - 2 * Theme.pageMargin
                bottomPadding: 6
                visible: menu.title !== ""
                text: menu.title
                elide: Text.ElideMiddle
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontCaption
            }
            Repeater {
                model: menu.items
                Item {
                    required property var modelData
                    readonly property bool usable: modelData.enabled === undefined || modelData.enabled
                    width: column.width
                    height: 44
                    Rectangle {
                        anchors.fill: parent
                        color: itemArea.pressed ? Theme.pressed : "transparent"
                    }
                    Text {
                        x: Theme.pageMargin
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.label
                        color: parent.usable ? Theme.foreground : Theme.subtle
                        font.family: Theme.fontRegular
                        font.pixelSize: Theme.fontTitle * 0.8
                    }
                    MouseArea {
                        id: itemArea
                        anchors.fill: parent
                        enabled: parent.usable
                        onClicked: {
                            menu.close()
                            parent.modelData.action()
                        }
                    }
                }
            }
        }
    }
}
