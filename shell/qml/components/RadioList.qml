import QtQuick

import "../style"

// Windows Phone radio buttons: one choice of `options` ([{ label, value }]); `value` is the
// chosen one's value. chosen(value) when the user picks one.
Column {
    id: list
    property var options: []
    property var value
    signal chosen(var value)

    Repeater {
        model: list.options
        Item {
            required property var modelData
            readonly property bool selected: modelData.value === list.value
            width: list.width
            height: 40
            Rectangle {
                id: ring
                anchors.verticalCenter: parent.verticalCenter
                width: 20
                height: 20
                radius: 10
                color: "transparent"
                border.width: 2
                border.color: parent.selected ? Theme.accent : Theme.foreground
                Rectangle {
                    anchors.centerIn: parent
                    width: 10
                    height: 10
                    radius: 5
                    visible: parent.parent.selected
                    color: Theme.foreground
                }
            }
            Text {
                anchors.left: ring.right
                anchors.leftMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                text: modelData.label
                color: Theme.foreground
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    list.value = modelData.value
                    list.chosen(modelData.value)
                }
            }
        }
    }
}
