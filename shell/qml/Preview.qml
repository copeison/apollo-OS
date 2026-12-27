import QtQuick
import QtQuick.Window
import Ginna.Shell

// Desktop preview: the shell UI in a phone-sized window, without the compositor.
Window {
    width: 360
    height: 760
    visible: true
    color: "black"
    title: "apollo-shell preview"
    PhoneShell { id: shell; anchors.fill: parent }

    // APOLLO_SHELL_SNAPSHOT=file.png: save the window after start-up and quit
    Timer {
        running: Session.snapshotPath !== ""
        interval: 1500
        onTriggered: shell.grabToImage(r => { r.saveToFile(Session.snapshotPath); Qt.quit() })
    }
}
