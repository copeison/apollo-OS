import QtQuick
import Ginna.Shell

// The Photos tile: the newest photos, one after another; the plain tile while there are none.
// Two faces take turns, so the next photo is already loaded when it slides up.
Item {
    id: content
    property var photos: []
    property int next: 0
    readonly property bool showFront: photos.length === 0

    function nextPhoto() {
        if (next >= photos.length) {
            photos = Media.recent(20)
            next = 0
        }
        return photos.length ? photos[next++] : ""
    }
    Component.onCompleted: {
        first.source = nextPhoto()
        second.source = nextPhoto()
    }

    component PhotoFace: LiveFace {
        id: face
        property alias source: image.source
        onRetired: source = content.nextPhoto()
        Image {
            id: image
            anchors.fill: parent
            sourceSize: Qt.size(Math.ceil(face.width * 2), Math.ceil(face.height * 2))
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
        }
        readonly property bool loaded: image.status === Image.Ready
        ready: loaded
    }
    PhotoFace { id: first }
    PhotoFace {
        id: second
        // with one photo there is nothing to take turns with
        ready: loaded && content.photos.length > 1
    }
}
