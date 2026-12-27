import QtQuick
import QtCore
import Ginna.Shell

import "../../style"
import "../../components"

// Display: brightness and how long the screen stays on without a touch.
SettingsPage {
    title: "Display"

    Settings {
        id: settings
        category: "display"
        property int timeout: Theme.screenTimeout
    }

    Text {
        text: "Brightness"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    WpSlider {
        width: parent.width
        enabled: Backlight.writable
        opacity: enabled ? 1 : 0.4
        value: Backlight.brightness
        onMoved: (v) => Backlight.brightness = v
    }
    Text {
        visible: !Backlight.writable
        width: parent.width
        wrapMode: Text.Wrap
        text: "The backlight cannot be changed: the video group needs write access (90-apollo-backlight.rules)."
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontCaption
    }

    Item { width: 1; height: 12 }
    Text {
        text: "Screen timeout"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    RadioList {
        width: parent.width
        value: Display.idleTimeout
        options: [
            { label: "30 seconds", value: 30 },
            { label: "1 minute", value: 60 },
            { label: "2 minutes", value: 120 },
            { label: "5 minutes", value: 300 },
            { label: "Never", value: 0 }
        ]
        onChosen: (seconds) => {
            Display.idleTimeout = seconds
            settings.timeout = seconds
        }
    }
}
