import QtQuick

import "../style"
import QtQuick.Shapes

// Simple line glyphs drawn on a 24x24 grid (no icon assets): navigation, status and keyboard keys.
Item {
    id: g
    property string name: "back"
    property color color: Theme.foreground
    property real stroke: 1.6
    property bool filled: false     // fill closed paths too (shift while shifted)
    implicitWidth: 24
    implicitHeight: 24

    readonly property var paths: ({
        back: "M 20 12 L 4 12 M 11 5 L 4 12 L 11 19",
        arrow: "M 4 12 L 20 12 M 13 5 L 20 12 L 13 19",
        start: "M 5 5 L 19 5 L 19 19 L 5 19 Z M 9 9 L 15 9 L 15 15 L 9 15 Z",
        search: "M 10 3.5 A 6.5 6.5 0 1 1 9.99 3.5 M 14.8 14.8 L 20.5 20.5",
        wifi: "M 2.5 9 Q 12 0.5 21.5 9 M 6 12.5 Q 12 7 18 12.5 M 9.5 16 Q 12 13.8 14.5 16 M 12 19.5 L 12 19.6",
        wifioff: "M 2.5 9 Q 12 0.5 21.5 9 M 6 12.5 Q 12 7 18 12.5 M 9.5 16 Q 12 13.8 14.5 16 M 3 3 L 21 21",
        plus: "M 12 4 L 12 20 M 4 12 L 20 12",
        // signal strength: the wifi glyph's arcs one by one (drawn over a dim full wifi glyph)
        wifi0: "M 12 19.5 L 12 19.6",
        wifi1: "M 9.5 16 Q 12 13.8 14.5 16 M 12 19.5 L 12 19.6",
        wifi2: "M 6 12.5 Q 12 7 18 12.5 M 9.5 16 Q 12 13.8 14.5 16 M 12 19.5 L 12 19.6",
        // sound
        volume: "M 3.5 9 L 7.5 9 L 12.5 4.5 L 12.5 19.5 L 7.5 15 L 3.5 15 Z M 15.5 9 Q 17.5 12 15.5 15 M 18 6.5 Q 22 12 18 17.5",
        mute: "M 3.5 9 L 7.5 9 L 12.5 4.5 L 12.5 19.5 L 7.5 15 L 3.5 15 Z M 15.5 9.5 L 20.5 14.5 M 20.5 9.5 L 15.5 14.5",
        headphones: "M 4 15 L 4 12 A 8 8 0 0 1 20 12 L 20 15 M 4 14 L 7.5 14 L 7.5 20 L 4 20 Z M 20 14 L 16.5 14 L 16.5 20 L 20 20 Z",
        lock: "M 6.5 11 L 17.5 11 L 17.5 20.5 L 6.5 20.5 Z M 9 11 L 9 8 A 3 3 0 0 1 15 8 L 15 11",
        // camera
        camera: "M 3 8 L 7.5 8 L 9 5.5 L 15 5.5 L 16.5 8 L 21 8 L 21 19 L 3 19 Z M 12 9.5 A 3.5 3.5 0 1 1 11.99 9.5",
        video: "M 2.5 7 L 15 7 L 15 17 L 2.5 17 Z M 15 10.5 L 21.5 7 L 21.5 17 L 15 13.5 Z",
        // photos
        photos: "M 3 5 L 21 5 L 21 19 L 3 19 Z M 3 16 L 9 10.5 L 13.5 15 L 16 12.5 L 21 17 M 16 8 A 1.3 1.3 0 1 1 15.99 8",
        play: "M 8 5 L 19 12 L 8 19 Z",
        delete: "M 4 6.5 L 20 6.5 M 9.5 6.5 L 9.5 4 L 14.5 4 L 14.5 6.5 M 6 6.5 L 7 20 L 17 20 L 18 6.5 M 10 10 L 10 16.5 M 14 10 L 14 16.5",
        cameraswitch: "M 3 8 L 7.5 8 L 9 5.5 L 15 5.5 L 16.5 8 L 21 8 L 21 19 L 3 19 Z M 8.5 12.5 A 3.5 3.5 0 0 1 15 11 M 15.5 13.5 A 3.5 3.5 0 0 1 9 15 M 15 8.8 L 15 11 L 12.8 11 M 9 17.2 L 9 15 L 11.2 15",
        // settings
        bluetooth: "M 7 7.5 L 17 16.5 L 12 21 L 12 3 L 17 7.5 L 7 16.5",
        battery: "M 2.5 8 L 18.5 8 L 18.5 16 L 2.5 16 Z M 21 10.5 L 21 13.5 M 5.5 11 L 5.5 13 M 8.5 11 L 8.5 13 M 11.5 11 L 11.5 13",
        display: "M 12 8 A 4 4 0 1 1 11.99 8 M 12 2 L 12 4.5 M 12 19.5 L 12 22 M 2 12 L 4.5 12 M 19.5 12 L 22 12 M 4.9 4.9 L 6.7 6.7 M 17.3 17.3 L 19.1 19.1 M 4.9 19.1 L 6.7 17.3 M 17.3 6.7 L 19.1 4.9",
        palette: "M 12 3 A 9 9 0 1 0 12 21 Q 14 21 13.5 18.5 Q 13 16 15.5 16 L 18 16 Q 21 16 21 12 A 9 9 0 0 0 12 3 M 7.5 11 L 7.6 11 M 10 7.5 L 10.1 7.5 M 14.5 7.5 L 14.6 7.5",
        clock: "M 12 3 A 9 9 0 1 1 11.99 3 M 12 7 L 12 12 L 15.5 14",
        info: "M 12 3 A 9 9 0 1 1 11.99 3 M 12 11 L 12 17 M 12 7.5 L 12 7.6",
        // keyboard
        shift: "M 12 3.5 L 3.5 12 L 8.5 12 L 8.5 19 L 15.5 19 L 15.5 12 L 20.5 12 Z",
        capslock: "M 12 3.5 L 3.5 11 L 8.5 11 L 8.5 16 L 15.5 16 L 15.5 11 L 20.5 11 Z M 8.5 20 L 15.5 20",
        backspace: "M 8 5 L 21 5 L 21 19 L 8 19 L 2 12 Z M 11.5 9 L 17.5 15 M 17.5 9 L 11.5 15",
        enter: "M 20 5 L 20 13 L 5 13 M 10 8 L 5 13 L 10 18",
        done: "M 4 12.5 L 9.5 18 L 20 6.5",
        globe: "M 12 3 A 9 9 0 1 1 11.99 3 M 3 12 L 21 12 M 12 3 Q 5.5 12 12 21 M 12 3 Q 18.5 12 12 21",
        hidekeyboard: "M 3 3.5 L 21 3.5 L 21 14 L 3 14 Z M 6.5 7 L 6.6 7 M 10 7 L 10.1 7 M 13.9 7 L 14 7 M 17.4 7 L 17.5 7 M 8 10.5 L 16 10.5 M 9 17.5 L 12 20.5 L 15 17.5"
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
            fillColor: g.filled ? g.color : "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: g.paths[g.name] || "" }
        }
    }
}
