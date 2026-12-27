import QtQuick
import QtCore
import QtQuick.Controls
import Ginna.Shell

import "../../style"
import "../../components"

// Personalization: the accent colour (Start tiles, toggles, highlights everywhere), how many
// medium tiles fit side by side on Start, Start's
// background, as Windows 10 Mobile has it (none, a full-screen picture behind see-through tiles,
// or a tile picture seen only through the tiles) and the lock screen's (accent colour or a photo).
SettingsPage {
    id: page
    title: "Personalization"

    function choosePicture(target) {
        page.StackView.view.push(Qt.resolvedUrl("PicturePickerPage.qml"), { target: target })
    }

    Settings {
        id: settings
        category: "start"
        property string accent: "cobalt"
        property int tilesPerRow: 2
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

    // ---- Start layout ----
    Item { width: 1; height: 12 }
    Text {
        text: "Tiles per row"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    RadioList {
        width: parent.width
        value: String(Theme.tilesPerRow)
        options: [
            { label: "2 tiles", value: "2" },
            { label: "3 tiles", value: "3" },
            { label: "4 tiles", value: "4" }
        ]
        onChosen: (n) => {
            Theme.tilesPerRow = Number(n)
            settings.tilesPerRow = Number(n)
        }
    }

    // ---- Start background ----
    Item { width: 1; height: 12 }
    Text {
        text: "Start background"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    RadioList {
        width: parent.width
        value: Backgrounds.startImage != "" ? Backgrounds.startStyle : "none"
        options: [
            { label: "None", value: "none" },
            { label: "Full-screen image", value: "fullscreen" },
            { label: "Tile picture", value: "tile" }
        ]
        onChosen: (style) => {
            Backgrounds.startStyle = style
            if (style !== "none" && Backgrounds.startImage == "")
                page.choosePicture("start")
        }
    }
    Row {
        visible: Backgrounds.startStyle !== "none" && Backgrounds.startImage != ""
        spacing: 14
        Image {
            width: 60
            height: 120
            source: Backgrounds.startImage
            sourceSize: Qt.size(120, 240)
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: false
        }
        WpButton {
            anchors.verticalCenter: parent.verticalCenter
            text: "choose a photo"
            enabled: !Backgrounds.busy
            onClicked: page.choosePicture("start")
        }
    }
    Text {
        visible: Backgrounds.busy
        text: "Getting the picture ready…"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontCaption
    }

    Item {
        width: 1
        height: 12
        visible: transparency.visible
    }
    Text {
        visible: transparency.visible
        text: "Tile transparency"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    WpSlider {
        id: transparency
        width: parent.width
        visible: Backgrounds.startStyle === "fullscreen" && Backgrounds.startImage != ""
        value: Backgrounds.tileTransparency
        onMoved: (v) => Backgrounds.tileTransparency = v
    }

    // ---- lock screen background ----
    Item { width: 1; height: 12 }
    Text {
        text: "Lock screen background"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    RadioList {
        width: parent.width
        value: Backgrounds.lockImage != "" ? "picture" : "accent"
        options: [
            { label: "Accent color", value: "accent" },
            { label: "My picture", value: "picture" }
        ]
        onChosen: (choice) => {
            if (choice === "accent") {
                Backgrounds.clearLockPicture()
            } else if (Backgrounds.lockImage == "") {
                page.choosePicture("lock")
            }
        }
    }
    Row {
        visible: Backgrounds.lockImage != ""
        spacing: 14
        Image {
            width: 60
            height: 120
            source: Backgrounds.lockImage
            sourceSize: Qt.size(120, 240)
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: false
        }
        WpButton {
            anchors.verticalCenter: parent.verticalCenter
            text: "choose a photo"
            enabled: !Backgrounds.busy
            onClicked: page.choosePicture("lock")
        }
    }
}
