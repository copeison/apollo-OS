import QtQuick
import QtQuick.Controls
import QtCore
import Ginna.Shell

import "../../style"
import "../../components"

// Date & time: automatic time, 12/24-hour clock, time zone, and the clock by hand.
SettingsPage {
    id: page
    title: "Date & time"
    property bool failed: false

    Settings {
        id: settings
        category: "time"
        property bool clock24: false
    }
    Timer {
        // the clock shown on this page
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: now.text = Qt.formatDateTime(new Date(), "dddd, MMMM d, yyyy  " + Theme.timeFormat)
    }

    Text {
        id: now
        width: parent.width
        color: Theme.foreground
        font.family: Theme.fontSemilight
        font.pixelSize: Theme.fontTitle - 4
        bottomPadding: 10
    }
    ToggleSwitch {
        label: "Set time automatically"
        enabled: TimeSettings.canAutomatic
        on: TimeSettings.automatic
        onToggled: (on) => {
            TimeSettings.automatic = on
            page.failed = TimeSettings.automatic !== on
        }
    }
    ToggleSwitch {
        label: "24-hour clock"
        on: Theme.clock24
        onToggled: (on) => {
            Theme.clock24 = on
            settings.clock24 = on
        }
    }
    ValueLink {
        label: "Time zone"
        value: TimeSettings.timezone + "  (" + TimeSettings.offsetLabel(TimeSettings.timezone) + ")"
        onClicked: page.StackView.view.push(Qt.resolvedUrl("TimezonePage.qml"))
    }
    ValueLink {
        label: "Date and time"
        value: TimeSettings.automatic ? "set automatically" : "set by hand"
        enabled: !TimeSettings.automatic
        onClicked: page.StackView.view.push(Qt.resolvedUrl("DateTimePage.qml"))
    }
    Note {
        visible: page.failed
        text: "That was not allowed: the phone user needs the polkit rule 50-apollo-settings.rules."
    }
}
