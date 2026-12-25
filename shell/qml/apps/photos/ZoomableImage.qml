import QtQuick

// A photo that fits the screen, zoomed with two fingers or a double tap (up to 4x) and then
// panned. Zooming back out happens when another photo is shown.
Flickable {
    id: flick
    property alias source: image.source
    property bool current: false
    readonly property bool zoomed: contentWidth > width + 1
    readonly property real maxZoom: 4
    signal tapped()

    contentWidth: width
    contentHeight: height
    boundsBehavior: Flickable.StopAtBounds
    interactive: zoomed
    clip: true

    function zoomTo(factor, center) {
        const w = Math.max(width, Math.min(width * maxZoom, width * factor))
        resizeContent(w, w * height / width, center)
        returnToBounds()
    }
    onCurrentChanged: if (!current) zoomTo(1, Qt.point(0, 0))
    onWidthChanged: zoomTo(1, Qt.point(0, 0))

    PinchArea {
        width: Math.max(flick.contentWidth, flick.width)
        height: Math.max(flick.contentHeight, flick.height)
        property real startWidth: 0

        onPinchStarted: startWidth = flick.contentWidth
        onPinchUpdated: (pinch) => {
            flick.contentX += pinch.previousCenter.x - pinch.center.x
            flick.contentY += pinch.previousCenter.y - pinch.center.y
            const w = Math.max(flick.width, Math.min(flick.width * flick.maxZoom,
                                                     startWidth * pinch.scale))
            flick.resizeContent(w, w * flick.height / flick.width, pinch.center)
        }
        onPinchFinished: flick.returnToBounds()

        Image {
            id: image
            anchors.fill: parent
            fillMode: Image.PreserveAspectFit
            // decoded at twice the screen, the zoom beyond that is a little soft
            sourceSize: Qt.size(flick.width * 2, flick.height * 2)
            asynchronous: true
            cache: false
            smooth: true
            mipmap: true
        }
        MouseArea {
            anchors.fill: parent
            onClicked: flick.tapped()
            onDoubleClicked: (mouse) => flick.zoomTo(flick.zoomed ? 1 : 2.5,
                                                     Qt.point(mouse.x, mouse.y))
        }
    }
}
