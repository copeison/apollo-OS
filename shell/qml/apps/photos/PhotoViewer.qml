import QtQuick
import QtMultimedia
import Ginna.Shell

import "../../style"
import "../../components"

// Full screen photos and videos of a folder (a FolderListModel), one at a time: swipe for the
// next, pinch or double tap to zoom a photo, tap a video to play it. A tap shows or hides the
// date and the app bar (delete).
Rectangle {
    id: viewer
    color: "black"
    visible: false

    property var model: null
    property bool chromeShown: true
    readonly property string currentPath: list.currentItem ? list.currentItem.path : ""

    signal closed()

    function open(index) {
        chromeShown = true
        confirm.visible = false
        visible = true
        list.positionViewAtIndex(index, ListView.Beginning)
        list.currentIndex = index
    }
    function close() {
        visible = false
        confirm.visible = false
        closed()
    }
    // back: the delete question first
    function back() {
        if (confirm.visible) {
            confirm.visible = false
            return true
        }
        if (visible) {
            close()
            return true
        }
        return false
    }

    ListView {
        id: list
        anchors.fill: parent
        orientation: ListView.Horizontal
        snapMode: ListView.SnapOneItem
        highlightRangeMode: ListView.StrictlyEnforceRange
        boundsBehavior: Flickable.StopAtBounds
        cacheBuffer: width
        model: viewer.visible ? viewer.model : null
        interactive: !(currentItem && currentItem.zoomed)
        onCountChanged: if (viewer.visible && count === 0) viewer.close()

        delegate: Item {
            id: page
            required property string filePath
            required property int index
            readonly property string path: filePath
            readonly property bool video: Media.isVideo(filePath)
            readonly property bool current: ListView.isCurrentItem
            readonly property bool zoomed: photo.item ? photo.item.zoomed : false
            width: list.width
            height: list.height

            Loader {
                id: photo
                anchors.fill: parent
                active: !page.video
                sourceComponent: ZoomableImage {
                    source: "file://" + page.path
                    current: page.current
                    onTapped: viewer.chromeShown = !viewer.chromeShown
                }
            }
            Loader {
                anchors.fill: parent
                active: page.video
                sourceComponent: VideoPage {
                    path: page.path
                    current: page.current
                    onTapped: viewer.chromeShown = !viewer.chromeShown
                }
            }
        }
    }

    // ---- date (top) and app bar (bottom) ----
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: Theme.statusBarHeight + 36
        color: "#99000000"
        visible: viewer.chromeShown && viewer.currentPath !== ""
        Text {
            anchors.left: parent.left
            anchors.leftMargin: Theme.pageMargin
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 10
            text: viewer.currentPath ? Media.dateText(viewer.currentPath) : ""
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
    }
    Rectangle {
        id: appBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 56
        color: Theme.chrome
        visible: viewer.chromeShown && viewer.currentPath !== ""

        Rectangle {
            anchors.centerIn: parent
            width: 40
            height: 40
            radius: 20
            color: deleteArea.pressed ? Theme.foreground : "transparent"
            border.width: 2
            border.color: Theme.foreground
            Glyph {
                anchors.centerIn: parent
                width: 22
                height: 22
                name: "delete"
                color: deleteArea.pressed ? "black" : Theme.foreground
            }
            MouseArea {
                id: deleteArea
                anchors.fill: parent
                anchors.margins: -8
                onClicked: confirm.visible = true
            }
        }
    }

    // ---- delete? (a Windows Phone message box at the top) ----
    MouseArea {
        anchors.fill: parent
        visible: confirm.visible
        onClicked: confirm.visible = false
    }
    Rectangle {
        id: confirm
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: Theme.statusBarHeight + 132
        color: Theme.chrome
        visible: false
        MouseArea { anchors.fill: parent }   // taps on the box stay on it

        Text {
            id: question
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: Theme.pageMargin
            anchors.topMargin: Theme.statusBarHeight + 14
            text: viewer.currentPath && Media.isVideo(viewer.currentPath)
                  ? "Delete this video?" : "Delete this photo?"
            color: Theme.foreground
            font.family: Theme.fontSemibold
            font.pixelSize: Theme.fontTitle * 0.8
            wrapMode: Text.WordWrap
        }
        Row {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: Theme.pageMargin
            spacing: Theme.pageMargin
            WpButton {
                width: (parent.width - parent.spacing) / 2
                text: "delete"
                onClicked: {
                    confirm.visible = false
                    Media.remove(viewer.currentPath)
                }
            }
            WpButton {
                width: (parent.width - parent.spacing) / 2
                text: "cancel"
                onClicked: confirm.visible = false
            }
        }
    }
}
