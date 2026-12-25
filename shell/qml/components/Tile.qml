import QtQuick

import "../style"

// A Start tile: accent square with the app icon (or its initial) and, from medium size up,
// the name in the bottom-left corner. Tilts towards the touch point while pressed.
Item {
    id: tile
    property string label
    property url icon
    property string size: "medium"          // small (1x1), medium (2x2), wide (4x2)
    property color tileColor: Theme.accent
    // tile picture: the part of `picture` (pictureSize big) under the tile, which is at
    // pictureOffset on it
    property url picture: ""
    property size pictureSize
    property point pictureOffset
    signal clicked()
    signal held()

    Rectangle {
        id: face
        anchors.fill: parent
        color: tile.picture != "" ? "transparent" : tile.tileColor
        antialiasing: true
        clip: tile.picture != ""

        Image {
            x: -tile.pictureOffset.x
            y: -tile.pictureOffset.y
            width: tile.pictureSize.width
            height: tile.pictureSize.height
            visible: tile.picture != ""
            source: tile.picture
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
        }

        Image {
            id: img
            anchors.centerIn: parent
            anchors.verticalCenterOffset: tile.size === "small" ? 0 : -6
            width: tile.size === "small" ? parent.width * 0.5 : Math.min(parent.width, parent.height) * 0.42
            height: width
            source: tile.icon
            sourceSize: Qt.size(width * 2, height * 2)
            fillMode: Image.PreserveAspectFit
            smooth: true
            visible: status === Image.Ready
        }
        Text {
            anchors.centerIn: img
            visible: !img.visible
            text: tile.label.length ? tile.label[0].toUpperCase() : ""
            color: Theme.foreground
            font.family: Theme.fontLight
            font.pixelSize: img.height * 0.9
        }
        Text {
            visible: tile.size !== "small"
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 6
            text: tile.label
            elide: Text.ElideRight
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontTile
        }

        // tilt: rotate away from the press point
        transform: Rotation {
            id: tilt
            origin.x: face.width / 2
            origin.y: face.height / 2
            axis { x: 0; y: 0; z: 0 }
            angle: 0
            Behavior on angle { NumberAnimation { duration: Theme.durationFast } }
        }
        scale: area.pressed ? 0.97 : 1
        Behavior on scale { NumberAnimation { duration: Theme.durationFast } }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        onPressed: (m) => {
            const dx = (m.x - width / 2) / (width / 2), dy = (m.y - height / 2) / (height / 2)
            tilt.axis.x = -dy; tilt.axis.y = dx
            tilt.angle = 10 * Math.min(1, Math.sqrt(dx * dx + dy * dy))
        }
        onReleased: tilt.angle = 0
        onCanceled: tilt.angle = 0
        onClicked: tile.clicked()
        onPressAndHold: tile.held()
    }
}
