import QtQuick
import QtQuick.Window

// Desktop preview: the shell UI in a phone-sized window, without the compositor.
Window {
    width: 360
    height: 760
    visible: true
    color: "black"
    title: "ginna-shell preview"
    Shell { id: shell; anchors.fill: parent }

    // GINNA_SHELL_SNAPSHOT=file.png: save the window after start-up and quit
    Timer {
        running: snapshotPath !== ""
        interval: 1500
        onTriggered: shell.grabToImage(r => { r.saveToFile(snapshotPath); Qt.quit() })
    }
}
