import QtQuick

// One face of a live tile. The tile slides its faces up one after another, showing those that
// are ready; a face waits below the tile while another is up. Faces go in the Item a tile's
// liveContent makes (see PhotosLive, MusicLive) or in the tile itself.
Item {
    readonly property bool isLiveFace: true
    // has something to show
    property bool ready: true
    // the tile's name is left off while this face is up (it covers the name's corner)
    property bool hideLabel: false
    // it slid off: a good time to get the next content ready for when it comes up again
    signal retired()

    width: parent ? parent.width : 0
    height: parent ? parent.height : 0
    y: height
    visible: y > -height && y < height
}
