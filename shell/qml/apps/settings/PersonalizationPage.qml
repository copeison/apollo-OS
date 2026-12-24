import QtQuick
import QtCore

import "../../style"

// Personalization: the accent colour (Start tiles, toggles, highlights everywhere).
SettingsPage {
    title: "Colors"

    Settings {
        id: settings
        category: "start"
        property string accent: "cobalt"
    }

    Text {
        text: "Accent color"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    Grid {
        id: swatches
        columns: 5
        spacing: 6
        readonly property real size: (parent.width - (columns - 1) * spacing) / columns
        Repeater {
            model: Object.keys(Theme.accents)
            Rectangle {
                required property string modelData
                width: swatches.size
                height: swatches.size
                color: Theme.accents[modelData]
                border.width: Theme.accentName === modelData ? 3 : 0
                border.color: Theme.foreground
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        Theme.accentName = modelData
                        settings.accent = modelData
                    }
                }
            }
        }
    }
}
