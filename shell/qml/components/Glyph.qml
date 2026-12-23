import QtQuick

import "../style"
import QtQuick.Shapes

// Simple line glyphs drawn on a 24x24 grid (no icon assets): back, start, search, wifi, arrow.
Item {
    id: g
    property string name: "back"
    property color color: Theme.foreground
    property real stroke: 1.6
    implicitWidth: 24
    implicitHeight: 24

    readonly property var paths: ({
        back: "M 20 12 L 4 12 M 11 5 L 4 12 L 11 19",
        arrow: "M 4 12 L 20 12 M 13 5 L 20 12 L 13 19",
        start: "M 5 5 L 19 5 L 19 19 L 5 19 Z M 9 9 L 15 9 L 15 15 L 9 15 Z",
        search: "M 10 3.5 A 6.5 6.5 0 1 1 9.99 3.5 M 14.8 14.8 L 20.5 20.5",
        wifi: "M 2.5 9 Q 12 0.5 21.5 9 M 6 12.5 Q 12 7 18 12.5 M 9.5 16 Q 12 13.8 14.5 16 M 12 19.5 L 12 19.6",
        wifioff: "M 2.5 9 Q 12 0.5 21.5 9 M 6 12.5 Q 12 7 18 12.5 M 9.5 16 Q 12 13.8 14.5 16 M 3 3 L 21 21",
        plus: "M 12 4 L 12 20 M 4 12 L 20 12"
    })

    Shape {
        anchors.centerIn: parent
        width: 24
        height: 24
        scale: Math.min(g.width, g.height) / 24
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: g.color
            strokeWidth: g.stroke
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: g.paths[g.name] || "" }
        }
    }
}
