import QtQuick
import Ginna.Shell

import "../../style"
import "format.js" as Format

// A file's or folder's properties, full screen.
Rectangle {
    id: view
    color: Theme.background
    visible: false
    property var info: ({})

    function open(path) {
        info = Files.properties(path)
        visible = true
    }
    function close() { visible = false }

    MouseArea { anchors.fill: parent }

    Flickable {
        anchors.fill: parent
        contentHeight: column.height + 40
        clip: true
        Column {
            id: column
            x: Theme.pageMargin
            y: Theme.statusBarHeight + 10
            width: parent.width - 2 * Theme.pageMargin
            spacing: 4
            Text {
                text: "PROPERTIES"
                color: Theme.foreground
                font.family: Theme.fontSemibold
                font.pixelSize: Theme.fontCaption
            }
            Text {
                width: parent.width
                bottomPadding: 14
                text: view.info.name || ""
                elide: Text.ElideMiddle
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: Theme.fontHeader - 10
            }
            Repeater {
                model: [
                    { label: "Type", value: view.info.type },
                    { label: "Location", value: view.info.location },
                    { label: "Size", value: view.info.size !== undefined
                        ? Format.size(view.info.size) + " (" + Number(view.info.size).toLocaleString(Qt.locale(), "f", 0) + " bytes)" : undefined },
                    { label: "Contains", value: view.info.contents },
                    { label: "Modified", value: view.info.modified },
                    { label: "Created", value: view.info.created },
                    { label: "Permissions", value: view.info.permissions },
                    { label: "Owner", value: view.info.owner }
                ].filter(r => r.value !== undefined && r.value !== "")
                Column {
                    required property var modelData
                    width: column.width
                    bottomPadding: 10
                    Text {
                        text: modelData.label
                        color: Theme.subtle
                        font.family: Theme.fontRegular
                        font.pixelSize: Theme.fontCaption + 1
                    }
                    Text {
                        width: parent.width
                        text: modelData.value
                        wrapMode: Text.WrapAnywhere
                        color: Theme.foreground
                        font.family: Theme.fontRegular
                        font.pixelSize: Theme.fontBody
                    }
                }
            }
        }
    }
}
