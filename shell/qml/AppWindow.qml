import QtQuick
import QtWayland.Compositor

// An app's window in the shell: an xdg toplevel surface, with its popups (menus).
ShellSurfaceItem {
    autoCreatePopupItems: true
    touchEventsEnabled: true
    sizeFollowsSurface: false
}
