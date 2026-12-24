import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// Battery: the level, whether it is charging, the time left, and the raw numbers.
SettingsPage {
    id: page
    title: "Battery"

    function duration(minutes) {
        if (minutes < 0)
            return "—"
        const days = Math.floor(minutes / 1440)
        const hours = Math.floor(minutes % 1440 / 60)
        const mins = minutes % 60
        if (days > 0)
            return days + (days === 1 ? " day " : " days ") + hours + (hours === 1 ? " hour" : " hours")
        if (hours > 0)
            return hours + (hours === 1 ? " hour " : " hours ") + mins + " min"
        return mins + " min"
    }

    readonly property string stateText: Battery.state === "charging" ? "charging"
        : Battery.state === "full" ? "fully charged"
        : Battery.state === "not charging" ? "plugged in, not charging"
        : "on battery"

    Note {
        visible: !Battery.available
        text: "No battery information: the kernel's battery monitor is not loaded."
    }

    Row {
        visible: Battery.available
        topPadding: 6
        spacing: 14
        Text {
            text: Battery.level + "%"
            color: Theme.foreground
            font.family: Theme.fontLight
            font.pixelSize: Theme.fontHeader
        }
        Column {
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 8
            spacing: 4
            BatteryIcon {
                level: Battery.level
                charging: Battery.charging || Battery.state === "full"
            }
            Text {
                text: page.stateText
                color: Theme.accent
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontCaption + 1
            }
        }
    }

    Column {
        visible: Battery.available && Battery.state !== "full" && Battery.state !== "not charging"
        width: parent.width
        topPadding: 6
        Text {
            text: Battery.charging ? "Time until full" : "Estimated time remaining"
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
        Text {
            text: Battery.minutesLeft < 0 ? "working it out…" : page.duration(Battery.minutesLeft)
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption + 1
        }
    }

    Column {
        visible: Battery.available
        width: parent.width
        topPadding: 6
        spacing: 2
        Text {
            text: "Details"
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
        Repeater {
            model: [
                ["Voltage", (Battery.voltageMv / 1000).toFixed(2) + " V"],
                ["Current", (Battery.currentMa > 0 ? "+" : "") + Battery.currentMa + " mA"],
                ["Health", Battery.health],
                ["Capacity", "3550 mAh"]
            ]
            Item {
                width: parent.width
                height: label.height
                Text {
                    id: label
                    text: modelData[0]
                    color: Theme.subtle
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption + 1
                }
                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 90
                    text: modelData[1]
                    color: Theme.foreground
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption + 1
                }
            }
        }
    }

    Note {
        visible: Battery.available
        text: "The percentage is estimated from the battery voltage and the current flowing in and out, so it may take a charge cycle to settle. Charging uses the power chip's own settings."
    }
}
