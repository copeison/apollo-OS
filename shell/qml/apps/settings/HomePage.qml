import QtQuick

// Settings home: the categories.
SettingsPage {
    id: home
    title: "Settings"
    signal open(string page)

    SettingsLink {
        glyph: "wifi"
        title: "Network & wireless"
        detail: "Wi-Fi"
        onClicked: home.open("NetworkPage")
    }
    SettingsLink {
        glyph: "display"
        title: "Display"
        detail: "Brightness, screen timeout"
        onClicked: home.open("DisplayPage")
    }
    SettingsLink {
        glyph: "palette"
        title: "Personalization"
        detail: "Accent color"
        onClicked: home.open("PersonalizationPage")
    }
    SettingsLink {
        glyph: "info"
        title: "About"
        detail: "Device, software, storage"
        onClicked: home.open("AboutPage")
    }
}
