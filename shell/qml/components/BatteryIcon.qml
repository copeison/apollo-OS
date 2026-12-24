import QtQuick
import QtQuick.Shapes

import "../style"

// A horizontal battery filled to the level, with a bolt while charging. Low (under 20 %) and
// not charging: the fill turns red.
Item {
    id: icon
    property int level: 0
    property bool charging: false
    property color color: Theme.foreground

    implicitWidth: 22
    implicitHeight: 11

    readonly property bool low: level < 20 && !charging

    Rectangle {
        id: body
        width: parent.width - 2
        height: parent.height
        color: "transparent"
        border.color: icon.color
        border.width: 1
        radius: 1

        Rectangle {
            x: 2
            y: 2
            height: parent.height - 4
            width: Math.max(1, (parent.width - 4) * Math.max(0, Math.min(icon.level, 100)) / 100)
            color: icon.low ? "#e51400" : icon.color
            visible: !icon.charging
        }
    }
    // the terminal
    Rectangle {
        anchors.left: body.right
        anchors.verticalCenter: parent.verticalCenter
        width: 2
        height: parent.height / 2.4
        color: icon.color
    }
    // the bolt, inside the outline
    Shape {
        visible: icon.charging
        anchors.centerIn: body
        width: 10
        height: 9
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            fillColor: icon.color
            strokeColor: "transparent"
            PathSvg { path: "M 6 0 L 1 5 L 4.5 5 L 3.5 9 L 9 3.5 L 5.5 3.5 Z" }
        }
    }
}
