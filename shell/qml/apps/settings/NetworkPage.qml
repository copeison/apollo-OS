import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// Network & wireless > Wi-Fi: on/off and the networks in range (rescanned while the page is open);
// tap one to connect, disconnect or forget it.
SettingsPage {
    id: page
    title: "Wi-Fi"
    property string selected: ""

    Component.onCompleted: Wifi.scanning = true
    Component.onDestruction: Wifi.scanning = false

    ToggleSwitch {
        label: "Wi-Fi networking"
        enabled: Wifi.available
        on: Wifi.enabled
        onToggled: (on) => Wifi.enabled = on
    }
    Note {
        visible: !Wifi.available
        text: "No Wi-Fi adapter was found."
    }
    Note {
        visible: Wifi.available && !Wifi.enabled
        text: "Turn on Wi-Fi to see the networks around you."
    }
    Note {
        visible: Wifi.enabled && networks.count === 0
        text: "Looking for networks…"
    }
    Repeater {
        id: networks
        model: Wifi.enabled ? Wifi.networks : null
        delegate: NetworkRow {
            required property string ssid
            required property int strength
            required property bool active
            required property bool known
            required property bool secured
            name: ssid
            signalStrength: strength
            current: active
            saved: known
            locked: secured
            expanded: page.selected === ssid
            onToggled: page.selected = expanded ? "" : ssid
        }
    }
}
