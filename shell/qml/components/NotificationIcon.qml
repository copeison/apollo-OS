import QtQuick
import Ginna.Shell

import "../style"

// The icon of a notification on an accent tile: the icon it came with, else its app's icon (from
// the desktop entry), else the first letter of the app name.
Rectangle {
    id: tile
    property string icon: ""
    property string desktopEntry: ""
    property string appName: ""

    readonly property string source: {
        if (icon)
            return icon
        const app = desktopEntry ? AppModel.get(desktopEntry) : null
        return app && app.icon ? app.icon : ""
    }

    width: 32
    height: 32
    color: Theme.accent

    Image {
        id: image
        anchors.centerIn: parent
        width: 22
        height: 22
        sourceSize: Qt.size(44, 44)
        fillMode: Image.PreserveAspectFit
        source: tile.source
        visible: status === Image.Ready
    }
    Text {
        anchors.centerIn: parent
        visible: !image.visible
        text: tile.appName ? tile.appName[0].toUpperCase() : "!"
        color: Theme.foreground
        font.family: Theme.fontLight
        font.pixelSize: 20
    }
}
