import QtQuick
import Ginna.Shell

// Settings home: the categories.
SettingsPage {
    id: home
    title: "Settings"
    signal open(string page)

    SettingsLink {
        glyph: "wifi"
        title: "Network & wireless"
        detail: !Wifi.enabled ? "Wi-Fi off" : Wifi.connectedSsid.length ? "Wi-Fi: " + Wifi.connectedSsid : "Wi-Fi on, not connected"
        onClicked: home.open("NetworkPage")
    }
    SettingsLink {
        glyph: "bluetooth"
        title: "Bluetooth"
        detail: !Bluetooth.available ? "Not available"
            : !Bluetooth.enabled ? "Off"
            : Bluetooth.connectedName.length ? "Connected to " + Bluetooth.connectedName : "On"
        onClicked: home.open("BluetoothPage")
    }
    SettingsLink {
        glyph: "display"
        title: "Display"
        detail: "Brightness, screen timeout"
        onClicked: home.open("DisplayPage")
    }
    SettingsLink {
        glyph: "volume"
        title: "Sound"
        detail: !Volume.available ? "Sound off" : Volume.muted ? "Muted" : "Volume " + Volume.level
        onClicked: home.open("SoundPage")
    }
    SettingsLink {
        glyph: "battery"
        title: "Battery"
        detail: !Battery.available ? "No battery information"
            : Battery.level + "%" + (Battery.charging ? ", charging" : Battery.state === "full" ? ", fully charged" : "")
        onClicked: home.open("BatteryPage")
    }
    SettingsLink {
        glyph: "lock"
        title: "Sign-in options"
        detail: SignIn.mode === "pin" ? "PIN" : SignIn.mode === "password" ? "Password" : "No PIN or password"
        onClicked: home.open("SignInPage")
    }
    SettingsLink {
        glyph: "clock"
        title: "Date & time"
        detail: "Time zone, 24-hour clock, automatic time"
        onClicked: home.open("TimePage")
    }
    SettingsLink {
        glyph: "globe"
        title: "Region & language"
        detail: "Language and formats for apps"
        onClicked: home.open("LocalePage")
    }
    SettingsLink {
        glyph: "palette"
        title: "Personalization"
        detail: "Accent color, backgrounds"
        onClicked: home.open("PersonalizationPage")
    }
    SettingsLink {
        glyph: "developer"
        title: "For developers"
        detail: DeveloperOptions.systemFiles ? "System files shown in Files" : "Developer options"
        onClicked: home.open("DeveloperPage")
    }
    SettingsLink {
        glyph: "info"
        title: "About"
        detail: "Device, software, storage"
        onClicked: home.open("AboutPage")
    }
}
