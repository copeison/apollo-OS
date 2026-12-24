import QtQuick

import "../style"

// A Windows 10 Mobile toggle: the setting's label above, then the switch (a rounded track with a
// knob; filled with the accent when on) and "On"/"Off" beside it. toggled(on) when tapped.
Item {
    id: toggle
    property string label: ""
    property bool on: false
    signal toggled(bool on)

    width: parent ? parent.width : 0
    height: column.height + 8
    opacity: enabled ? 1 : 0.4

    Column {
        id: column
        width: parent.width
        spacing: 6
        Text {
            visible: text.length > 0
            width: parent.width
            wrapMode: Text.Wrap
            text: toggle.label
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
        Row {
            spacing: 12
            Rectangle {
                id: track
                width: 44
                height: 20
                radius: 10
                color: toggle.on ? Theme.accent : "transparent"
                border.width: toggle.on ? 0 : 2
                border.color: Theme.foreground
                Rectangle {
                    width: 10
                    height: 10
                    radius: 5
                    anchors.verticalCenter: parent.verticalCenter
                    x: toggle.on ? parent.width - width - 5 : 5
                    color: Theme.foreground
                    Behavior on x { NumberAnimation { duration: Theme.durationFast; easing.type: Theme.easing } }
                }
            }
            Text {
                anchors.verticalCenter: track.verticalCenter
                text: toggle.on ? "On" : "Off"
                color: Theme.foreground
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
        }
    }
    MouseArea {
        anchors.fill: parent
        onClicked: toggle.toggled(!toggle.on)
    }
}
