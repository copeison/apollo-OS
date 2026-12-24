import QtQuick
import QtQuick.Controls
import Ginna.Shell

import "../../style"

// The time zone: a searchable list of all zones; tap one to use it.
Item {
    id: page
    readonly property var zones: TimeSettings.timezones()
    property string filter: ""
    readonly property var shown: filter ? zones.filter(z => z.toLowerCase().indexOf(filter) >= 0) : zones

    Column {
        id: header
        x: Theme.pageMargin
        y: 10
        width: parent.width - 2 * Theme.pageMargin
        spacing: 8
        Text {
            text: "SETTINGS"
            color: Theme.foreground
            font.family: Theme.fontSemibold
            font.pixelSize: Theme.fontCaption
        }
        Text {
            text: "time zone"
            color: Theme.foreground
            font.family: Theme.fontLight
            font.pixelSize: Theme.fontHeader - 8
        }
        Rectangle {
            width: parent.width
            height: 36
            color: input.activeFocus ? Theme.foreground : "transparent"
            border.color: Theme.subtle
            border.width: input.activeFocus ? 0 : 1
            TextInput {
                id: input
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                verticalAlignment: TextInput.AlignVCenter
                color: activeFocus ? Theme.background : Theme.foreground
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                onTextChanged: page.filter = text.toLowerCase()
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !input.text.length
                    text: "Search (city or region)"
                    color: input.activeFocus ? "#99000000" : Theme.subtle
                    font: input.font
                }
            }
        }
    }

    ListView {
        anchors.top: header.bottom
        anchors.topMargin: 8
        anchors.bottom: parent.bottom
        width: parent.width
        clip: true
        model: page.shown
        delegate: Item {
            required property string modelData
            readonly property bool current: modelData === TimeSettings.timezone
            width: ListView.view.width
            height: 48
            Rectangle {
                anchors.fill: parent
                color: Theme.pressed
                visible: area.pressed
            }
            Column {
                x: Theme.pageMargin
                anchors.verticalCenter: parent.verticalCenter
                Text {
                    text: modelData.replace(/_/g, " ")
                    color: parent.parent.current ? Theme.accent : Theme.foreground
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontBody
                }
                Text {
                    text: TimeSettings.offsetLabel(modelData)
                    color: Theme.subtle
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption
                }
            }
            MouseArea {
                id: area
                anchors.fill: parent
                onClicked: {
                    Qt.inputMethod.hide()
                    if (TimeSettings.setTimezone(modelData))
                        page.StackView.view.pop()
                }
            }
        }
    }
}
