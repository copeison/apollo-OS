import QtQuick

import "../../style"
import "../../components"

// An album's (or artist's, playlist's) picture; a music note on the accent colour when there is
// none or it has not loaded yet.
Rectangle {
    id: art
    property string source: ""
    color: Theme.accent
    clip: true

    Glyph {
        anchors.centerIn: parent
        width: parent.width * 0.4
        height: width
        name: "music"
        stroke: Math.max(1.4, 1.6 * 24 / Math.max(24, width * 0.4))
        visible: image.status !== Image.Ready
    }
    Image {
        id: image
        anchors.fill: parent
        source: art.source
        sourceSize: Qt.size(Math.ceil(art.width * 2), Math.ceil(art.height * 2))
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        visible: status === Image.Ready
    }
}
