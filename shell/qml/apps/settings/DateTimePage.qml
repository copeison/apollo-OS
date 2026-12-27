import QtQuick
import QtQuick.Controls
import Ginna.Shell

import "../../style"

// Setting the clock by hand (automatic time off): looping wheels for the date and the time, then
// "set".
SettingsPage {
    id: page
    title: "Date and time"
    readonly property date start: new Date()
    readonly property var months: ["January", "February", "March", "April", "May", "June", "July",
                                   "August", "September", "October", "November", "December"]
    readonly property int firstYear: 2020

    component Wheel: Tumbler {
        id: wheel
        property var labels: []
        width: 64
        height: 150
        visibleItemCount: 3
        model: labels.length
        delegate: Text {
            required property int index
            text: wheel.labels[index]
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            opacity: 1 - Math.abs(Tumbler.displacement) / (wheel.visibleItemCount / 2) * 0.7
            color: Math.abs(Tumbler.displacement) < 0.5 ? Theme.foreground : Theme.subtle
            font.family: Theme.fontSemilight
            font.pixelSize: Theme.fontTitle
        }
        background: Rectangle {
            y: wheel.height / 3
            width: wheel.width
            height: wheel.height / 3
            color: "transparent"
            border.color: Theme.accent
            border.width: 2
        }
    }
    function range(from, to, pad) {
        const r = []
        for (let i = from; i <= to; i++)
            r.push(pad ? String(i).padStart(2, "0") : String(i))
        return r
    }

    Text {
        text: "Date"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    Row {
        spacing: 8
        Wheel { id: month; width: 130; labels: page.months; currentIndex: page.start.getMonth() }
        Wheel { id: day; labels: page.range(1, 31); currentIndex: page.start.getDate() - 1 }
        Wheel { id: year; width: 80; labels: page.range(page.firstYear, 2045); currentIndex: page.start.getFullYear() - page.firstYear }
    }
    Text {
        text: "Time"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    Row {
        spacing: 8
        Wheel { id: hour; labels: page.range(0, 23, true); currentIndex: page.start.getHours() }
        Wheel { id: minute; labels: page.range(0, 59, true); currentIndex: page.start.getMinutes() }
    }
    Item { width: 1; height: 8 }
    Rectangle {
        width: 120
        height: 40
        color: setArea.pressed ? Theme.accent : "transparent"
        border.color: Theme.foreground
        border.width: 2
        Text {
            anchors.centerIn: parent
            text: "set"
            color: Theme.foreground
            font.family: Theme.fontSemibold
            font.pixelSize: Theme.fontBody
        }
        MouseArea {
            id: setArea
            anchors.fill: parent
            onClicked: {
                const y = page.firstYear + year.currentIndex
                // 31 February is the last day of February, not 3 March
                const lastDay = new Date(y, month.currentIndex + 1, 0).getDate()
                const t = new Date(y, month.currentIndex, Math.min(day.currentIndex + 1, lastDay),
                                   hour.currentIndex, minute.currentIndex)
                if (TimeSettings.setTime(t))
                    page.StackView.view.pop()
                else
                    failed.visible = true
            }
        }
    }
    Note {
        id: failed
        visible: false
        text: "The clock could not be set (turn automatic time off; the phone user needs the polkit rule 50-apollo-settings.rules)."
    }
}
