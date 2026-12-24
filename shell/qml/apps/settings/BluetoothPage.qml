import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// Bluetooth: on/off, the paired devices and the ones around (looked for while the page is open);
// tap one to pair and connect, disconnect or forget it.
SettingsPage {
    id: page
    title: "Bluetooth"
    property string selected: ""

    Component.onCompleted: Bluetooth.scanning = true
    Component.onDestruction: Bluetooth.scanning = false

    ToggleSwitch {
        label: "Status"
        enabled: Bluetooth.available
        on: Bluetooth.enabled
        onToggled: (on) => Bluetooth.enabled = on
    }
    Note {
        visible: !Bluetooth.available
        text: "No Bluetooth adapter was found (is bluetooth.service running?)."
    }
    Note {
        visible: Bluetooth.available && !Bluetooth.enabled
        text: "Turn on Bluetooth to connect headphones, speakers and other devices."
    }
    Note {
        visible: Bluetooth.enabled && devices.count === 0
        text: "Looking for devices… Make sure the device is in pairing mode."
    }
    Repeater {
        id: devices
        model: Bluetooth.enabled ? Bluetooth.devices : null
        delegate: BluetoothRow {
            // the row's own properties, filled from the model
            required path
            required name
            required kind
            required paired
            required connected
            required busy
            expanded: page.selected === path
            onToggled: page.selected = expanded ? "" : path
        }
    }
}
