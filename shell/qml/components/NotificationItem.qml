import QtQuick

import "../style"

// One notification in the action center list: its icon, title, two lines of text and the time.
// Tap: activated(); swipe right: it slides off and dismissed() follows.
Item {
    id: item
    property string iconSource: ""
    property string appEntry: ""     // desktop file id of the app
    property string appLabel: ""
    property string heading: ""
    property string message: ""
    property date postedAt
    signal activated()
    signal dismissed()

    implicitHeight: column.implicitHeight + 16
    clip: true

    NumberAnimation {
        id: slideOut
        target: content
        property: "x"
        to: item.width
        duration: Theme.durationFast
        easing.type: Theme.easing
        onFinished: item.dismissed()
    }
    NumberAnimation {
        id: slideBack
        target: content
        property: "x"
        to: 0
        duration: Theme.durationFast
        easing.type: Theme.easing
    }

    Item {
        id: content
        width: parent.width
        height: parent.height

        Rectangle {
            anchors.fill: parent
            color: Theme.pressed
            visible: area.pressed && !area.swiping
        }
        NotificationIcon {
            x: Theme.pageMargin
            y: 8
            icon: item.iconSource
            desktopEntry: item.appEntry
            appName: item.appLabel
        }
        Column {
            id: column
            x: Theme.pageMargin + 32 + 10
            y: 8
            width: parent.width - x - Theme.pageMargin
            Item {
                width: parent.width
                height: title.implicitHeight
                Text {
                    id: title
                    anchors.left: parent.left
                    anchors.right: when.left
                    anchors.rightMargin: 8
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: item.heading
                    color: Theme.foreground
                    font.family: Theme.fontSemibold
                    font.pixelSize: Theme.fontBody
                }
                Text {
                    id: when
                    anchors.right: parent.right
                    anchors.baseline: title.baseline
                    text: Qt.formatTime(item.postedAt, Theme.timeFormat)
                    color: Theme.subtle
                    font.family: Theme.fontRegular
                    font.pixelSize: Theme.fontCaption
                }
            }
            Text {
                width: parent.width
                visible: text.length > 0
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: item.message
                color: Theme.subtle
                font.family: Theme.fontRegular
                font.pixelSize: Theme.fontCaption + 1
            }
        }
    }

    // On the row itself, not on the part that slides: the finger is measured in a frame that does
    // not move with it. Sideways it swipes (and keeps the touch from then on); up and down the
    // list scrolls.
    MouseArea {
        id: area
        anchors.fill: parent
        property real startX: 0
        property bool swiping: false
        onPressed: (mouse) => {
            startX = mouse.x
            swiping = false
            preventStealing = false
            slideBack.stop()
        }
        onPositionChanged: (mouse) => {
            const dx = mouse.x - startX
            if (!swiping && dx > 12) {
                swiping = true
                preventStealing = true
            }
            if (swiping)
                content.x = Math.max(0, dx)
        }
        onReleased: {
            if (!swiping)
                return
            if (content.x > item.width / 3)
                slideOut.start()
            else
                slideBack.start()
        }
        onCanceled: if (swiping) slideBack.start()
        onClicked: if (!swiping) item.activated()
    }
}
