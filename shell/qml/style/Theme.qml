pragma Singleton
import QtQuick

// Look of the shell: dark theme, one accent colour, Selawik type ramp. Sizes are logical pixels
// (the 720x1520 panel runs at scale 2: 360x760).
QtObject {
    // the classic accent palette
    readonly property var accents: ({
        lime: "#a4c400", green: "#60a917", emerald: "#008a00", teal: "#00aba9",
        cyan: "#1ba1e2", cobalt: "#0050ef", indigo: "#6a00ff", violet: "#aa00ff",
        pink: "#f472d0", magenta: "#d80073", crimson: "#a20025", red: "#e51400",
        orange: "#fa6800", amber: "#f0a30a", yellow: "#e3c800", brown: "#825a2c",
        olive: "#6d8764", steel: "#647687", mauve: "#76608a", taupe: "#87794e"
    })
    property string accentName: "cobalt"
    readonly property color accent: accents[accentName]

    // clock: 12-hour ("8:20", no am/pm, as on Windows Phone) or 24-hour (Settings > Date & time)
    property bool clock24: false
    readonly property string timeFormat: clock24 ? "HH:mm" : "h:mm"

    readonly property color background: "#000000"
    readonly property color foreground: "#ffffff"
    readonly property color subtle: "#99ffffff"      // secondary text
    readonly property color chrome: "#1f1f1f"        // app bar / nav bar
    readonly property color pressed: "#33ffffff"

    // on-screen keyboard: flat keys, letters lighter than function keys, accent while pressed
    readonly property color keyboardBackground: chrome
    readonly property color keyLetter: "#3a3a3a"
    readonly property color keyFunction: "#2a2a2a"

    // notifications: toast banner and action center
    readonly property color toastBackground: "#2b2b2b"
    readonly property color actionCenterBackground: "#f2101010"

    // type ramp
    readonly property string fontLight: "Selawik Light"
    readonly property string fontSemilight: "Selawik Semilight"
    readonly property string fontRegular: "Selawik"
    readonly property string fontSemibold: "Selawik Semibold"

    readonly property int fontHeader: 42      // page titles ("all apps"), lowercase, light
    readonly property int fontTitle: 24
    readonly property int fontBody: 15
    readonly property int fontCaption: 12
    readonly property int fontTile: 12
    readonly property int fontLockTime: 84

    // metrics
    readonly property int statusBarHeight: 24
    readonly property int statusBarInset: 22    // clear of the panel's rounded corners
    readonly property int navBarHeight: 48
    readonly property int pageMargin: 12
    readonly property int tileGutter: 4
    // medium tiles side by side on Start: 2, 3 or 4 (Settings > Personalization)
    property int tilesPerRow: 2
    readonly property int tileColumns: tilesPerRow * 2  // small-tile columns on Start
    readonly property int keyboardHeight: 236  // four rows of keys at full width
    readonly property int keyGap: 2           // space around each key face
    readonly property int fontKey: 22
    readonly property int toastHeight: 76     // covers the status bar

    // motion
    readonly property int durationFast: 150
    readonly property int durationNormal: 300
    readonly property int toastTime: 5000
    readonly property int toastCriticalTime: 10000
    readonly property int volumeOverlayTime: 3000
    readonly property int screenTimeout: 60   // seconds without input: lock, panel off
    readonly property int easing: Easing.OutCubic
}
