import QtQuick
import Qt.labs.folderlistmodel
import Ginna.Shell

import "../../style"
import "../../components"
import "../photos"

// The Camera app (built in: exec "apollo:camera"): a 16:9 preview with pinch zoom and tap to
// focus (on a camera with a focus motor), the shutter
// (a photo, or in video mode start/stop recording), photo/video mode, the front/back switch and
// the newest photo or video, which opens the camera roll. The camera only runs while the app is
// in the foreground (the shell sets foreground).
Rectangle {
    id: app
    color: "black"

    property bool foreground: false

    function back() {
        return viewer.back()
    }
    function reset() {
        viewer.close()
    }

    Binding {
        target: Camera
        property: "active"
        value: app.foreground && !viewer.visible
    }

    FolderListModel {
        id: roll
        folder: Media.cameraRoll
        nameFilters: Media.nameFilters
        showDirs: false
        sortField: FolderListModel.Time
    }

    function timeText(ms) {
        const s = Math.floor(ms / 1000)
        const m = Math.floor(s / 60)
        return m + ":" + String(s % 60).padStart(2, "0")
    }

    // ---- preview ----
    Item {
        id: previewArea
        anchors.top: parent.top
        anchors.topMargin: Theme.statusBarHeight
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: controls.top

        // the frame turned upright: its sides swap at 90 and 270 degrees
        readonly property bool sideways: Camera.rotation % 180 !== 0
        readonly property real frameW: sideways ? Camera.frameSize.height : Camera.frameSize.width
        readonly property real frameH: sideways ? Camera.frameSize.width : Camera.frameSize.height
        readonly property real fit: frameW > 0 && frameH > 0
                                    ? Math.min(width / frameW, height / frameH) : 0

        Item {
            id: upright
            anchors.centerIn: parent
            width: previewArea.frameW * previewArea.fit
            height: previewArea.frameH * previewArea.fit
            clip: true
            // the front camera shows a mirror image, like a mirror
            transform: Scale {
                origin.x: upright.width / 2
                xScale: Camera.front ? -1 : 1
            }

            CameraView {
                id: view
                camera: Camera
                anchors.centerIn: parent
                width: previewArea.sideways ? parent.height : parent.width
                height: previewArea.sideways ? parent.width : parent.height
                rotation: Camera.rotation
                scale: Camera.zoom
                visible: Camera.running
            }
        }

        // zoom: two fingers on the preview
        PinchArea {
            anchors.fill: parent
            enabled: Camera.running
            property real startZoom: 1
            onPinchStarted: {
                startZoom = Camera.zoom
                zoomLabel.show()
            }
            onPinchUpdated: (pinch) => {
                Camera.zoom = startZoom * pinch.scale
                zoomLabel.show()
            }

            // tap to focus there: the tap is taken back through the preview's turn, zoom and
            // mirror to a place on the frame
            MouseArea {
                anchors.fill: parent
                enabled: Camera.canFocus && !Camera.capturing
                onClicked: (mouse) => {
                    const p = view.mapFromItem(this, mouse.x, mouse.y)
                    if (p.x < 0 || p.y < 0 || p.x > view.width || p.y > view.height)
                        return
                    Camera.focusAt(p.x / view.width, p.y / view.height)
                    focusBox.flash()
                }
            }
        }

        // where it focuses: brackets at the focus point while focusing, and briefly once done
        Item {
            id: focusBox
            readonly property point at: Camera.canFocus
                ? view.mapToItem(previewArea, Camera.focusPoint.x * view.width,
                                 Camera.focusPoint.y * view.height)
                : Qt.point(0, 0)
            x: at.x - width / 2
            y: at.y - height / 2
            width: 72
            height: 72
            visible: Camera.canFocus && Camera.running
            opacity: 0
            readonly property color tint: Camera.focusState === 2 ? Theme.foreground
                                        : Camera.focusState === 3 ? "#e51400" : "#ccffffff"
            function flash() { opacity = 1; fadeOut.restart() }
            Connections {
                target: Camera
                function onFocusChanged() {
                    // a tap's focusing shows; the middle's own goes on unseen
                    if (Camera.focusState === 1 && Camera.focusSpot)
                        focusBox.flash()
                    else if (Camera.focusState >= 2 && focusBox.opacity > 0)
                        fadeOut.restart()
                }
            }
            Timer {
                id: fadeOut
                interval: Camera.focusState === 1 ? 4000 : 900
                onTriggered: focusBox.opacity = 0
            }
            Behavior on opacity { NumberAnimation { duration: Theme.durationNormal } }
            scale: Camera.focusState === 1 ? 1.12 : 1
            Behavior on scale { NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic } }

            // four corners
            Repeater {
                model: 4
                Item {
                    required property int index
                    id: corner
                    readonly property bool onRight: index % 2 === 1
                    readonly property bool onBottom: index >= 2
                    x: onRight ? focusBox.width - 16 : 0
                    y: onBottom ? focusBox.height - 16 : 0
                    width: 16
                    height: 16
                    Rectangle {
                        x: corner.onRight ? 14 : 0
                        width: 2; height: 16
                        color: focusBox.tint
                    }
                    Rectangle {
                        y: corner.onBottom ? 14 : 0
                        width: 16; height: 2
                        color: focusBox.tint
                    }
                }
            }
        }

        // shutter: the picture blinks
        Rectangle {
            id: blink
            anchors.fill: upright
            color: "black"
            opacity: 0
            SequentialAnimation {
                id: blinkAnimation
                PropertyAction { target: blink; property: "opacity"; value: 1 }
                PauseAnimation { duration: 80 }
                NumberAnimation { target: blink; property: "opacity"; to: 0; duration: 220 }
            }
        }

        // recording: a red dot and the time
        Rectangle {
            anchors.top: parent.top
            anchors.topMargin: 10
            anchors.horizontalCenter: parent.horizontalCenter
            width: recordingRow.width + 20
            height: 28
            radius: 14
            color: "#99000000"
            visible: Camera.recording
            Row {
                id: recordingRow
                anchors.centerIn: parent
                spacing: 6
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 10
                    height: 10
                    radius: 5
                    color: "#e51400"
                }
                Text {
                    text: app.timeText(Camera.recordingTime)
                    color: Theme.foreground
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontBody
                }
            }
        }

        // front/back
        Item {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 6
            width: 48
            height: 48
            visible: Camera.hasFront
            opacity: Camera.capturing || Camera.recording ? 0.4 : 1
            Rectangle {
                anchors.centerIn: parent
                width: 40
                height: 40
                radius: 20
                color: "#66000000"
            }
            Glyph {
                anchors.centerIn: parent
                width: 26
                height: 26
                name: "cameraswitch"
                color: switchArea.pressed ? Theme.accent : Theme.foreground
            }
            MouseArea {
                id: switchArea
                anchors.fill: parent
                enabled: !Camera.capturing && !Camera.recording
                onClicked: Camera.front = !Camera.front
            }
        }

        // the zoom while it changes
        Text {
            id: zoomLabel
            anchors.bottom: parent.bottom
            anchors.bottomMargin: Theme.pageMargin
            anchors.horizontalCenter: parent.horizontalCenter
            text: Camera.zoom.toFixed(1) + "×"
            color: Theme.foreground
            font.family: Theme.fontSemibold
            font.pixelSize: Theme.fontTitle
            style: Text.Outline
            styleColor: "#80000000"
            opacity: 0
            function show() {
                opacity = 1
                zoomFade.restart()
            }
            Timer {
                id: zoomFade
                interval: 1200
                onTriggered: zoomLabel.opacity = 0
            }
            Behavior on opacity { NumberAnimation { duration: 200 } }
        }

        Text {
            anchors.centerIn: parent
            width: parent.width - 2 * Theme.pageMargin
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            visible: !Camera.running && message.text === ""
            text: Camera.available || !app.foreground ? "" : "no camera found"
            color: Theme.subtle
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
        Text {
            id: message
            anchors.bottom: parent.bottom
            anchors.bottomMargin: Theme.pageMargin + 36
            anchors.horizontalCenter: parent.horizontalCenter
            text: ""
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
            Timer {
                id: messageTimer
                interval: 3000
                onTriggered: message.text = ""
            }
        }
    }

    Connections {
        target: Camera
        function onShutter() {
            blinkAnimation.restart()
            Haptics.vibrate(40, 1)
        }
        function onRecordingChanged() {
            Haptics.vibrate(40, 1)
        }
        function onFailed(text) {
            message.text = text
            messageTimer.restart()
        }
    }

    // ---- controls: newest photo or video, shutter, photo/video ----
    Item {
        id: controls
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 112

        Rectangle {
            id: thumbnail
            anchors.left: parent.left
            anchors.leftMargin: 28
            anchors.verticalCenter: parent.verticalCenter
            width: 52
            height: 52
            color: Theme.chrome
            visible: Camera.lastPhoto !== ""
            opacity: Camera.recording ? 0.4 : 1
            clip: true
            Image {
                anchors.fill: parent
                // depends on recording too: a new video's first frame is saved once it records
                source: Camera.recording, Media.thumbnail(Camera.lastPhoto)
                sourceSize: Qt.size(104, 104)
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                cache: false
            }
            MouseArea {
                anchors.fill: parent
                enabled: !Camera.recording
                onClicked: {
                    viewer.model = roll
                    viewer.open(0)
                }
            }
        }

        // the shutter: a ring around the camera glyph (photos) or a red dot (video), which is a
        // square while recording
        Rectangle {
            id: shutterButton
            anchors.centerIn: parent
            width: 76
            height: 76
            radius: width / 2
            color: shutterArea.pressed && !Camera.video ? Theme.accent : "transparent"
            border.width: shutterArea.pressed && !Camera.video ? 0 : 3
            border.color: Theme.foreground
            opacity: Camera.running && !Camera.capturing ? 1 : 0.4
            Glyph {
                anchors.centerIn: parent
                width: 34
                height: 34
                name: "camera"
                visible: !Camera.video
            }
            Rectangle {
                anchors.centerIn: parent
                width: Camera.recording ? 28 : 56
                height: width
                radius: Camera.recording ? 4 : width / 2
                color: shutterArea.pressed ? "#a20025" : "#e51400"
                visible: Camera.video
                Behavior on width { NumberAnimation { duration: 150 } }
            }
            MouseArea {
                id: shutterArea
                anchors.fill: parent
                anchors.margins: -10
                enabled: Camera.running && !Camera.capturing
                onClicked: {
                    if (!Camera.video)
                        Camera.capture()
                    else if (Camera.recording)
                        Camera.stopRecording()
                    else
                        Camera.startRecording()
                }
            }
        }

        // photo/video: shows the other mode
        Item {
            anchors.right: parent.right
            anchors.rightMargin: 28
            anchors.verticalCenter: parent.verticalCenter
            width: 52
            height: 52
            opacity: Camera.capturing || Camera.recording ? 0.4 : 1
            Glyph {
                anchors.centerIn: parent
                width: 30
                height: 30
                name: Camera.video ? "camera" : "video"
                color: modeArea.pressed ? Theme.accent : Theme.foreground
            }
            MouseArea {
                id: modeArea
                anchors.fill: parent
                enabled: !Camera.capturing && !Camera.recording
                onClicked: Camera.video = !Camera.video
            }
        }
    }

    // ---- the camera roll, full screen ----
    PhotoViewer {
        id: viewer
        anchors.fill: parent
    }
}
