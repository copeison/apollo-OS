import QtQuick

import "../style"

// One notification in the action center list: title, two lines of text and the time. Tap:
// activated(); swipe right: dismissed() once it has slid off.
Item {
    id: item
    property string heading: ""
    property string message: ""
    property date postedAt
    signal activated()
    signal dismissed()

    implicitHeight: column.implicitHeight + 16
    clip: true

    Item {
        id: content
        width: parent.width
        height: parent.height
        Behavior on x {
            enabled: !area.drag.active
            NumberAnimation {
                duration: Theme.durationFast
                easing.type: Theme.easing
                onRunningChanged: if (!running && content.x >= item.width) item.dismissed()
            }
        }

        Rectangle {
            anchors.fill: parent
            color: Theme.pressed
            visible: area.pressed && !area.drag.active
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
                    text: Qt.formatTime(item.postedAt, "h:mm")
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
        // a MouseArea, not pointer handlers: inside the action center's ListView it shares the touch
        // properly (sideways: this swipe; up and down: the list scrolls)
        MouseArea {
            id: area
            anchors.fill: parent
            drag.target: content
            drag.axis: Drag.XAxis
            drag.minimumX: 0
            drag.maximumX: item.width
            drag.threshold: 12
            onClicked: item.activated()
            onReleased: {
                if (!drag.active && content.x === 0)
                    return
                const target = content.x > item.width / 3 ? item.width : 0
                if (target === item.width && content.x >= item.width)
                    item.dismissed()    // already off: there is nothing left to animate
                else
                    content.x = target
            }
        }
    }
}
