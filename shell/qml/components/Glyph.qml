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
    property bool sharp: false      // square ends and corners (the Apollo OS mark)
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
        developer: "M 8 7 L 3 12 L 8 17 M 16 7 L 21 12 L 16 17 M 14 5 L 10 19",
        // files
        folder: "M 2.5 6 L 9 6 L 11 8 L 21.5 8 L 21.5 19 L 2.5 19 Z",
        newfolder: "M 2.5 6 L 9 6 L 11 8 L 21.5 8 L 21.5 19 L 2.5 19 Z M 12 10.5 L 12 16.5 M 9 13.5 L 15 13.5",
        file: "M 6 3 L 14 3 L 19 8 L 19 21 L 6 21 Z M 14 3 L 14 8 L 19 8",
        document: "M 6 3 L 14 3 L 19 8 L 19 21 L 6 21 Z M 14 3 L 14 8 L 19 8 M 9 12 L 16 12 M 9 15 L 16 15 M 9 18 L 13 18",
        archive: "M 6 3 L 14 3 L 19 8 L 19 21 L 6 21 Z M 14 3 L 14 8 L 19 8 M 11 4 L 11 5.5 M 11 7.5 L 11 9 M 11 11 L 11 12.5 M 9.5 14.5 L 12.5 14.5 L 12.5 18 L 9.5 18 Z",
        music: "M 9 15.5 A 2.5 2.5 0 1 1 8.99 15.5 M 11.5 18 L 11.5 5 L 19 3.5 L 19 15.5 M 16.5 13 A 2.5 2.5 0 1 1 16.49 13",
        image: "M 3 5 L 21 5 L 21 19 L 3 19 Z M 3 16 L 9 10.5 L 13.5 15 L 16 12.5 L 21 17 M 16 8 A 1.3 1.3 0 1 1 15.99 8",
        select: "M 3.5 6 L 5.5 8 L 9 4.5 M 12 6.5 L 20.5 6.5 M 3.5 13 L 5.5 15 L 9 11.5 M 12 13.5 L 20.5 13.5 M 4 18 L 8.5 18 L 8.5 21 L 4 21 Z M 12 19.5 L 20.5 19.5",
        sort: "M 7 4 L 7 20 M 3.5 16.5 L 7 20 L 10.5 16.5 M 17 20 L 17 4 M 13.5 7.5 L 17 4 L 20.5 7.5",
        copy: "M 8.5 8.5 L 20 8.5 L 20 20 L 8.5 20 Z M 15.5 8.5 L 15.5 4 L 4 4 L 4 15.5 L 8.5 15.5",
        cut: "M 6.5 15 A 2.5 2.5 0 1 1 6.49 15 M 17.5 15 A 2.5 2.5 0 1 1 17.49 15 M 8.2 15.8 L 17 3 M 15.8 15.8 L 7 3",
        paste: "M 8 4.5 L 5 4.5 L 5 21 L 19 21 L 19 4.5 L 16 4.5 M 9 3 L 15 3 L 15 6 L 9 6 Z",
        rename: "M 4 20 L 5 15.5 L 16 4.5 L 19.5 8 L 8.5 19 Z M 13.5 7 L 17 10.5",
        pin: "M 9 3.5 L 15 3.5 L 14 9.5 L 17.5 13.5 L 6.5 13.5 L 10 9.5 Z M 12 13.5 L 12 20.5",
        unpin: "M 9 3.5 L 15 3.5 L 14 9.5 L 17.5 13.5 L 6.5 13.5 L 10 9.5 Z M 12 13.5 L 12 20.5 M 4 4 L 20 20",
        more: "M 5 12 L 5.2 12 M 12 12 L 12.2 12 M 19 12 L 19.2 12",
        close: "M 6 6 L 18 18 M 18 6 L 6 18",
        check: "M 4.5 12.5 L 9.5 17.5 L 19.5 6.5",
        up: "M 12 20 L 12 4 M 5 11 L 12 4 L 19 11",
        pause: "M 8 5 L 8 19 M 16 5 L 16 19",
        cameraswitch: "M 3 8 L 7.5 8 L 9 5.5 L 15 5.5 L 16.5 8 L 21 8 L 21 19 L 3 19 Z M 8.5 12.5 A 3.5 3.5 0 0 1 15 11 M 15.5 13.5 A 3.5 3.5 0 0 1 9 15 M 15 8.8 L 15 11 L 12.8 11 M 9 17.2 L 9 15 L 11.2 15",
        // settings
        bluetooth: "M 7 7.5 L 17 16.5 L 12 21 L 12 3 L 17 7.5 L 7 16.5",
        battery: "M 2.5 8 L 18.5 8 L 18.5 16 L 2.5 16 Z M 21 10.5 L 21 13.5 M 5.5 11 L 5.5 13 M 8.5 11 L 8.5 13 M 11.5 11 L 11.5 13",
        display: "M 12 8 A 4 4 0 1 1 11.99 8 M 12 2 L 12 4.5 M 12 19.5 L 12 22 M 2 12 L 4.5 12 M 19.5 12 L 22 12 M 4.9 4.9 L 6.7 6.7 M 17.3 17.3 L 19.1 19.1 M 4.9 19.1 L 6.7 17.3 M 17.3 6.7 L 19.1 4.9",
        palette: "M 12 3 A 9 9 0 1 0 12 21 Q 14 21 13.5 18.5 Q 13 16 15.5 16 L 18 16 Q 21 16 21 12 A 9 9 0 0 0 12 3 M 7.5 11 L 7.6 11 M 10 7.5 L 10.1 7.5 M 14.5 7.5 L 14.6 7.5",
        clock: "M 12 3 A 9 9 0 1 1 11.99 3 M 12 7 L 12 12 L 15.5 14",
        info: "M 12 3 A 9 9 0 1 1 11.99 3 M 12 11 L 12 17 M 12 7.5 L 12 7.6",
        // the Apollo OS mark (branding/apollo-glyph.svg): the outer chevron, and the inner one
        // (drawn dimmer over it, see NavBar)
        apollo: "M 4.5 18.5 L 12 6 L 19.5 18.5",
        apolloinner: "M 8.9 18.5 L 12 13.3 L 15.1 18.5",
        // music
        next: "M 5 5 L 15 12 L 5 19 Z M 19 5 L 19 19",
        previous: "M 19 5 L 9 12 L 19 19 Z M 5 5 L 5 19",
        shuffle: "M 3 7 L 7 7 Q 10 7 12 12 Q 14 17 17 17 L 21 17 M 3 17 L 7 17 Q 10 17 12 12 Q 14 7 17 7 L 21 7 M 18.5 4.5 L 21 7 L 18.5 9.5 M 18.5 14.5 L 21 17 L 18.5 19.5",
        repeat: "M 4 12 L 4 9 Q 4 6 7 6 L 20 6 M 17 3 L 20 6 L 17 9 M 20 12 L 20 15 Q 20 18 17 18 L 4 18 M 7 15 L 4 18 L 7 21",
        repeatone: "M 4 12 L 4 9 Q 4 6 7 6 L 20 6 M 17 3 L 20 6 L 17 9 M 20 12 L 20 15 Q 20 18 17 18 L 4 18 M 7 15 L 4 18 L 7 21 M 11 10.5 L 12.5 9.5 L 12.5 14.5",
        download: "M 12 3.5 L 12 15 M 7 10 L 12 15 L 17 10 M 4.5 20 L 19.5 20",
        queue: "M 3 6 L 15 6 M 3 11 L 15 11 M 3 16 L 10 16 M 15 13 L 15 20 M 15 13 L 20.5 16.5 L 15 20",
        cloud: "M 7 18.5 L 17.5 18.5 A 4 4 0 0 0 17.5 10.5 Q 16.5 5.5 11.5 5.5 Q 7 5.5 6.5 10 A 4.25 4.25 0 0 0 7 18.5",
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
            capStyle: g.sharp ? ShapePath.FlatCap : ShapePath.RoundCap
            joinStyle: g.sharp ? ShapePath.MiterJoin : ShapePath.RoundJoin
            PathSvg { path: g.paths[g.name] || "" }
        }
    }
}
