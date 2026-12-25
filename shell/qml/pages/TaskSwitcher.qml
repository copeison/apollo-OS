import QtQuick

import "../style"
import "../components"

// The app switcher, as on Windows 10 Mobile (hold back): the open apps as cards, the current one
// first, then the rest from the most recently used. Swipe sideways through them, tap one to go
// there, swipe one down or tap its x to close it.
// cards: [{ key, name, icon, snapshot }]; the shell answers activate(key) and close(key).
Rectangle {
    id: switcher
    color: "#e6000000"
    visible: opacity > 0
    opacity: shown ? 1 : 0
    property bool shown: false
    property var cards: []

    signal activate(var key)
    signal close(var key)
    signal dismissed()

    function show() {
        keepIndex = -1
        list.positionViewAtBeginning()
        shown = true
    }
    // after a card is closed the list is new: stay where it was (the next card slides in)
    property int keepIndex: -1
    onCardsChanged: {
        if (keepIndex < 0 || cards.length === 0)
            return
        Qt.callLater(() => {
            const i = Math.min(keepIndex, cards.length - 1)
            list.positionViewAtIndex(i, ListView.Center)
            list.currentIndex = i
        })
    }
    function hide() { shown = false }

    Behavior on opacity { NumberAnimation { duration: Theme.durationNormal; easing.type: Theme.easing } }

    // a tap beside the cards puts it away
    MouseArea {
        anchors.fill: parent
        onClicked: switcher.dismissed()
    }

    Text {
        anchors.centerIn: parent
        visible: switcher.cards.length === 0
        text: "No recent apps"
        color: Theme.subtle
        font.family: Theme.fontLight
        font.pixelSize: Theme.fontTitle
    }

    ListView {
        id: list
        anchors.fill: parent
        anchors.topMargin: Theme.statusBarHeight
        orientation: ListView.Horizontal
        spacing: 16
        // a card in the middle with its neighbours peeking in
        readonly property real cardWidth: width * 0.62
        preferredHighlightBegin: (width - cardWidth) / 2
        preferredHighlightEnd: (width + cardWidth) / 2
        highlightRangeMode: ListView.StrictlyEnforceRange
        snapMode: ListView.SnapToItem
        highlightMoveDuration: 200
        model: switcher.cards
        scale: switcher.shown ? 1 : 1.15
        Behavior on scale { NumberAnimation { duration: Theme.durationNormal; easing.type: Theme.easing } }

        delegate: Item {
            id: card
            required property var modelData
            required property int index
            width: list.cardWidth
            height: list.height

            // name and icon above the picture
            Row {
                id: title
                anchors.left: picture.left
                anchors.bottom: picture.top
                anchors.bottomMargin: 8
                spacing: 8
                opacity: picture.opacity
                Image {
                    width: 20
                    height: 20
                    anchors.verticalCenter: parent.verticalCenter
                    source: card.modelData.icon || ""
                    sourceSize: Qt.size(40, 40)
                    visible: status === Image.Ready
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(implicitWidth, picture.width - 60)
                    text: card.modelData.name
                    elide: Text.ElideRight
                    color: Theme.foreground
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontBody
                }
            }

            Rectangle {
                id: picture
                width: parent.width
                // the screen's shape
                height: width * (switcher.height - Theme.statusBarHeight) / Math.max(1, switcher.width)
                x: 0
                y: (parent.height - height) / 2 + 10
                color: Theme.chrome
                clip: true
                Image {
                    anchors.fill: parent
                    source: card.modelData.snapshot || ""
                    fillMode: Image.PreserveAspectCrop
                    verticalAlignment: Image.AlignTop
                }
                Behavior on y {
                    enabled: !drag.active
                    NumberAnimation { duration: 200; easing.type: Easing.OutCubic }
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: switcher.activate(card.modelData.key)
                }
                // swipe down to close
                DragHandler {
                    id: drag
                    xAxis.enabled: false
                    yAxis.minimum: (card.height - picture.height) / 2 + 10
                    onActiveChanged: {
                        if (active)
                            return
                        const rest = (card.height - picture.height) / 2 + 10
                        if (picture.y - rest > picture.height * 0.25)
                            closing.start()
                        else
                            picture.y = rest
                    }
                }
                SequentialAnimation {
                    id: closing
                    ParallelAnimation {
                        NumberAnimation { target: picture; property: "y"; to: card.height; duration: 180; easing.type: Easing.InCubic }
                        NumberAnimation { target: picture; property: "opacity"; to: 0; duration: 180 }
                    }
                    ScriptAction {
                        script: {
                            switcher.keepIndex = card.index
                            switcher.close(card.modelData.key)
                        }
                    }
                }
            }

            // close
            Rectangle {
                anchors.right: picture.right
                anchors.top: picture.bottom
                anchors.topMargin: 10
                width: 36
                height: 36
                radius: 18
                opacity: picture.opacity
                color: closeArea.pressed ? Theme.foreground : "transparent"
                border.width: 1.5
                border.color: Theme.foreground
                Glyph {
                    anchors.centerIn: parent
                    width: 16
                    height: 16
                    name: "close"
                    stroke: 2
                    color: closeArea.pressed ? Theme.background : Theme.foreground
                }
                MouseArea {
                    id: closeArea
                    anchors.fill: parent
                    anchors.margins: -6
                    onClicked: closing.start()
                }
            }
        }
    }
}
