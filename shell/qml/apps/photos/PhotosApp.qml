import QtQuick
import Qt.labs.folderlistmodel
import Ginna.Shell

import "../../style"
import "../../components"

// The Photos app (built in: exec "apollo:photos"): a pivot of the camera roll and the rest of
// ~/Pictures as grids of thumbnails, newest first; a tap opens the photo or video full screen.
Rectangle {
    id: app
    color: Theme.background

    function back() {
        return viewer.back()
    }
    function reset() {
        viewer.close()
        pivot.currentIndex = 0
        pivot.positionViewAtBeginning()
    }

    readonly property var pages: [
        { title: "camera roll", folder: Media.cameraRoll, empty: "Photos and videos you take show up here." },
        { title: "pictures", folder: Media.pictures, empty: "Pictures saved in Pictures show up here." }
    ]

    Text {
        id: appTitle
        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: parent.top
        anchors.topMargin: Theme.statusBarHeight + 10
        text: "PHOTOS"
        color: Theme.foreground
        font.family: Theme.fontSemibold
        font.pixelSize: Theme.fontCaption
    }

    // the pivot's headers: the current one white, the others dim; a tap goes there
    Row {
        id: headers
        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: appTitle.bottom
        anchors.topMargin: 2
        spacing: 18
        Repeater {
            model: app.pages
            Text {
                required property var modelData
                required property int index
                text: modelData.title
                color: index === pivot.currentIndex ? Theme.foreground : Theme.subtle
                font.family: Theme.fontLight
                font.pixelSize: 34
                MouseArea {
                    anchors.fill: parent
                    onClicked: pivot.currentIndex = parent.index
                }
            }
        }
    }

    ListView {
        id: pivot
        anchors.top: headers.bottom
        anchors.topMargin: 8
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        orientation: ListView.Horizontal
        snapMode: ListView.SnapOneItem
        highlightRangeMode: ListView.StrictlyEnforceRange
        highlightMoveDuration: 250
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        model: app.pages

        delegate: Item {
            id: pivotPage
            required property var modelData
            width: pivot.width
            height: pivot.height

            FolderListModel {
                id: folder
                folder: pivotPage.modelData.folder
                nameFilters: Media.nameFilters
                showDirs: false
                sortField: FolderListModel.Time
            }

            GridView {
                id: grid
                anchors.fill: parent
                anchors.leftMargin: Theme.pageMargin - 2
                anchors.rightMargin: Theme.pageMargin - 2
                readonly property int columns: 4
                cellWidth: Math.floor(width / columns)
                cellHeight: cellWidth
                model: folder
                cacheBuffer: cellHeight * 4
                delegate: Item {
                    id: cell
                    required property string filePath
                    required property int index
                    readonly property bool video: Media.isVideo(filePath)
                    width: grid.cellWidth
                    height: grid.cellHeight
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 2
                        color: Theme.chrome
                        clip: true
                        Image {
                            anchors.fill: parent
                            source: Media.thumbnail(cell.filePath)
                            sourceSize: Qt.size(width * 2, height * 2)
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                        }
                        Glyph {
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.margins: 4
                            width: 16
                            height: 16
                            visible: cell.video
                            name: "video"
                        }
                        Rectangle {
                            anchors.fill: parent
                            color: Theme.pressed
                            visible: cellArea.pressed
                        }
                    }
                    MouseArea {
                        id: cellArea
                        anchors.fill: parent
                        onClicked: {
                            viewer.model = folder
                            viewer.open(cell.index)
                        }
                    }
                }
            }

            Text {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: Theme.pageMargin
                visible: folder.status === FolderListModel.Ready && folder.count === 0
                text: pivotPage.modelData.empty
                color: Theme.subtle
                wrapMode: Text.WordWrap
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
        }
    }

    PhotoViewer {
        id: viewer
        anchors.fill: parent
    }
}
