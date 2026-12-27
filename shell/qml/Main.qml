import QtQuick
import QtQuick.Window
import QtWayland.Compositor
import QtWayland.Compositor.XdgShell
import Ginna.Shell

import "compositor"

// The phone: apollo-shell is the Wayland compositor. One output (the panel, at scale 2), xdg-shell
// for apps; every toplevel is shown full size in the shell's app layer, above the keyboard.
WaylandCompositor {
    id: compositor
    socketName: "wayland-0"

    WaylandOutput {
        id: output
        sizeFollowsWindow: true
        scaleFactor: 2
        window: Window {
            visible: true
            visibility: Window.FullScreen
            color: "black"
            PhoneShell {
                id: shell
                anchors.fill: parent
            }
        }
    }

    Component {
        id: appWindow
        AppWindow { output: output }
    }

    XdgShell {
        onToplevelCreated: (toplevel, xdgSurface) => shell.addWindow(appWindow, toplevel, xdgSurface)
    }
    // apps draw no decorations of their own (and we draw none either)
    XdgDecorationManagerV1 {
        preferredMode: XdgToplevel.ServerSideDecoration
    }

    // the on-screen keyboard types into apps: text-input v3 (GTK, foot), v2 (Qt clients) and Qt's
    // own protocol; the focused surface's item forwards the input method to its client
    TextInputManagerV3 {}
    TextInputManager {}
    QtTextInputMethodManager {}

    Component.onCompleted: Launcher.waylandDisplay = socketName
}
