import QtQuick
import Ginna.Shell

import "../../style"

// About: what the phone is and runs.
SettingsPage {
    title: "About"

    function gigabytes(bytes) { return (bytes / 1073741824).toFixed(1) + " GB" }
    readonly property var storage: SystemInfo.storage()

    component Fact: Column {
        property string label
        property string value
        width: parent ? parent.width : 0
        bottomPadding: 8
        Text {
            text: parent.label
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption + 1
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: parent.value
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody + 1
        }
    }

    // the Apollo OS mark on the accent colour, and the name
    Row {
        spacing: 14
        bottomPadding: 18
        Rectangle {
            width: 64
            height: 64
            color: Theme.accent
            Image {
                anchors.fill: parent
                source: "../../icons/apollo.svg"
                sourceSize: Qt.size(128, 128)
            }
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: "apollo OS"
            color: Theme.foreground
            font.family: Theme.fontLight
            font.pixelSize: 40
        }
    }

    Fact { label: "Device"; value: SystemInfo.deviceName + " (" + SystemInfo.codename + ")" }
    Fact { label: "Software"; value: "Apollo OS, " + SystemInfo.osName }
    Fact { label: "Kernel"; value: "Linux " + SystemInfo.kernel }
    Fact { label: "Processor"; value: SystemInfo.processor }
    Fact { label: "Memory"; value: gigabytes(SystemInfo.memoryBytes) }
    Fact { label: "Storage"; value: gigabytes(storage.free) + " free of " + gigabytes(storage.total) }
}
