import QtQuick
import QtQuick.Controls
import Qt.labs.folderlistmodel
import Ginna.Shell

import "../../style"

// Choose a photo for a background: the camera roll and ~/Pictures, newest first. A tap uses it
// (Backgrounds prepares a copy) and goes back.
SettingsPage {
    id: page
    title: "Choose a photo"
    // "start" or "lock"
    property string target: "start"

    function choose(path) {
        if (target === "lock")
            Backgrounds.setLockPicture(path)
        else
            Backgrounds.setStartPicture(path)
        page.StackView.view.pop()
    }

    readonly property var photoFilters: ["*.jpg", "*.jpeg", "*.png", "*.JPG"]

    FolderListModel {
        id: roll
        folder: Media.cameraRoll
        nameFilters: page.photoFilters
        showDirs: false
        sortField: FolderListModel.Time
    }
    FolderListModel {
        id: pictures
        folder: Media.pictures
        nameFilters: page.photoFilters
        showDirs: false
        sortField: FolderListModel.Time
    }

    Repeater {
        model: [{ title: "Camera roll", folder: roll }, { title: "Pictures", folder: pictures }]
        Column {
            id: section
            required property var modelData
            width: parent.width
            spacing: 6
            visible: modelData.folder.count > 0
            bottomPadding: 12
            Text {
                text: section.modelData.title
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontBody
            }
            Grid {
                id: grid
                columns: 4
                spacing: 4
                readonly property real cell: (section.width - (columns - 1) * spacing) / columns
                Repeater {
                    model: section.modelData.folder
                    Item {
                        required property string filePath
                        width: grid.cell
                        height: grid.cell
                        Image {
                            anchors.fill: parent
                            source: "file://" + parent.filePath
                            sourceSize: Qt.size(width * 2, height * 2)
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                        }
                        Rectangle {
                            anchors.fill: parent
                            color: Theme.pressed
                            visible: area.pressed
                        }
                        MouseArea {
                            id: area
                            anchors.fill: parent
                            onClicked: page.choose(parent.filePath)
                        }
                    }
                }
            }
        }
    }
    Text {
        visible: roll.status === FolderListModel.Ready && pictures.status === FolderListModel.Ready
                 && roll.count === 0 && pictures.count === 0
        width: parent.width
        wrapMode: Text.WordWrap
        text: "No photos yet. Take one with Camera, or put pictures in Pictures."
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
}
