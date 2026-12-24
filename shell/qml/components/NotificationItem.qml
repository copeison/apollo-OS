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
            enabled: !swipe.active
            NumberAnimation {
                duration: Theme.durationFast
                easing.type: Theme.easing
                onRunningChanged: if (!running && content.x >= item.width) item.dismissed()
            }
        }

        Rectangle {
            anchors.fill: parent
            color: Theme.pressed
            visible: tap.pressed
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
        TapHandler {
            id: tap
            onTapped: item.activated()
        }
        DragHandler {
            id: swipe
            target: null
            xAxis.enabled: true
            yAxis.enabled: false
            onTranslationChanged: content.x = Math.max(0, translation.x)
            onActiveChanged: if (!active) content.x = content.x > item.width / 3 ? item.width : 0
        }
    }
}
